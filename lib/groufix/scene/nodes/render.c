/**
 * This file is part of groufix.
 * Copyright (c) Stef Velzel. All rights reserved.
 *
 * groufix : graphics engine produced by Stef Velzel.
 * www     : <www.vuzzel.nl>
 */

#include "groufix/scene/nodes/render.h"


/****************************
 * gfx_render_node_type implementation of the alloc.init function.
 */
static bool gfx_render_node_type_init_(void* node, const char* name, const GFXNodeType* type)
{
	return gfx_rnode_init(node, name);
}

/****************************
 * gfx_render_node_type implementation of the alloc.clear function.
 */
static void gfx_render_node_type_clear_(void* node, const GFXNodeType* type)
{
	gfx_rnode_clear(node);
}


/****************************/
const GFXNodeType gfx_render_node_type =
{
	.name = "RenderNode",
	.inherits = GFX_SPATIAL_NODE_TYPE,

	.alloc = {
		.size = sizeof(GFXRenderNode),
		.align = alignof(GFXRenderNode),

		.init = gfx_render_node_type_init_,
		.clear = gfx_render_node_type_clear_
	}
};


/****************************/
GFX_API bool gfx_rnode_init(GFXRenderNode* node, const char* name)
{
	assert(node != NULL);

	if (!gfx_snode_init(&node->base, name))
		return 0;

	node->base.base.type = GFX_RENDER_NODE_TYPE;

	// Initialize render feature.
	gfx_rfeat_init(&node->feat, NULL, NULL);

	if (!gfx_node_push_feat(&node->base.base, &node->feat.base))
	{
		gfx_rfeat_clear(&node->feat);
		gfx_snode_clear(&node->base);
		return 0;
	}

	return 1;
}

/****************************/
GFX_API void gfx_rnode_clear(GFXRenderNode* node)
{
	assert(node != NULL);

	gfx_snode_clear(&node->base);
	gfx_rfeat_clear(&node->feat);

	// Leave all values, node is invalidated.
}
