/**
 * This file is part of groufix.
 * Copyright (c) Stef Velzel. All rights reserved.
 *
 * groufix : graphics engine produced by Stef Velzel.
 * www     : <www.vuzzel.nl>
 */


#ifndef GFX_SCENE_NODES_SPATIAL_H
#define GFX_SCENE_NODES_SPATIAL_H

#include "groufix/scene/node.h"
#include "groufix/scene/props.h"
#include "groufix/def.h"


/**
 * Spatial node property definition.
 */
typedef struct GFXSpatialNode
{
	GFXNode base;
	bool    mdirty; // Transform dirty flag.

	// Public dirty flag.
	struct
	{
		GFXValueProperty prop;
		bool             value;

	} dirty;

	// Global transform matrix.
	struct
	{
		GFXValueProperty  prop;
		alignas(32) float values[16]; // Column-major.

	} mglobal;

	// Local transform matrix.
	struct
	{
		GFXValueProperty  prop;
		alignas(32) float values[16]; // Column-major.

	} mlocal;

} GFXSpatialNode;


/**
 * Spatial node meta-type.
 */
#define GFX_SPATIAL_NODE_TYPE (&gfx_spatial_node_type)

GFX_API const GFXNodeType gfx_spatial_node_type;


/**
 * Retrieves the dirty flag of a spatial node.
 * @param node Cannot be NULL.
 */
static inline bool gfx_snode_is_dirty(GFXSpatialNode* node)
{
	assert(node != NULL);

	return node->dirty.value;
}

/**
 * Resets the dirty flag of a spatial node.
 * @param node Cannot be NULL.
 */
static inline void gfx_snode_reset_dirty(GFXSpatialNode* node)
{
	assert(node != NULL);

	node->dirty.value = 0;
}

/**
 * Sets the global transform matrix of a spatial node.
 * @param node   Cannot be NULL.
 * @param values Cannot be NULL, must be a column-major 4x4 matrix.
 */
static inline bool gfx_snode_set_mglobal(GFXSpatialNode* node, const float* values)
{
	assert(node != NULL);
	assert(values != NULL);

	return gfx_value_prop_set(&node->mglobal.prop, values);
}

/**
 * Retrieves the global transform matrix of a spatial node.
 * @param node Cannot be NULL.
 */
static inline const float* gfx_snode_get_mglobal(GFXSpatialNode* node)
{
	assert(node != NULL);

	return gfx_value_prop_get(&node->mglobal.prop);
}

/**
 * Sets the local transform matrix of a spatial node.
 * @param node   Cannot be NULL.
 * @param values Cannot be NULL, must be a column-major 4x4 matrix.
 */
static inline bool gfx_snode_set_mlocal(GFXSpatialNode* node, const float* values)
{
	assert(node != NULL);
	assert(values != NULL);

	return gfx_value_prop_set(&node->mlocal.prop, values);
}

/**
 * Retrieves the local transform matrix of a spatial node.
 * @param node Cannot be NULL.
 */
static inline const float* gfx_snode_get_mlocal(GFXSpatialNode* node)
{
	assert(node != NULL);

	return node->mlocal.values;
}

/**
 * Initializes a spatial node.
 * The object pointed to by node cannot be moved or copied!
 * @param node Cannot be NULL.
 * @see gfx_node_init.
 */
GFX_API bool gfx_snode_init(GFXSpatialNode* node, const char* name);

/**
 * Clears a spatial node, invalidating the contents of `node`.
 * @param node Cannot be NULL.
 * @see gfx_node_clear.
 */
GFX_API void gfx_snode_clear(GFXSpatialNode* node);


#endif
