/**
 * This file is part of groufix.
 * Copyright (c) Stef Velzel. All rights reserved.
 *
 * groufix : graphics engine produced by Stef Velzel.
 * www     : <www.vuzzel.nl>
 */

#include "groufix/core/log.h"
#include "groufix/scene/feats/render.h"
#include "groufix/scene/node.h"
#include <string.h>


/****************************
 * Cull list element definition.
 */
typedef struct GFXListElem_
{
	GFXCullList* list;
	GFXCullInd   ind;

	void (*update)(GFXCullList*, void*, const float*);

} GFXListElem_;


/****************************
 * GFXRenderFeature push implementation of the updater.
 */
static void gfx_rfeat_push_update_(GFXCullList* list, void* elem, const float* value)
{
	GFXDrawList* dList = (GFXDrawList*)list;

	// Simply set it, push range size guaranteed to be
	// large enough by gfx_rfeat_render_list_push!
	void* data = gfx_render_list_push_range(dList, elem);
	memcpy(data, value, sizeof(float) * 16);
}

/****************************
 * GFXRenderFeature implementation of the process callback.
 */
static void gfx_rfeat_process_(GFXFeature* feat, GFXNode* node, GFXScene* scene)
{
	GFXRenderFeature* rFeat = (GFXRenderFeature*)feat;

	const bool visible = rFeat->visible.new;
	const bool visibleDirty = visible != rFeat->visible.old;

	// Nothing to do if not flagged dirty.
	if (!rFeat->base.dirty && !visibleDirty)
		return;

	// If invisible AND not becoming invisible, nothing to do.
	if (!visible && !visibleDirty)
		goto reset;

	// To update we need to traverse all cull list references.
	// Nothing to do if there are no cull lists.
	if (rFeat->render.count == 0)
		goto reset;

	// Get node mglobal's value, rFeat->mglobal is guaranteed
	// to be non-NULL by gfx_render_feat_type_push_!
	// Do not actually update mglobal if not visible!
	const float* pmglobal = (rFeat->base.dirty && visible) ?
		gfx_value_prop_get(rFeat->mglobal) : NULL;

	if (pmglobal == NULL && !visibleDirty)
		goto reset;

	// Set visible & call all updaters.
	if (rFeat->render.count == 1)
	{
		// Update single element.
		if (visibleDirty)
			gfx_cull_list_set_visible(
				rFeat->render.list, rFeat->render.ind, visible);

		if (pmglobal != NULL)
			rFeat->render.update(
				rFeat->render.list,
				gfx_cull_list_get(rFeat->render.list, rFeat->render.ind),
				pmglobal);
	}
	else
	{
		// Update all multiple elements.
		for (size_t i = 0; i < rFeat->render.multiple.size; ++i)
		{
			GFXListElem_* lElem = gfx_vec_at(&rFeat->render.multiple, i);

			if (visibleDirty)
				gfx_cull_list_set_visible(
					lElem->list, lElem->ind, visible);

			if (pmglobal != NULL)
				lElem->update(
					lElem->list,
					gfx_cull_list_get(lElem->list, lElem->ind), pmglobal);
		}
	}

	// Reset the dirty flags.
reset:
	rFeat->base.dirty = 0;
	rFeat->visible.old = rFeat->visible.new;
}

/****************************
 * GFXRenderFeature.visible.prop setter implementation.
 */
static bool gfx_rfeat_visible_set_(GFXValueProperty* prop, const void* values)
{
	GFXRenderFeature* feat = GFX_OBJ_FROM_FIELD(prop, GFXRenderFeature, visible.prop);
	const bool flag = *(const bool*)values;

	feat->visible.new = flag;

	// Also flag the node mglobal dirty if becoming visible.
	// We need to do this because we do not update mglobal when invisible!
	if (flag && feat->visible.old != flag)
		feat->base.dirty = 1;

	return 1;
}

/****************************
 * GFXRenderFeature.visible.prop getter implementation.
 */
static const void* gfx_rfeat_visible_get_(GFXValueProperty* prop)
{
	GFXRenderFeature* feat = GFX_OBJ_FROM_FIELD(prop, GFXRenderFeature, visible.prop);

	return &feat->visible.new;
}

/****************************
 * gfx_render_feat_type implementation of the alloc.init function.
 */
