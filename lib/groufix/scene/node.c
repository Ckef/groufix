/**
 * This file is part of groufix.
 * Copyright (c) Stef Velzel. All rights reserved.
 *
 * groufix : graphics engine produced by Stef Velzel.
 * www     : <www.vuzzel.nl>
 */

#include "groufix/core/log.h"
#include "groufix/scene/interop.h"


// Checks if a node is in the dirty list of a scene.
#define GFX_NODE_IS_DIRTY_(node) \
	(node->feats.dirty.next != &node->feats.dirty)

// Add a node to the dirty list of a scene, iff it needs processing on dirty.
#define GFX_SCENE_SET_DIRTY_(scene, node) \
	do { \
		if (!GFX_NODE_IS_DIRTY_(node) && node->feats.processes > 0) \
			gfx_list_insert_after( \
				&(scene)->dirty, &node->feats.dirty, NULL); \
	} while (0)

// Remove a node from the dirty list of a scene.
#define GFX_SCENE_UNSET_DIRTY_(scene, node) \
	do { \
		if (GFX_NODE_IS_DIRTY_(node)) { \
			gfx_list_erase(&(scene)->dirty, &node->feats.dirty); \
			node->feats.dirty.next = &node->feats.dirty; \
		} \
	} while (0) \


/****************************
 * Checks whether or not setting a new parent of a node
 * will result in cycles in the node's tree.
 * @return Non-zero if no cycles will be created.
 */
static bool gfx_check_cycles_(GFXNode* node, GFXNode* parent)
{
	// Keep following parents.
	while (parent != NULL)
	{
		// Check if we ended up back at node.
		if (parent == node)
		{
			gfx_log_error("A node tree cannot contain cycles.");
			return 0;
		}

		// No cycle yet, check parent.
		parent = gfx_node_get_parent(parent);
	}

	return 1;
}

/****************************
 * Flags a node dirty, adding itself to the dirty list of its scene
 * and setting its "dirty" property, if they exists.
 */
static void gfx_node_set_dirty_(GFXNode* node)
{
	// Add this node to the dirty list of its scene.
	if (node->scene != NULL)
		GFX_SCENE_SET_DIRTY_(node->scene, node);

	// Check if the node's dirty property exists and
	// is a boolean value property of count 1.
	GFXValueProperty* dirty =
		(GFXValueProperty*)gfx_node_get(node, "dirty");

	if (
		dirty != NULL &&
		dirty->prop.type == GFX_PROP_BOOL &&
		dirty->count == 1)
	{
		const bool flag = 1;
		gfx_value_prop_set(dirty, &flag);
	}
}

/****************************
 * Sets a node's scene, triggering its enter callbacks and
 * adding it to the process and dirty lists of its scene.
 * Does nothing if node's scene is already set correctly.
 * @param node Cannot be NULL.
 *
 * `node` may not have a scene, unless it is `scene` already.
 */
static void gfx_node_set_scene_(GFXNode* node, GFXScene* scene)
{
	assert(node != NULL);
	assert(node->scene == NULL || node->scene == scene);

	// Enter new scene.
	if (node->scene != scene)
	{
		// Set node's scene pointer.
		node->scene = scene;

		// Add to dirty list of new scene.
		GFX_SCENE_SET_DIRTY_(scene, node);

		// Add to process list of new scene.
		if (node->process.fn != NULL)
			gfx_scene_add_process_node_(scene, node);

		// Trigger enter callback after updating.
		GFXProperty* arg = &scene->root.prop;
		gfx_func_prop_call(&node->enter, 1, &arg);
	}
}

/****************************
 * Unsets the node's scene, triggering its leave callbacks and
 * removing it from the process and dirty lists of its scene.
 * Does nothing if the node's scene is already unset.
 * @param node Cannot be NULL.
 */
static void gfx_node_unset_scene_(GFXNode* node)
{
	assert(node != NULL);

	// Leave old scene.
	if (node->scene != NULL)
	{
		// Trigger leave callback before updating.
		GFXProperty* arg = &node->scene->root.prop;
		gfx_func_prop_call(&node->leave, 1, &arg);

		// Remove from dirty list of old scene.
		GFX_SCENE_UNSET_DIRTY_(node->scene, node);

		// Remove from process list of old scene.
		if (node->process.fn != NULL)
			gfx_scene_remove_process_node_(node->scene, node);

		// Unset node's scene pointer.
		node->scene = NULL;
	}
}

/****************************
 * Recursively propagate the scene, depth and dirty flag to a node's children.
 * Does NOT set the scene, depth or dirty flag of node itself!
 * @param node Cannot be NULL.
 */
