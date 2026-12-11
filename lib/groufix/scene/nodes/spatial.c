/**
 * This file is part of groufix.
 * Copyright (c) Stef Velzel. All rights reserved.
 *
 * groufix : graphics engine produced by Stef Velzel.
 * www     : <www.vuzzel.nl>
 */

#include "groufix/scene/nodes/spatial.h"
#include "groufix/scene/interop.h"
#include "cglm/mat4.h"
#include <string.h>


/****************************
 * Retrieves the global transform matrix of node's parent.
 * @param node Cannot be NULL.
 * @return Column-major 4x4 matrix, alignment unknown.
 */
static const float* gfx_node_get_parent_mglobal_(GFXNode* node)
{
	assert(node != NULL);

	GFXNode* parent = gfx_node_get_parent(node);
	if (parent != NULL)
	{
		// If we have a parent, check if its mglobal property exists
		// and is a float value property of the proper count.
		GFXValueProperty* mglobal =
			(GFXValueProperty*)gfx_node_get(parent, "mglobal");

		if (
			mglobal != NULL &&
			mglobal->prop.type == GFX_PROP_FLOAT &&
			mglobal->count == sizeof(mat4) / sizeof(float))
		{
			// If so, get its values.
			return gfx_value_prop_get(mglobal);
		}
	}

	return NULL;
}

/****************************
 * GFXSpatialNode.dirty.prop setter implementation.
 */
static bool gfx_snode_dirty_set_(GFXValueProperty* prop, const void* values)
{
	GFXSpatialNode* node = GFX_OBJ_FROM_FIELD(prop, GFXSpatialNode, dirty.prop);
	const bool flag = *(const bool*)values;

	// ONLY set the transform dirty flag if setting to 1.
	// This way we will get propagation updates from the parent,
	// but matrix updates still happen when reset by the user.
	if (flag) node->mdirty = 1;
	node->dirty.value = flag;

	return 1;
}

/****************************
 * GFXSpatialNode.dirty.prop getter implementation.
 */
static const void* gfx_snode_dirty_get_(GFXValueProperty* prop)
{
	GFXSpatialNode* node = GFX_OBJ_FROM_FIELD(prop, GFXSpatialNode, dirty.prop);

	// Only output the public dirty property.
	// This way this and child nodes can use and reset the dirty flag
	// themselves, even when mgobal is retrieved somewhere else.
	return &node->dirty.value;
}

/****************************
 * GFXSpatialNode.mglobal.prop setter implementation.
 */
static bool gfx_snode_mglobal_set_(GFXValueProperty* prop, const void* values)
{
	GFXSpatialNode* node = GFX_OBJ_FROM_FIELD(prop, GFXSpatialNode, mglobal.prop);

	// Update local transform matrix if values changed.
	// Do not postpone this update to reduce matrix operations;
	// we need the local transform to be up to date when changes
	// occur from higher up in the node's tree!
	// If flagged dirty, always update, outdated stored values!
	const bool dirty = node->mdirty || memcmp(
		node->mglobal.values,
		values,
		sizeof(node->mglobal.values)) != 0;

	if (dirty)
	{
		// Directly copy to the stored values.
		glm_mat4_make(
			values,
			*(mat4*)&node->mglobal.values);

		// own mlocal = (parent mglobal)^-1 * own mglobal
		// See if we have a parent mglobal.
		const float* pmglobal =
			gfx_node_get_parent_mglobal_(&node->base);

		if (pmglobal != NULL)
		{
			// If we have parent mglobal values, calculate own mlocal.
			// pmglobal has unknown alignment, copy to local variable.
			mat4 pGlobal;
			glm_mat4_make(pmglobal, pGlobal);
			glm_mat4_inv(pGlobal, pGlobal);
			glm_mat4_mul(pGlobal,
				*(mat4*)&node->mglobal.values,
				*(mat4*)&node->mlocal.values);
		}
		else
		{
			// Simply copy mglobal to mlocal if we have no parent values.
			glm_mat4_copy(
				*(mat4*)&node->mglobal.values,
				*(mat4*)&node->mlocal.values);
		}

		// Lazily flag dirty & propagate.
		// Always reset own transform dirty flag!
		if (!node->mdirty)
			gfx_node_propagate_dirty_(&node->base);

		node->mdirty = 0;
	}

	return 1;
}

/****************************
 * GFXSpatialNode.mglobal.prop getter implementation.
 */
