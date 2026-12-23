/**
 * This file is part of groufix.
 * Copyright (c) Stef Velzel. All rights reserved.
 *
 * groufix : graphics engine produced by Stef Velzel.
 * www     : <www.vuzzel.nl>
 */


#ifndef GFX_SCENE_H
#define GFX_SCENE_H

#include "groufix/containers/dict.h"
#include "groufix/containers/list.h"
#include "groufix/containers/vec.h"
#include "groufix/scene/node.h"
#include "groufix/def.h"


/**
 * Scene definition.
 */
typedef struct GFXScene
{
	GFXNode root;
	GFXList dirty; // References GFXNode.

	// Process list.
	struct
	{
		GFXVec  list;    // Stores GFXNode*.
		GFXDict removed; // Stores GFXNode* : any.
		char    dirty;   // Unsorted = 0x01, shrunk = 0x02.

		GFXNode** copy; // To be iterated.
		size_t    copySize;

	} process;

} GFXScene;


/**
 * Root node meta-type.
 */
#define GFX_ROOT_NODE_TYPE (&gfx_root_node_type)

GFX_API const GFXNodeType gfx_root_node_type;


/**
 * Adds a child to the scene's root node.
 * @param scene Cannot be NULL.
 * @param child Cannot be NULL.
 */
static inline bool gfx_scene_add_child(GFXScene* scene, GFXNode* child)
{
	assert(scene != NULL);
	assert(child != NULL);

	return gfx_node_add_child(&scene->root, child);
}

/**
 * Retrieves a child of a scene's root node.
 * @param scene Cannot be NULL.
 * @param index Must be < scene->root.children.items.size.
 * @return Never NULL.
 */
static inline GFXNode* gfx_scene_get_child(GFXScene* scene, size_t index)
{
	assert(scene != NULL);
	assert(index < scene->root.children.items.size);

	return gfx_node_get_child(&scene->root, index);
}

/**
 * Erases a child of a scene's root node, setting the child's parent to NULL.
 * @param scene Cannot be NULL.
 * @param index Must be < scene->root.children.items.size.
 */
static inline bool gfx_scene_erase_child(GFXScene* scene, size_t index)
{
	assert(scene != NULL);
	assert(index < scene->root.children.items.size);

	return gfx_node_erase_child(&scene->root, index);
}

/**
 * Sets the process callback of a scene's root node.
 * @param scene Cannot be NULL.
 */
static inline bool gfx_scene_set_process(GFXScene* scene, GFXFuncPropertyFn fn, intmax_t ctx)
{
	assert(scene != NULL);

	return gfx_node_set_process(&scene->root, fn, ctx);
}

/**
 * Initializes a scene.
 * The object pointed to by scene cannot be moved or copied!
 * @param scene Cannot be NULL.
 * @return Zero when out of memory.
 */
GFX_API bool gfx_scene_init(GFXScene* scene);

/**
 * Clears a scene, invalidating the contents of `scene`.
 * @param scene Cannot be NULL.
 */
GFX_API void gfx_scene_clear(GFXScene* scene);

/**
 * Processes a scene, calling all relevant process callbacks.
 * Nodes of this scene cannot be cleared during processing!
 * However, the scene may otherwise be freely modified.
 * @param scene Cannot be NULL.
 * @return Zero when out of memory.
 */
GFX_API bool gfx_scene_process(GFXScene* scene);


#endif