static void gfx_node_propagate_(GFXNode* node)
{
	assert(node != NULL);

	// Get new scene & depth of all children.
	GFXScene* scene = node->scene;
	const unsigned int depth = node->depth.value + 1;

	// Loop over all children.
	for (size_t i = 0; i < node->children.items.size; ++i)
	{
		GFXNode* child = gfx_node_get_child(node, i);

		// Unset old scene, potentially triggering leave.
		if (child->scene != scene)
			gfx_node_unset_scene_(child);

		// Set depth of this child.
		child->depth.value = depth;

		// Flag this child as dirty, before setting the new scene.
		gfx_node_set_dirty_(child);

		// Set new scene, potentially triggering enter.
		gfx_node_set_scene_(child, scene);

		// Propagate to its children.
		gfx_node_propagate_(child);
	}
}

/****************************
 * GFXNode.name setter implementation.
 */
static bool gfx_node_name_set_(GFXStringProperty* prop, const char* str)
{
	GFXNode* node = GFX_OBJ_FROM_FIELD(prop, GFXNode, name);

	return gfx_string_prop_store(&node->name, str);
}

/****************************
 * GFXNode.parent setter implementation.
 */
static bool gfx_node_parent_set_(GFXLinkProperty* prop, GFXProperty* follow)
{
	GFXNode* node = GFX_OBJ_FROM_FIELD(prop, GFXNode, parent);
	GFXNode* parent = (GFXNode*)follow;
	const size_t currIndex = node->index.value;
	GFXScene* newScene = NULL;

	// Validate follow is a node.
	if (follow != NULL && follow->type != GFX_PROP_NODE)
		return 0;

	// Parent already set.
	if (node->parent.follow == follow)
		return 1;

	// Check for cycles.
	if (!gfx_check_cycles_(node, parent))
		return 0;

	if (parent == NULL)
	{
		// Unset old scene, potentially triggering leave.
		gfx_node_unset_scene_(node);

		// Reset depth & index if removing parent.
		node->depth.value = 0;
		node->index.value = 0;
	}
	else
	{
		GFXScene* currScene = node->scene;
		newScene = parent->scene;
		const bool diffScene = currScene != newScene;

		// Unset old scene, potentially triggering leave.
		if (diffScene) gfx_node_unset_scene_(node);

		// If new parent, add node as a child to it.
		if (!gfx_list_prop_add(&parent->children, &node->prop))
		{
			// This is the only point this function can fail,
			// but if we do, we've just unset the old scene...
			// To undo, set it again.
			if (diffScene) gfx_node_set_scene_(node, currScene);

			return 0;
		}

		// Set new depth & index according to new parent.
		node->depth.value = parent->depth.value + 1;
		node->index.value = parent->children.items.size - 1;

		// Order changed, scene didn't; flag the scene's process list as dirty.
		// Even if this node has no process callback; its children may have it!
		if (newScene != NULL && !diffScene)
			newScene->process.dirty |= 0x01;
	}

	// Remove node as child from its current parent.
	if (node->parent.follow != NULL)
	{
		GFXNode* currParent = (GFXNode*)node->parent.follow;
		gfx_list_prop_erase(&currParent->children, currIndex);

		// Set new index value of all moved children.
		for (size_t i = currIndex; i < currParent->children.items.size; ++i)
		{
			GFXNode* child =
				(GFXNode*)gfx_list_prop_at(&currParent->children, i);

			child->index.value = i;
		}
	}

	// Set new parent.
	node->parent.follow = follow;

	// Flag this node as dirty, before setting the new scene.
	gfx_node_set_dirty_(node);

	// Set new scene, potentially triggering enter.
	gfx_node_set_scene_(node, newScene);

	// Propagate to its children.
	gfx_node_propagate_(node);

	return 1;
}

/****************************
 * GFXNode.children setter implementation.
 */
static bool gfx_node_children_set_(GFXListProperty* prop, GFXProperty* item, size_t index)
{
	GFXNode* node = GFX_OBJ_FROM_FIELD(prop, GFXNode, children);
	GFXNode* child = (GFXNode*)item;

	// Validate item is a node.
	if (item != NULL && item->type != GFX_PROP_NODE)
		return 0;

	// Add a child.
	if (child != NULL && index == node->children.items.size)
	{
		return gfx_node_set_parent(child, node);
	}

	// Remove a child.
	if (child == NULL && index < node->children.items.size)
	{
		GFXNode* currChild = gfx_node_get_child(node, index);

		// Set its parent to NULL, will erase self from children.
		return gfx_node_set_parent(currChild, NULL);
	}

	// No reassigning childs!
	return 0;
}