static bool gfx_render_feat_type_init_(void* feat)
{
	gfx_rfeat_init(feat, NULL, NULL);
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
static bool gfx_render_feat_type_push_(void* feat, GFXNode* node)
{
	GFXRenderFeature* rFeat = feat;

	// Get node mglobal.
	// Fail if it's not there, as it renders the feature useless.
	GFXValueProperty* mglobal =
		(GFXValueProperty*)gfx_node_get(node, "mglobal");

	if (
		mglobal == NULL ||
		mglobal->prop.type != GFX_PROP_FLOAT ||
		mglobal->count != 16)
	{
		gfx_log_error(
			"Could not link a render feature to a node, "
			"node does not have a 4x4 float matrix as 'mglobal' property.");

		return 0;
	}

	rFeat->mglobal = mglobal;

	// Set node visible property.
	if (gfx_node_get(node, "visible") == NULL)
		gfx_node_set(node, &rFeat->visible.prop.prop, "visible");
	else
		gfx_log_warn(
			"Could not set 'visible' property of a node, "
			"render feature visibility will not be exposed by the node.");

	return 1;
}

/****************************
 * gfx_render_feat_type implementation of the node.pop function.
 */
static void gfx_render_feat_type_pop_(void* feat, GFXNode* node)
{
	GFXRenderFeature* rFeat = feat;

	// Unset node mglobal.
	rFeat->mglobal = NULL;

	// Unset node visible property if set to this feat.
	if (gfx_node_get(node, "visible") == &rFeat->visible.prop.prop)
		gfx_node_set(node, NULL, "visible");
}


/****************************/
const GFXFeatureType gfx_render_feat_type =
{
	.name = "RenderFeature",
	.inherits = NULL,

	.alloc = {
		.size = sizeof(GFXRenderFeature),
		.align = alignof(GFXRenderFeature),

		.init = gfx_render_feat_type_init_,
		.clear = gfx_render_feat_type_clear_
	},

	.node = {
		.push = gfx_render_feat_type_push_,
		.pop = gfx_render_feat_type_pop_
	}
};


/****************************/
GFX_API void gfx_rfeat_init(GFXRenderFeature* feat,
                            void (*enter)(GFXFeature*, GFXNode*, GFXScene*),
                            void (*leave)(GFXFeature*, GFXNode*, GFXScene*))
{
	assert(feat != NULL);

	// Initialize feature.
	feat->base = (GFXFeature){
		.type = GFX_RENDER_FEAT_TYPE,
		.enter = enter,
		.leave = leave,
		.process = gfx_rfeat_process_
	};

	feat->mglobal = NULL;
	feat->render.count = 0;

	// Initialize visiblity property.
	gfx_bool_prop(
		&feat->visible.prop, 1,
		gfx_rfeat_visible_set_,
		gfx_rfeat_visible_get_);

	feat->visible.new = 1; // Default to visible!
	feat->visible.old = 1;
}

/****************************/
GFX_API void gfx_rfeat_clear(GFXRenderFeature* feat)
{
	assert(feat != NULL);

	// Erase all currently held cull list element.
	if (feat->render.count == 1)
	{
		// Erase single element.
		gfx_cull_list_erase(feat->render.list, feat->render.ind);
	}

	else if (feat->render.count > 1)
	{
		// Erase all multiple elements.
		for (size_t i = 0; i < feat->render.multiple.size; ++i)
		{
			GFXListElem_* elem = gfx_vec_at(&feat->render.multiple, i);
			gfx_cull_list_erase(elem->list, elem->ind);
		}

		gfx_vec_clear(&feat->render.multiple);
	}

	// Reset the render feature.
	feat->render.count = 0;
}

/****************************
 * References a new cull list element at the render feature.
 * @param feat Cannot be NULL.
 * @param elem Cannot be NULL.
 * @return Zero on failure; cull list element erased from cull list!
 */
static bool gfx_rfeat_list_(GFXRenderFeature* feat, GFXListElem_* elem)
{
	assert(feat != NULL);
	assert(elem != NULL);

	// No elements stored yet.
	if (feat->render.count == 0)
	{
		// Set a single element.
		feat->render.size = 1;
		feat->render.list = elem->list;
		feat->render.ind = elem->ind;
		feat->render.update = elem->update;
	}

	// Only a single element stored.
	else if (feat->render.count == 1)
	{
		// Convert the single element to multiple elements.
		GFXListElem_ elems[] = {{
			.list = feat->render.list,
			.ind = feat->render.ind,
			.update = feat->render.update
		},
			*elem
		};

		// Initialize multiple elements.
		GFXVec multiple;
		gfx_vec_init(&multiple, sizeof(GFXListElem_));

		if (!gfx_vec_push(&multiple, 2, elems))
		{
			gfx_vec_clear(&multiple);
			goto erase;
		}

		// Set multiple elements.
		feat->render.multiple = multiple;
	}

	// Multiple elements stored already.
	// Simply add to the multiple elements.
	else if (!gfx_vec_push(&feat->render.multiple, 1, elem))
		goto erase;

	// And flag dirty, new element not yet updated!
	feat->base.dirty = 1;

	return 1;


	// Erase cull list element on failure.
erase:
	gfx_cull_list_erase(elem->list, elem->ind);
	return 0;
}

/****************************/
GFX_API bool gfx_rfeat_list(GFXRenderFeature* feat,
                            GFXCullList* list, const void* elem,
                            void (*update)(GFXCullList*, void*, const float*))
{
	assert(feat != NULL);
	assert(list != NULL);
	assert(update != NULL);

	// First add a new cull list element.
	GFXCullInd ind = gfx_cull_list_add(list, elem, feat->visible.new);
	if (ind == 0) return 0;

	// Then reference it.
	GFXListElem_ lElem = {
		.list = list,
		.ind = ind,
		.update = update
	};

	// Erases the cull list element on failure!
	return gfx_rfeat_list_(feat, &lElem);
}

/****************************/
GFX_API bool gfx_rfeat_render_list(GFXRenderFeature* feat,
                                   GFXRenderList* list, const void* elem,
                                   const GFXRenderable* renderable,
                                   size_t numSets, GFXSet** sets,
                                   size_t numDynamics, const uint32_t* offsets,
                                   uint32_t pushSize, const void* push,
                                   void (*update)(GFXCullList*, void*, const float*))
{
	// Relies on gfx_render_list_add for most asserts.

	assert(feat != NULL);
	assert(list != NULL);
	assert(update != NULL);

	// First add a new render list element.
	GFXCullInd ind = gfx_render_list_add(
		list, elem, renderable,
		numSets, sets, numDynamics, offsets,
		pushSize, push, feat->visible.new);

	if (ind == 0) return 0;

	// Then reference it.
	GFXListElem_ lElem = {
		.list = &list->base.base,
		.ind = ind,
		.update = update
	};

	// Erases the cull list element on failure!
	return gfx_rfeat_list_(feat, &lElem);
}

/****************************/
GFX_API bool gfx_rfeat_render_list_push(GFXRenderFeature* feat,
                                        GFXRenderList* list, const void* elem,
                                        const GFXRenderable* renderable,
                                        size_t numSets, GFXSet** sets,
                                        size_t numDynamics, const uint32_t* offsets)
{
	// Relies on gfx_render_list_add for most asserts.

	assert(feat != NULL);
	assert(list != NULL);
	assert(list->pushSize >= sizeof(float) * 16);

	// First add a new render list element.
	GFXCullInd ind = gfx_render_list_add(
		list, elem, renderable,
		numSets, sets, numDynamics, offsets,
		0, NULL, feat->visible.new);

	if (ind == 0) return 0;

	// Then reference it.
	GFXListElem_ lElem = {
		.list = &list->base.base,
		.ind = ind,
		.update = gfx_rfeat_push_update_
	};

	// Erases the cull list element on failure!
	return gfx_rfeat_list_(feat, &lElem);
}

/****************************/
GFX_API void* gfx_rfeat_get(GFXRenderFeature* feat, size_t index)
{
	assert(feat != NULL);
	assert(index < feat->render.count);

	if (feat->render.count == 1)
	{
		// Get element data from single element.
		return gfx_cull_list_get(feat->render.list, feat->render.ind);
	}
	else
	{
		// Get element data from one of multiple elements.
		GFXListElem_* elem = gfx_vec_at(&feat->render.multiple, index);
		return gfx_cull_list_get(elem->list, elem->ind);
	}
}
