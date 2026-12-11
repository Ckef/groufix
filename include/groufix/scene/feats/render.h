/**
 * This file is part of groufix.
 * Copyright (c) Stef Velzel. All rights reserved.
 *
 * groufix : graphics engine produced by Stef Velzel.
 * www     : <www.vuzzel.nl>
 */


#ifndef GFX_SCENE_FEATS_RENDER_H
#define GFX_SCENE_FEATS_RENDER_H

#include "groufix/core/renderer.h"
#include "groufix/drawers/lists.h"
#include "groufix/scene/feat.h"
#include "groufix/scene/props.h"
#include "groufix/def.h"


/**
 * Render feature definition.
 */
typedef struct GFXRenderFeature
{
	GFXFeature base;

	// Node mglobal.
	GFXValueProperty* mglobal;

	// mglobal updater.
	void (*update)(GFXCullList*, void*, const float*);


	// Render data.
	struct
	{
		GFXCullList* list;
		GFXCullInd   ind;

	} render;

	// Dirty flag proxy.
	struct
	{
		GFXValueProperty  prop;
		GFXValueProperty* forward;
		bool              value;

	} dirty;

} GFXRenderFeature;


/**
 * Render feature meta-type.
 */
#define GFX_RENDER_FEAT_TYPE (&gfx_render_feat_type)

GFX_API const GFXFeatureType gfx_render_feat_type;


/**
 * Initializes a render feature.
 * @param feat Cannot be NULL.
 *
 * The enter and leave callbacks can be used to dynamically reference
 * a new element at a cull list (or derivatives thereof).
 *
 * feat->base.(enter|leave) may both be freely set after initialization.
 * However, enter will not be triggered when its node has already entered
 * and leave will not be triggered when its node has already left a scene.
 */
GFX_API void gfx_rfeat_init(GFXRenderFeature* feat,
                            void (*enter)(GFXFeature*, GFXNode*, GFXScene*),
                            void (*leave)(GFXFeature*, GFXNode*, GFXScene*));

/**
 * Clears the content of a render feature.
 * Erases any currently held cull list element.
 * Must be unlinked from any node manually, may be done after clearing.
 * @param feat Cannot be NULL.
 */
GFX_API void gfx_rfeat_clear(GFXRenderFeature* feat);

/**
 * Reference a new element of a cull (not render!) list at a render feature.
 * Will first clear, erasing any currently held cull list element.
 * @param feat   Cannot be NULL.
 * @param update Cannot be NULL.
 * @return Non-zero on success.
 * @see gfx_cull_list_add.
 *
 * 'update' takes list, the new element pointer from that list
 * and the column-major 4x4 global transform matrix to update to.
 */
GFX_API bool gfx_rfeat_list(GFXRenderFeature* feat,
                            GFXCullList* list, const void* elem,
                            void (*update)(GFXCullList*, void*, const float*),
                            bool visible);

/**
 * Reference a new element of a render list at a render feature.
 * MUST be used for render lists, cannot use gfx_rfeat_list!
 * @see gfx_rfeat_list.
 * @see gfx_render_list_add.
 */
GFX_API bool gfx_rfeat_render_list(GFXRenderFeature* feat,
                                   GFXRenderList* list, const void* elem,
                                   const GFXRenderable* renderable,
                                   size_t numSets, GFXSet** sets,
                                   size_t numDynamics, const uint32_t* offsets,
                                   uint32_t pushSize, const void* push,
                                   void (*update)(GFXCullList*, void*, const float*),
                                   bool visible);

/**
 * Reference a new element of a render list at a render feature.
 * Pushes the global transform matrix to the first bytes of the push range.
 * list->pushSize must be large enough to hold a 4x4 float matrix.
 * @see gfx_rfeat_render_list.
 */
GFX_API bool gfx_rfeat_render_list_push(GFXRenderFeature* feat,
                                        GFXRenderList* list, const void* elem,
                                        const GFXRenderable* renderable,
                                        size_t numSets, GFXSet** sets,
                                        size_t numDynamics, const uint32_t* offsets,
                                        bool visible);


#endif