/****************************
 * GFXNode.enter setter implementation.
 */
static bool gfx_node_enter_set_(GFXFuncProperty* prop, GFXFuncPropertyFn fn, intmax_t ctx)
{
	GFXNode* node = GFX_OBJ_FROM_FIELD(prop, GFXNode, enter);

	node->enter.fn = fn;
	node->enter.ctx = ctx;

	return 1;
}

/****************************
 * GFXNode.leave setter implementation.
 */
static bool gfx_node_leave_set_(GFXFuncProperty* prop, GFXFuncPropertyFn fn, intmax_t ctx)
{
	GFXNode* node = GFX_OBJ_FROM_FIELD(prop, GFXNode, leave);

	node->leave.fn = fn;
	node->leave.ctx = ctx;

	return 1;
}

/****************************
 * GFXNode.process setter implementation.
 */
static bool gfx_node_process_set_(GFXFuncProperty* prop, GFXFuncPropertyFn fn, intmax_t ctx)
{
	GFXNode* node = GFX_OBJ_FROM_FIELD(prop, GFXNode, process);
	GFXScene* scene = node->scene;

	if (scene != NULL)
	{
		// Remove from or add to the current scene's process list.
		if (node->process.fn == NULL && fn != NULL)
			gfx_scene_add_process_node_(scene, node);

		else if (node->process.fn != NULL && fn == NULL)
			gfx_scene_remove_process_node_(scene, node);
	}

	node->process.fn = fn;
	node->process.ctx = ctx;

	return 1;
}

/****************************
 * GFXNode.depth.prop getter implementation.
 */
static const void* gfx_node_depth_get_(GFXValueProperty* prop)
{
	GFXNode* node = GFX_OBJ_FROM_FIELD(prop, GFXNode, depth.prop);

	return &node->depth.value;
}

/****************************
 * GFXNode.index.prop setter implementation.
 */
static bool gfx_node_index_set_(GFXValueProperty* prop, const void* values)
{
	GFXNode* node = GFX_OBJ_FROM_FIELD(prop, GFXNode, index.prop);
	GFXNode* parent = gfx_node_get_parent(node);
	const size_t to = *(const size_t*)values;
	const size_t from = node->index.value;

	// Validate index exists at parent.
	if (parent == NULL || to > parent->children.items.size)
		return 0;

	// Validate we're moving something, if not, avoid flagging dirty!
	if (to == from || to == from + 1)
		return 1;

	// Move it as child at the parent.
	gfx_list_prop_move(&parent->children, from, to);

	// Set new index value of all moved children.
	const size_t smaller = from < to ? from : to;
	const size_t bigger = from > to ? from + 1 : to;

	for (size_t i = smaller; i < bigger; ++i)
	{
		GFXNode* child =
			(GFXNode*)gfx_list_prop_at(&parent->children, i);

		child->index.value = i;
	}

	// Order changed; flag the scene's process list as dirty.
	// Even if this node has no process callback; its children may have it!
	if (node->scene != NULL)
		node->scene->process.dirty |= 0x01;

	return 1;
}

/****************************
 * GFXNode.index.prop getter implementation.
 */
static const void* gfx_node_index_get_(GFXValueProperty* prop)
{
	GFXNode* node = GFX_OBJ_FROM_FIELD(prop, GFXNode, index.prop);

	return &node->index.value;
}

/****************************
 * gfx_node_type implementation of the alloc.init function.
 */
static bool gfx_node_type_init_(void* node, const char* name, const GFXNodeType* type)
{
	return gfx_node_init(node, name);
}

/****************************
 * gfx_node_type implementation of the alloc.clear function.
 */
static void gfx_node_type_clear_(void* node, const GFXNodeType* type)
{
	gfx_node_clear(node);
}


/****************************/
const GFXNodeType gfx_node_type =
{
	.name = "Node",
	.inherits = NULL,

	.alloc = {
		.size = sizeof(GFXNode),
		.align = alignof(GFXNode),

		.init = gfx_node_type_init_,
		.clear = gfx_node_type_clear_
	}
};


