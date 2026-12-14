/**
 * This file is part of groufix.
 * Copyright (c) Stef Velzel. All rights reserved.
 *
 * groufix : graphics engine produced by Stef Velzel.
 * www     : <www.vuzzel.nl>
 */


#ifndef GFX_SCENE_NODES_RENDER_H
#define GFX_SCENE_NODES_RENDER_H

#include "groufix/scene/feats/render.h"
#include "groufix/scene/nodes/spatial.h"
#include "groufix/def.h"


/**
 * Render node property definition.
 */
typedef struct GFXRenderNode
{
	GFXSpatialNode   base;
	GFXRenderFeature feat;

} GFXRenderNode;


/**
 * Render node meta-type.
 */
#define GFX_RENDER_NODE_TYPE (&gfx_render_node_type)

GFX_API const GFXNodeType gfx_render_node_type;


/**
 * Initializes a render node.
 * The object pointed to by node cannot be moved or copied!
 * @param node Cannot be NULL.
 * @see gfx_snode_init.
 */
GFX_API bool gfx_rnode_init(GFXRenderNode* node, const char* name);

/**
 * Clears a render node, invalidating the contents of `node`.
 * @param node Cannot be NULL.
 * @see gfx_snode_clear.
 */
GFX_API void gfx_rnode_clear(GFXRenderNode* node);


#endif
