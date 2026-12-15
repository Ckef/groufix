/**
 * This file is part of groufix.
 * Copyright (c) Stef Velzel. All rights reserved.
 *
 * groufix : graphics engine produced by Stef Velzel.
 * www     : <www.vuzzel.nl>
 */


#ifndef GFX_SCENE_FEAT_H
#define GFX_SCENE_FEAT_H

#include "groufix/def.h"


/**
 * Node declaration.
 */
typedef struct GFXNode GFXNode;


/**
 * Scene declaration.
 */
typedef struct GFXScene GFXScene;


/**
 * Feature (of a node) meta-type definition.
 */
typedef struct GFXFeatureType
{
	// Name of the meta-type.
	const char* name;

	// Type this inherits from.
	const struct GFXFeatureType* inherits;


	// Dynamic allocation.
	struct
	{
		size_t size;  // Size to allocate in bytes, 0 to disallow.
		size_t align; // Must be <= size.

		// Initializes a feature of this type.
		bool (*init)(void* feat);

		// Clears a feature of this type.
		void (*clear)(void* feat);

	} alloc;


	// Node linking.
	struct
	{
		// Called when a feature is linked to a node.
		bool (*push)(void* feat, GFXNode* node);

		// Called when a feature is unlinked from a node.
		void (*pop)(void* feat, GFXNode* node);

	} node;

} GFXFeatureType;


/**
 * Feature (of a node) definition.
 */
typedef struct GFXFeature
{
	GFX_SUPPRESS(struct GFXFeature* next)

	GFX_SUPPRESS(bool dirty) // Node dirty flag.


	// Meta-type of this feature, may not be NULL.
	const GFXFeatureType* type;

	// Enter scene callback.
	void (*enter)(struct GFXFeature* feat, GFXNode* node, GFXScene* scene);

	// Leave scene callback.
	void (*leave)(struct GFXFeature* feat, GFXNode* node, GFXScene* scene);

	// Process callback.
	//  When linked to a node, may not be unset when set and vice-versa!
	//  However, can be changed to a different callback when set.
	void (*process)(struct GFXFeature* feat, GFXNode* node, GFXScene* scene);

} GFXFeature;


/****************************
 * Dynamic (typed) feature operations.
 ****************************/

/**
 * Checks whether a given meta-type is the super-type of another.
 * @return Non-zero if super is a non-NULL super-type of type OR type itself.
 */
static inline bool gfx_feat_type_inherits(const GFXFeatureType* type, const GFXFeatureType* super)
{
	for (; type != NULL; type = type->inherits)
		if (type == super) return 1;

	return 0;
}

/**
 * Initializes a feature from meta-type.
 * The object pointed to by feat cannot be moved or copied!
 * @param feat Cannot be NULL, must be >= type->alloc.size bytes.
 */
static inline bool gfx_feat_tinit(void* feat, const GFXFeatureType* type)
{
	assert(feat != NULL);
	assert(type != NULL);

	return (type->alloc.size > 0 && type->alloc.init) ?
		type->alloc.init(feat) : 0;
}

/**
 * Clears a feature from meta-type, invalidating the contents of `feat`.
 * @param feat Cannot be NULL, must be >= type->alloc.size bytes.
 */
static inline void gfx_feat_tclear(void* feat, const GFXFeatureType* type)
{
	assert(feat != NULL);
	assert(type != NULL);

	if (type->alloc.size > 0 && type->alloc.clear)
		type->alloc.clear(feat);
}

/**
 * Checks whether a feature is a given meta-type.
 * @return Non-zero if type is the type or a super-type of feat.
 */
static inline bool gfx_feat_tis(GFXFeature* feat, const GFXFeatureType* type)
{
	assert(feat != NULL);

	return gfx_feat_type_inherits(feat->type, type);
}


#endif