/****************************/
GFX_API bool gfx_node_init(GFXNode* node, const char* name)
{
	assert(node != NULL);

	node->prop.type = GFX_PROP_NODE;
	node->type = GFX_NODE_TYPE;

	// First initialize name, may need to allocate.
	if (gfx_string_prop_init(&node->name, name, gfx_node_name_set_) == NULL)
		return 0;

	// Initialize the rest of the node.
	gfx_sdict_init(&node->properties);
	node->scene = NULL;

	node->feats.first = NULL;
	node->feats.processes = 0;
	node->feats.dirty.next = &node->feats.dirty;

	gfx_link_prop(&node->parent, NULL, gfx_node_parent_set_);
	gfx_list_prop_init(&node->children, gfx_node_children_set_);
	gfx_func_prop(&node->enter, &node->prop, NULL, 0, gfx_node_enter_set_);
	gfx_func_prop(&node->leave, &node->prop, NULL, 0, gfx_node_leave_set_);
	gfx_func_prop(&node->process, &node->prop, NULL, 0, gfx_node_process_set_);

	// Initialize depth property.
	gfx_uint_prop(
		&node->depth.prop, 1,
		NULL,
		gfx_node_depth_get_);

	node->depth.value = 0;

	// Initialize index property.
	gfx_size_prop(
		&node->index.prop, 1,
		gfx_node_index_set_,
		gfx_node_index_get_);

	node->index.value = 0;

	// Set all properties.
	gfx_dict_reserve(&node->properties, 8); // Just a kick-start.
	gfx_node_set(node, &node->name.prop, "name");
	gfx_node_set(node, &node->parent.prop, "parent");
	gfx_node_set(node, &node->children.prop, "children");
	gfx_node_set(node, &node->enter.prop, "enter");
	gfx_node_set(node, &node->leave.prop, "leave");
	gfx_node_set(node, &node->process.prop, "process");
	gfx_node_set(node, &node->depth.prop.prop, "depth");
	gfx_node_set(node, &node->index.prop.prop, "index");

	return 1;
}

/****************************/
GFX_API void gfx_node_clear(GFXNode* node)
{
	assert(node != NULL);

	// Unlink from parent & children.
	gfx_node_set_parent(node, NULL);

	for (size_t i = node->children.items.size; i > 0; --i)
	{
		GFXNode* child = gfx_node_get_child(node, i-1);

		// Set its parent to NULL, will erase self from children.
		gfx_node_set_parent(child, NULL);
	}

	// Pop all features.
	while (gfx_node_pop_feat(node) != NULL);

	// Clear all other things.
	gfx_string_prop_clear(&node->name);
	gfx_dict_clear(&node->properties);
	gfx_list_prop_clear(&node->children);

	// Leave all values, node is invalidated.
}

/****************************/
GFX_API bool gfx_node_push_feat(GFXNode* node, GFXFeature* feat)
{
	assert(node != NULL);
	assert(feat != NULL);
	assert(feat->type != NULL);

	const GFXFeatureType* type = feat->type;

	// Link the feature into the node.
	feat->next = node->feats.first;
	node->feats.first = feat;

	// Trigger the push callback of the feature's type.
	if (type->node.push != NULL)
	{
		if (!type->node.push(feat, node))
		{
			// If the push callback failed, undo.
			node->feats.first = feat->next;
			return 0;
		}
	}

	// Increase processes count.
	if (feat->process != NULL)
		++node->feats.processes;

	// Add this node to the dirty list of its scene.
	if (node->scene != NULL)
		GFX_SCENE_SET_DIRTY_(node->scene, node);

	return 1;
}

/****************************/
GFX_API GFXFeature* gfx_node_pop_feat(GFXNode* node)
{
	assert(node != NULL);

	// No linked features.
	if (node->feats.first == NULL)
		return NULL;

	GFXFeature* feat = node->feats.first;
	const GFXFeatureType* type = feat->type;

	// Unlink the feature from the node.
	// feat->next is not reset, does not need to be set for next push!
	node->feats.first = feat->next;

	// Trigger the pop callback of the feature's type.
	if (type->node.pop != NULL)
		type->node.pop(feat, node);

	// Decrease processes count.
	if (feat->process != NULL)
		--node->feats.processes;

	// Remove this node from the dirty list of its scene.
	// Only do so if it does not need processing on dirty anymore,
	// i.e. when there are no more features with a process callback.
	if (node->scene != NULL && node->feats.processes == 0)
		GFX_SCENE_UNSET_DIRTY_(node->scene, node);

	return feat;
}

/****************************/
GFX_API void gfx_node_propagate_dirty(GFXNode* node)
{
	assert(node != NULL);

	// Flag this node as dirty.
	gfx_node_set_dirty_(node);

	// Loop over all children & propagate.
	for (size_t i = 0; i < node->children.items.size; ++i)
	{
		GFXNode* child = gfx_node_get_child(node, i);
		gfx_node_propagate_dirty(child);
	}
}
