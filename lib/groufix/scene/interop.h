/**
 * This file is part of groufix.
 * Copyright (c) Stef Velzel. All rights reserved.
 *
 * groufix : graphics engine produced by Stef Velzel.
 * www     : <www.vuzzel.nl>
 */


#ifndef GFX_SCENE_INTEROP_H_
#define GFX_SCENE_INTEROP_H_

// IWYU pragma: begin_exports

#include "groufix/scene/feat.h"
#include "groufix/scene/node.h"
#include "groufix/scene/props.h"
#include "groufix/scene.h"

// IWYU pragma: end_exports


/****************************
 * Scene tree management.
 ****************************/

/**
 * Adds a node to a scene's process list.
 * Assumes node is not yet added to scene!
 * @param scene Cannot be NULL.
 * @param node  Cannot be NULL, its `scene` field must be set to scene.
 * @return Zero when out of memory.
 *
 * Failure is considered fatal, node will not be processed.
 */
bool gfx_scene_add_process_node_(GFXScene* scene, GFXNode* node);

/**
 * Removes a node from a scene's process list.
 * Assumes node has been added to scene!
 * @param scene Cannot be NULL.
 * @param node  Cannot be NULL.
 */
void gfx_scene_remove_process_node_(GFXScene* scene, GFXNode* node);


#endif
