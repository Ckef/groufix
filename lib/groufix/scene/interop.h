/**
 * This file is part of groufix.
 * Copyright (c) Stef Velzel. All rights reserved.
 *
 * groufix : graphics engine produced by Stef Velzel.
 * www     : <www.vuzzel.nl>
 */


#ifndef GFX_SCENE_INTEROP_H_
#define GFX_SCENE_INTEROP_H_

#include "groufix/scene/feat.h"
#include "groufix/scene/node.h"
#include "groufix/scene.h"


/****************************
 * Scene tree management.
 ****************************/

/**
 * Calls a specific callback of a node and all its features.
 * `node` is of type GFXNode* and `scene` is of type GFXScene*.
 */
#define GFX_NODE_CALLBACK_(node, cb, scene) \
	do { \
		GFXProperty* arg = &(scene)->root.prop; \
		gfx_func_prop_call(&(node)->cb, 1, &arg); \
		for ( \
			GFXFeature* feat = (node)->feats.first; \
			feat != NULL; \
			feat = feat->next) \
		{ \
			if (feat->cb != NULL) \
				feat->cb(feat, node, scene); \
		} \
	} while (0)


/**
 * Recursively set the dirty flag of a node, its features and its children.
 * @param node Cannot be NULL.
 */
void gfx_node_propagate_dirty_(GFXNode* node);

/**
 * Adds a node to a scene's process list.
 * Assumes node is not yet added to scene!
 * @param scene Cannot be NULL.
 * @param node  Cannot be NULL.
 * @return Zero when out of memory.
 *
 * Failure is considered fatal, node will not be processed.
 */
bool gfx_scene_add_node_(GFXScene* scene, GFXNode* node);

/**
 * Removes a node from a scene's process list.
 * Assumes node has been added to scene!
 * @param scene Cannot be NULL.
 * @param node  Cannot be NULL.
 */
void gfx_scene_remove_node_(GFXScene* scene, GFXNode* node);


#endif
