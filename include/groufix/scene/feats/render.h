/**
 * This file is part of groufix.
 * Copyright (c) Stef Velzel. All rights reserved.
 *
 * groufix : graphics engine produced by Stef Velzel.
 * www     : <www.vuzzel.nl>
 */


#ifndef GFX_SCENE_FEATS_RENDER_H
#define GFX_SCENE_FEATS_RENDER_H

#include "groufix/containers/vec.h"
#include "groufix/core/renderer.h"
#include "groufix/scene/feat.h"
#include "groufix/scene/props.h"
#include "groufix/def.h"


/**
 * Render feature definition.
 */
typedef struct GFXRenderFeature
{
	GFXFeature base;

	// Render data.
	GFXPass*      pass;
	GFXTechnique* technique;
	GFXPrimitive* primitive;
	GFXVec        sets; // Stores GFXSet*.

	const GFXRenderState* state;

	// Node mglobal.
	GFXValueProperty* mglobal;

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
 */
GFX_API void gfx_rfeat_init(GFXRenderFeature* feat);

/**
 * Clears a render feature, invalidating the contents of `feat`.
 * @param feat Cannot be NULL, must not be linked to a node.
 */
GFX_API void gfx_rfeat_clear(GFXRenderFeature* feat);


#endif
