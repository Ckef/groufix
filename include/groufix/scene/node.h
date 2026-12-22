/**
 * This file is part of groufix.
 * Copyright (c) Stef Velzel. All rights reserved.
 *
 * groufix : graphics engine produced by Stef Velzel.
 * www     : <www.vuzzel.nl>
 */


#ifndef GFX_SCENE_NODE_H
#define GFX_SCENE_NODE_H

#include "groufix/containers/dict.h"
#include "groufix/containers/list.h"
#include "groufix/scene/feat.h"
#include "groufix/scene/props.h"
#include "groufix/def.h"


/**
 * Scene declaration.
 */
typedef struct GFXScene GFXScene;


/**
 * Node meta-type definition.
 */
typedef struct GFXNodeType
{
	// Name of the meta-type.
	const char* name;

	// Type this inherits from.
	const struct GFXNodeType* inherits;


	// Dynamic allocation.
	struct
	{
		size_t size;  // Size to allocate in bytes, 0 to disallow.
		size_t align; // Must be <= size.

		// Initializes a node of this type.
		//  name Must be NULL-terminated or NULL for empty string.
		bool (*init)(void* node, const char* name, const struct GFXNodeType* type);

		// Clears a node of this type.
		void (*clear)(void* node, const struct GFXNodeType *type);

	} alloc;

} GFXNodeType;


/**
 * Node property definition.
 */
typedef struct GFXNode
{
	GFXProperty prop;       // Base-type.
	GFXDict     properties; // Stores string : GFXProperty*.
	GFXScene*   scene;

	// Meta-type of this node, may not be NULL.
	const GFXNodeType* type;

	// Identifier name string.
	GFXStringProperty name;

	GFXLinkProperty parent;
	GFXListProperty children;
	GFXFuncProperty enter;
	GFXFuncProperty leave;
	GFXFuncProperty process;

	// Feature stack.
	struct
	{
		GFXFeature*  first;
		unsigned int processes; // #features with process callback.
		GFXListNode  dirty;     // dirty.next == &dirty iff not dirty.

	} feats;


	// Tree depth.
	struct
	{
		GFXValueProperty prop;
		unsigned int     value;

	} depth;

	// Child index.
	struct
	{
		GFXValueProperty prop;
		size_t           value;

	} index;

} GFXNode;


/**
 * Node meta-type.
 */
#define GFX_NODE_TYPE (&gfx_node_type)

GFX_API const GFXNodeType gfx_node_type;


/**
 * Sets a property of a node.
 * @param node Cannot be NULL.
 * @param key  Must be non-NULL and NULL-terminated.
 * @return Zero when out of memory.
 */
static inline bool gfx_node_set(GFXNode* node, GFXProperty* prop, const char* key)
{
	assert(node != NULL);
	assert(key != NULL);

	return gfx_dict_set(&node->properties, prop, key);
}

/**
 * Gets a property of a node.
 * @param node Cannot be NULL.
 * @param key  Must be non-NULL and NULL-terminated.
 * @return The property held at key (NULL if none).
 */
static inline GFXProperty* gfx_node_get(GFXNode* node, const char* key)
{
	assert(node != NULL);
	assert(key != NULL);

	return gfx_dict_get(&node->properties, key);
}

/**
 * Sets the name of a node.
 * @param node Cannot be NULL.
 * @param name Must be NULL-terminated or NULL for empty string.
 */
static inline bool gfx_node_set_name(GFXNode* node, const char* name)
{
	assert(node != NULL);

	return gfx_string_prop_set(&node->name, name);
}

/**
 * Retrieves the name of a node.
 * @param node Cannot be NULL.
 * @return Never NULL, always NULL-terminated.
 *
 * Note: the returned pointer is invalidated when the name is changed.
 */
static inline const char* gfx_node_get_name(GFXNode* node)
{
	assert(node != NULL);

	return gfx_string_prop_get(&node->name);
}

/**
 * Sets the parent node of a node.
 * @param node   Cannot be NULL.
 * @param parent Must be a node or NULL.
 */
static inline bool gfx_node_set_parent(GFXNode* node, GFXNode* parent)
{
	assert(node != NULL);

	return gfx_link_prop_set(&node->parent, &parent->prop);
}

/**
 * Retrieves the parent node of a node.
 * @param node Cannot be NULL.
 */
static inline GFXNode* gfx_node_get_parent(GFXNode* node)
{
	assert(node != NULL);

	return (GFXNode*)node->parent.follow;
}

/**
 * Adds a child to a node.
 * @param node  Cannot be NULL.
 * @param child Cannot be NULL.
 */
static inline bool gfx_node_add_child(GFXNode* node, GFXNode* child)
{
	assert(node != NULL);
	assert(child != NULL);

	return gfx_link_prop_set(&child->parent, &node->prop);
}

/**
 * Retrieves a child of a node.
 * @param node  Cannot be NULL.
 * @param index Must be < node->children.items.size.
 * @return Never NULL.
 */
static inline GFXNode* gfx_node_get_child(GFXNode* node, size_t index)
{
	assert(node != NULL);
	assert(index < node->children.items.size);

	return (GFXNode*)gfx_list_prop_at(&node->children, index);
}

/**
 * Erases a child of a node, setting the child's parent to NULL.
 * @param node  Cannot be NULL.
 * @param index Must be < node->children.items.size.
 */