static const void* gfx_snode_mglobal_get_(GFXValueProperty* prop)
{
	GFXSpatialNode* node = GFX_OBJ_FROM_FIELD(prop, GFXSpatialNode, mglobal.prop);

	// Update global transform matrix if flagged as dirty.
	if (node->mdirty)
	{
		// own mglobal = parent mglobal * own mlocal.
		// See if we have a parent mglobal.
		const float* pmglobal =
			gfx_node_get_parent_mglobal_(&node->base);

		if (pmglobal != NULL)
		{
			// If we have parent mglobal values, calculate own mglobal.
			// pmglobal has unknown alignment, copy to local variable.
			mat4 pGlobal;
			glm_mat4_make(pmglobal, pGlobal);
			glm_mat4_mul(pGlobal,
				*(mat4*)&node->mlocal.values,
				*(mat4*)&node->mglobal.values);
		}
		else
		{
			// Simply copy mlocal to mglobal if we have no parent values.
			glm_mat4_copy(
				*(mat4*)&node->mlocal.values,
				*(mat4*)&node->mglobal.values);
		}

		// Reset transform dirty flag.
		node->mdirty = 0;
	}

	return node->mglobal.values;
}

/****************************
 * GFXSpatialNode.mlocal.prop setter implementation.
 */
static bool gfx_snode_mlocal_set_(GFXValueProperty* prop, const void* values)
{
	GFXSpatialNode* node = GFX_OBJ_FROM_FIELD(prop, GFXSpatialNode, mlocal.prop);

	// Compare stored & given values.
	const bool equal = memcmp(
		node->mlocal.values,
		values,
		sizeof(node->mlocal.values)) == 0;

	if (!equal)
	{
		// Directly copy to the stored values.
		glm_mat4_make(
			values,
			*(mat4*)&node->mlocal.values);

		// Lazily flag dirty & propagate.
		if (!node->mdirty)
			gfx_node_propagate_dirty_(&node->base);
	}

	return 1;
}

/****************************
 * GFXSpatialNode.mlocal.prop getter implementation.
 */
static const void* gfx_snode_mlocal_get_(GFXValueProperty* prop)
{
	GFXSpatialNode* node = GFX_OBJ_FROM_FIELD(prop, GFXSpatialNode, mlocal.prop);

	return node->mlocal.values;
}

/****************************
 * gfx_spatial_node_type implementation of the alloc.init function.
 */
static bool gfx_spatial_node_type_init_(void* node, const char* name, const GFXNodeType* type)
{
	return gfx_snode_init(node, name);
}

/****************************
 * gfx_spatial_node_type implementation of the alloc.clear function.
 */
static void gfx_spatial_node_type_clear_(void* node, const GFXNodeType* type)
{
	gfx_snode_clear(node);
}


/****************************/
const GFXNodeType gfx_spatial_node_type =
{
	.name = "SpatialNode",
	.inherits = GFX_NODE_TYPE,

	.alloc = {
		.size = sizeof(GFXSpatialNode),
		.align = alignof(GFXSpatialNode),

		.init = gfx_spatial_node_type_init_,
		.clear = gfx_spatial_node_type_clear_
	}
};


/****************************/
GFX_API bool gfx_snode_init(GFXSpatialNode* node, const char* name)
{
	assert(node != NULL);

	if (!gfx_node_init(&node->base, name))
		return 0;

	node->base.type = GFX_SPATIAL_NODE_TYPE;

	// Initialize (public) dirty flag property.
	gfx_bool_prop(
		&node->dirty.prop, 1,
		gfx_snode_dirty_set_,
		gfx_snode_dirty_get_);

	node->mdirty = 0;
	node->dirty.value = 0;

	// Initialize global transform matrix property.
	gfx_float_prop(
		&node->mglobal.prop,
		sizeof(node->mglobal.values) / sizeof(float),
		gfx_snode_mglobal_set_,
		gfx_snode_mglobal_get_);

	glm_mat4_identity(*(mat4*)&node->mglobal.values);

	// Initialize local transform matrix property.
	gfx_float_prop(
		&node->mlocal.prop,
		sizeof(node->mlocal.values) / sizeof(float),
		gfx_snode_mlocal_set_,
		gfx_snode_mlocal_get_);

	glm_mat4_identity(*(mat4*)&node->mlocal.values);

	// Set all properties.
	gfx_node_set(&node->base, &node->dirty.prop.prop, "dirty");
	gfx_node_set(&node->base, &node->mglobal.prop.prop, "mglobal");
	gfx_node_set(&node->base, &node->mlocal.prop.prop, "mlocal");

	return 1;
}

/****************************/
GFX_API void gfx_snode_clear(GFXSpatialNode* node)
{
	assert(node != NULL);

	gfx_node_clear(&node->base);

	// Leave all values, node is invalidated.
}
