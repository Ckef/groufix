/**
 * This file is part of groufix.
 * Copyright (c) Stef Velzel. All rights reserved.
 *
 * groufix : graphics engine produced by Stef Velzel.
 * www     : <www.vuzzel.nl>
 */

#include "groufix/scene/feats/render.h"
#include "groufix/scene/node.h"


/****************************
 * GFXRenderFeature implementation of the process callback.
 */
static void gfx_rfeat_process_(GFXFeature* feat, GFXNode* node, GFXScene* scene)
{
	GFXRenderFeature* rFeat = (GFXRenderFeature*)feat;

	// Call updater if flagged dirty.
	if (rFeat->dirty.value)
	{
		if (
			rFeat->render.list != NULL && rFeat->render.ind != 0 &&
			rFeat->mglobal != NULL && rFeat->update != NULL)
		{
			// Get cull list element data & mglobal value.
			void* elem =
				gfx_cull_list_get(rFeat->render.list, rFeat->render.ind);
			const float* value =
				gfx_value_prop_get(rFeat->mglobal);

			rFeat->update(rFeat->render.list, elem, value);
		}

		// Reset own dirty flag.
		rFeat->dirty.value = 0;
	}
}

/****************************
 * GFXRenderFeature.dirty.prop setter implementation.
 */
static bool gfx_rfeat_dirty_set_(GFXValueProperty* prop, const void* values)
{
	GFXRenderFeature* feat = GFX_PROP_OBJ(prop, GFXRenderFeature, dirty.prop);
	GFXValueProperty* forward = feat->dirty.forward;
	const bool flag = *(const bool*)values;

	// Forward request.
	// Do not do anything else on failure.
	if (
		forward != NULL &&
		forward->prop.type == GFX_PROP_BOOL &&
		forward->count == 1 &&
		!gfx_value_prop_set(forward, values))
	{
		return 0;
	}

	// ONLY set own dirty flag if setting to 1.
	// Updates should still happen when reset by the user.
	if (flag) feat->dirty.value = flag;

	return 1;
}

/****************************
 * GFXRenderFeature.dirty.prop getter implementation.
 */
static const void* gfx_rfeat_dirty_get_(GFXValueProperty* prop)
{
	GFXRenderFeature* feat = GFX_PROP_OBJ(prop, GFXRenderFeature, dirty.prop);
	GFXValueProperty* forward = feat->dirty.forward;

	// Forward request.
	if (
		forward != NULL &&
		forward->prop.type == GFX_PROP_BOOL &&
		forward->count == 1)
	{
		return gfx_value_prop_get(feat->dirty.forward);
	}

	// Return own if incompatible forward.
	return &feat->dirty.value;
}

/****************************
 * gfx_render_feat_type implementation of the alloc.init function.
 */
static bool gfx_render_feat_type_init_(void* feat)
{
	gfx_rfeat_init(feat);
	return 1;
}

/****************************
 * gfx_render_feat_type implementation of the alloc.clear function.
 */
static void gfx_render_feat_type_clear_(void* feat)
{
	gfx_rfeat_clear(feat);
}

/****************************
 * gfx_render_feat_type implementation of the node.push function.
 */
static void gfx_render_feat_type_push_(void* feat, GFXNode* node)
{
	GFXRenderFeature* rFeat = feat;

	// Get node mglobal.
	GFXValueProperty* mglobal =
		(GFXValueProperty*)gfx_node_get(node, "mglobal");

	if (
		mglobal != NULL &&
		mglobal->prop.type == GFX_PROP_FLOAT &&
		mglobal->count == 16)
	{
		rFeat->mglobal = mglobal;
	}

	// Insert a proxy in front of node's dirty flag.
	rFeat->dirty.forward = (GFXValueProperty*)gfx_node_get(node, "dirty");
	gfx_node_set(node, &rFeat->dirty.prop.prop, "dirty");
}

/****************************
 * gfx_render_feat_type implementation of the node.pop function.
 */
static void gfx_render_feat_type_pop_(void* feat, GFXNode* node)
{
	GFXRenderFeature* rFeat = feat;

	// Unset node mglobal.
	rFeat->mglobal = NULL;

	// Undo dirty flag proxy.
	gfx_node_set(node, (GFXProperty*)rFeat->dirty.forward, "dirty");
	rFeat->dirty.forward = NULL;
}


/****************************/
const GFXFeatureType gfx_render_feat_type =
{
	.name = "RenderFeature",
	.inherits = NULL,

	.alloc = {
		.size = sizeof(GFXRenderFeature),
		.init = gfx_render_feat_type_init_,
		.clear = gfx_render_feat_type_clear_
	},

	.node = {
		.push = gfx_render_feat_type_push_,
		.pop = gfx_render_feat_type_pop_
	}
};


/****************************/
GFX_API void gfx_rfeat_init(GFXRenderFeature* feat)
{
	assert(feat != NULL);

	// Initialize feature.
	feat->base = (GFXFeature){
		.type = GFX_RENDER_FEAT_TYPE,
		.enter = NULL,
		.leave = NULL,
		.process = gfx_rfeat_process_
	};

	feat->mglobal = NULL;
	feat->update = NULL;
	feat->render.list = NULL;
	feat->render.ind = 0;

	// Initialize dirty flag (proxy) property.
	gfx_bool_prop(
		&feat->dirty.prop, 1,
		gfx_rfeat_dirty_set_,
		gfx_rfeat_dirty_get_);

	feat->dirty.forward = NULL;
	feat->dirty.value = 0;
}

/****************************/
GFX_API void gfx_rfeat_clear(GFXRenderFeature* feat)
{
	assert(feat != NULL);

	// TODO: Probably erase itself from the cull list?

	// Leave all values, feat is invalidated.
}
