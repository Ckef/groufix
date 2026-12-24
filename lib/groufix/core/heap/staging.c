/**
 * This file is part of groufix.
 * Copyright (c) Stef Velzel. All rights reserved.
 *
 * groufix : graphics engine produced by Stef Velzel.
 * www     : <www.vuzzel.nl>
 */

#include "groufix/core/objects.h"
#include <limits.h>
#include <stdlib.h>


// Modify texel block size according to image aspect.
#define GFX_MOD_BLOCK_SIZE_(blockSize, fmt, aspect) \
	((aspect) & (GFX_IMAGE_DEPTH | GFX_IMAGE_STENCIL) ? \
		(!((aspect) & GFX_IMAGE_STENCIL) ? \
			(!GFX_FORMAT_HAS_DEPTH(fmt) ? blockSize : \
			(GFX_FORMAT_HAS_STENCIL(fmt) ? blockSize & ~(uint32_t)1 : blockSize)) : \
		!((aspect) & GFX_IMAGE_DEPTH) ? \
			(!GFX_FORMAT_HAS_STENCIL(fmt) ? blockSize : 1) : \
			blockSize) : \
		blockSize)


// Construct sort implementation.
#define GFX_SORT_LIST_T_ GFXStagingRegion_*
#define GFX_SORT_ELEM_T_ uint64_t

#define GFX_SORT_GET_ELEM_(list, index) \
	list[list[index].isorted].offset

#define GFX_SORT_SWAP_(list, lIndex, rIndex) \
	do { \
		size_t t = list[lIndex].isorted; \
		list[lIndex].isorted = list[rIndex].isorted; \
		list[rIndex].isorted = t; \
	} while (0)

#include "groufix/sort.h"


/****************************/
uint64_t gfx_staging_compact_(const GFXUnpackRef_* ref, size_t numRegions,
                              const GFXRegion* ptrRegions,
                              const GFXRegion* refRegions,
                              GFXStagingRegion_** outRegions)
{
	assert(ref != NULL);
	assert(numRegions > 0);
	assert(ptrRegions != NULL);
	assert(refRegions != NULL);
	assert(outRegions != NULL);

	// Allocate staging regions.
	*outRegions = malloc(sizeof(GFXStagingRegion_) * numRegions);
	GFXStagingRegion_* stage = *outRegions;

	if (stage == NULL) return 0;

	// To calculate any region size when referencing an image,
	// we need to get the type and format block size, width and height.
	// We use GFX_FORMAT_EMPTY to indicate we're not dealing with an image.
	const GFXImageAttach_* attach =
		GFX_UNPACK_REF_ATTACH_(*ref);

	const VkImageType type = GFX_GET_VK_IMAGE_TYPE_(
		(ref->obj.image != NULL) ? ref->obj.image->base.type :
		(ref->obj.renderer != NULL) ? attach->base.type : 0);

	const GFXFormat fmt =
		(ref->obj.image != NULL) ? ref->obj.image->base.format :
		(ref->obj.renderer != NULL) ? attach->base.format :
		GFX_FORMAT_EMPTY;

	const uint32_t blockSize = GFX_FORMAT_BLOCK_SIZE(fmt) / CHAR_BIT; // In bytes.
	const uint32_t blockWidth = GFX_FORMAT_BLOCK_WIDTH(fmt);          // In texels.
	const uint32_t blockHeight = GFX_FORMAT_BLOCK_HEIGHT(fmt);        // In texels.

	// Now, firstly calculate the plain staging regions by mirroring
	// the host regions, except getting the actual _true_ byte size.
	// Also check if they are sorted on offset already.
	uint64_t prevOffset = 0;
	bool sorted = 1;

	for (size_t r = 0; r < numRegions; ++r)
	{
		stage[r].offset = ptrRegions[r].offset;
		stage[r].isorted = r;

		if (GFX_FORMAT_IS_EMPTY(fmt))
			// If a buffer, pick the non-zero size of both regions.
			stage[r].size = (ptrRegions[r].size == 0) ?
				refRegions[r].size : ptrRegions[r].size;
		else
		{
			// If an image, use rowSize/numRows instead of size.
			// Staging buffers can never be used for blitting,
			// so we can assume regular image extent.
			// We perform calculation as Vulkan dictates buffer addressing.
			// Block depth is assumed to be 1 in all cases.
			uint32_t rowSize = ptrRegions[r].rowSize;
			uint32_t numRows = ptrRegions[r].numRows;
			rowSize = (rowSize == 0) ? refRegions[r].width : rowSize;
			numRows = (numRows == 0) ? refRegions[r].height : numRows;
			rowSize = (rowSize + blockWidth - 1) / blockWidth;
			numRows = (numRows + blockHeight - 1) / blockHeight;

			// Compute the index of the last texel to get the copy size.
			// If the image is 1D, use layers as height.
			// If the image is 2D, use layers as depth.
			// If the image is 3D, it cannot have layers (!)
			uint32_t x =
				refRegions[r].width;
			uint32_t y = (type == VK_IMAGE_TYPE_1D) ?
				refRegions[r].numLayers : refRegions[r].height;
			uint32_t z = (type == VK_IMAGE_TYPE_2D) ?
				refRegions[r].numLayers : refRegions[r].depth;

			x = (x + blockWidth - 1) / blockWidth - 1;
			y = (y + blockHeight - 1) / blockHeight - 1;
			z = z - 1;

			const uint64_t last =
				(z * (uint64_t)numRows + y) * (uint64_t)rowSize + x;
			stage[r].size = (last + 1) *
				GFX_MOD_BLOCK_SIZE_(blockSize, fmt, refRegions[r].aspect);
		}

		// Check if sorted.
		if (sorted)
		{
			if (stage[r].offset < prevOffset)
				sorted = false;
			else
				prevOffset = stage[r].offset;
		}
	}

	// Ok now sort them on offset real quick, if not sorted already.
	// But only their `isorted` members, so we can access them in sorted order
	// whilst the data is still in the same order as (ptr|ref)Regions.
	if (!sorted)
		gfx_sort_(stage, 0, numRegions);

	// Now we can loop over all regions in 'in-buffer'-order.
	// We want to close all gaps between any disjoint memory regions.
	// Instead of explicitly calculating the disjoint regions,
	// we loop in 'in-buffer'-order and keep track of the current disjoint
	// cluster of regions plus the displacement to apply to each region.
	// Start at the first in-order region.
	GFXStagingRegion_* region = stage + stage[0].isorted;

	// Current disjoint cluster of regions + total displacement.
	uint64_t offset = region->offset;
	uint64_t size = region->size;
	uint64_t displace = region->offset; // Always subtract base offset!

	// Displacement of first region is known.
	region->offset = 0;

	// Do the loop over all subsequent regions.
	for (size_t r = 1; r < numRegions; ++r)
	{
		// Next region in in-order.
		region = stage + stage[r].isorted;

		// New disjoint cluster of regions?
		if (region->offset > offset + size)
		{
			// Yes? Apply offset & start new disjoint cluster.
			displace += region->offset - (offset + size);
			offset = region->offset;
			size = region->size;
		}
		else
		{
			// No? Just expand the current disjoint cluster.
			size = GFX_MAX(size,
				(region->offset - offset) + region->size);
		}

		// Apply displacement.
		region->offset -= displace;
	}

	// Calculate the resulting size of the compacted staging buffer :)
	// Derive it from the last disjoint cluster and total displacement.
	return (offset - displace) + size;
}