static inline bool gfx_node_erase_child(GFXNode* node, size_t index)
{
	assert(node != NULL);
	assert(index < node->children.items.size);

	return gfx_list_prop_set(&node->children, NULL, index);
}

/**
 * Sets the enter callback of a node.
 * @param node Cannot be NULL.
 */
static inline bool gfx_node_set_enter(GFXNode* node, GFXFuncPropertyFn fn, intmax_t ctx)
{
	assert(node != NULL);

	return gfx_func_prop_set(&node->enter, fn, ctx);
}

/**
 * Sets the leave callback of a node.
 * @param node Cannot be NULL.
 */
static inline bool gfx_node_set_leave(GFXNode* node, GFXFuncPropertyFn fn, intmax_t ctx)
{
	assert(node != NULL);

	return gfx_func_prop_set(&node->leave, fn, ctx);
}

/**
 * Sets the process callback of a node.
 * @param node Cannot be NULL.
 */
static inline bool gfx_node_set_process(GFXNode* node, GFXFuncPropertyFn fn, intmax_t ctx)
{
	assert(node != NULL);

	return gfx_func_prop_set(&node->process, fn, ctx);
}

/**
 * Retrieves the tree depth of a node.
 * @param node Cannot be NULL.
 */
static inline unsigned int gfx_node_get_depth(GFXNode* node)
{
	assert(node != NULL);

	return node->depth.value;
}

/**
 * Sets the child index of a node.
 * If set to a greater value, resulting index will be index-1.
 * @param node Cannot be NULL.
 */
static inline bool gfx_node_set_index(GFXNode* node, size_t index)
{
	assert(node != NULL);

	return gfx_value_prop_set(&node->index.prop, &index);
}

/**
 * Retrieves the child index of a node.
 * @param node Cannot be NULL.
 */
static inline size_t gfx_node_get_index(GFXNode* node)
{
	assert(node != NULL);

	return node->index.value;
}

/**
 * Initializes a node.
 * The object pointed to by node cannot be moved or copied!
 * @param node Cannot be NULL.
 * @param name Must be NULL-terminated or NULL for empty string.
 * @return Zero when out of memory.
 */
GFX_API bool gfx_node_init(GFXNode* node, const char* name);

/**
 * Clears a node, invalidating the contents of `node`.
 * Will unlink itself from its parent and children.
 * @param node Cannot be NULL.
 */
GFX_API void gfx_node_clear(GFXNode* node);

/**
 * Pushes (links) a feature on top of the feature stack of a node.
 * The object pointed to by feat cannot be moved or copied while linked!
 * @param node Cannot be NULL.
 * @param feat Cannot be NULL, must not be linked to a node already.
 * @return Non-zero on success.
 *
 * The `type` and `process` fields of feat must be initialized properly.
 */
GFX_API bool gfx_node_push_feat(GFXNode* node, GFXFeature* feat);

/**
 * Pops (unlinks) the top-most feature from the feature stack of a node.
 * @param node Cannot be NULL.
 * @return The feature that was popped, NULL when no features linked.
 *
 * All features will be popped automatically when the node is cleared.
 */
GFX_API GFXFeature* gfx_node_pop_feat(GFXNode* node);

/**
 * Recursively flags node and its children dirty, triggering feature proccesses,
 * and sets the "dirty" property (if it exists) of the nodes themselves to true.
 * @param node Cannot be NULL.
 *
 * This function can be used by derivative node types for any purpose.
 * The base node type propagates dirty when it gets a new parent.
 */
GFX_API void gfx_node_propagate_dirty(GFXNode* node);


/****************************
 * Dynamic (typed) node operations.
 ****************************/

/**
 * Checks whether a given meta-type is the super-type of another.
 * @return Non-zero if super is a non-NULL super-type of type OR type itself.
 */
static inline bool gfx_node_type_inherits(const GFXNodeType* type, const GFXNodeType* super)
{
	for (; type != NULL; type = type->inherits)
		if (type == super) return 1;

	return 0;
}

/**
 * Initializes a node from meta-type.
 * The object pointed to by node cannot be moved or copied!
 * @param node Cannot be NULL, must be >= type->alloc.size bytes.
 * @param name Must be NULL-terminated or NULL for empty string.
 */
static inline bool gfx_node_tinit(void* node, const char* name, const GFXNodeType* type)
{
	assert(node != NULL);
	assert(type != NULL);

	return (type->alloc.size > 0 && type->alloc.init) ?
		type->alloc.init(node, name, type) : 0;
}

/**
 * Clears a node from meta-type, invalidating the contents of `node`.
 * @param node Cannot be NULL, must be >= type->alloc.size bytes.
 */
static inline void gfx_node_tclear(void* node, const GFXNodeType* type)
{
	assert(node != NULL);
	assert(type != NULL);

	if (type->alloc.size > 0 && type->alloc.clear)
		type->alloc.clear(node, type);
}

/**
 * Checks whether a node is a given meta-type.
 * @return Non-zero if type is the type or a super-type of node.
 */
static inline bool gfx_node_tis(GFXNode* node, const GFXNodeType* type)
{
	assert(node != NULL);

	return gfx_node_type_inherits(node->type, type);
}


#endif
