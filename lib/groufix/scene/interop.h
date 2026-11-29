/**
 * This file is part of groufix.
 * Copyright (c) Stef Velzel. All rights reserved.
 *
 * groufix : graphics engine produced by Stef Velzel.
 * www     : <www.vuzzel.nl>
 */


#ifndef GFX_SCENE_INTEROP_H_
#define GFX_SCENE_INTEROP_H_

#include "groufix/scene/node.h"
#include "groufix/scene.h"


/****************************
 * Scene tree management.
 ****************************/

/**
 * Recursively set the dirty flag of a node and its children.
 * @param node Cannot be NULL.
 */
void gfx_node_propagate_dirty_(GFXNode* node);

/**
 * Adds a node to a scene's process list.
 * Assumes node is not yet added to scene!
 * @param scene Cannot be NULL.
 * @param node  Cannot be NULL.
 * @return Zero when out of memory.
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
