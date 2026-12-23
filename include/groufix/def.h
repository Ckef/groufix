/**
 * This file is part of groufix.
 * Copyright (c) Stef Velzel. All rights reserved.
 *
 * groufix : graphics engine produced by Stef Velzel.
 * www     : <www.vuzzel.nl>
 */


#ifndef GFX_DEF_H
#define GFX_DEF_H

// IWYU pragma: always_keep

// IWYU pragma: begin_exports

#include <assert.h>
#include <inttypes.h>
#include <stdalign.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#if defined (__STDC_NO_ATOMICS__)
	#error "Host platform does not support atomics."
#endif

#if defined (__cplusplus)
	#include <atomic>
#else
	#include <stdatomic.h>
#endif

// IWYU pragma: end_exports


/**
 * Identification of the host platform.
 */
#if defined (__unix) || defined (__unix__) || defined (__APPLE__)
	#define GFX_UNIX
#elif defined (_WIN32) || defined (__WIN32__) || defined (WIN32) || defined (__MINGW32__)
	#define GFX_WIN32
#else
	#error "Host platform not supported by groufix."
#endif


/**
 * Make Vulkan enumerate portability subset devices (e.g. MoltenVK).
 */
#if defined (__APPLE__)
	#define GFX_USE_VK_SUBSET_DEVICES
#endif


/**
 * Windows Vista minimum.
 */
#if defined (GFX_WIN32)
	#if WINVER < 0x0600
		#undef WINVER
		#define WINVER 0x0600
	#endif
	#if _WIN32_WINNT < 0x0600
		#undef _WIN32_WINNT
		#define _WIN32_WINNT 0x0600
	#endif
#endif


/**
 * DLL import/export interface.
 */
#if defined (GFX_WIN32)
	#if defined (GFX_BUILD_LIB)
		#define GFX_LIB __declspec(dllexport)
	#else
		#define GFX_LIB __declspec(dllimport)
	#endif
#else
	#define GFX_LIB
#endif


/**
 * groufix API linkage.
 */
#if defined (__cplusplus)
	#define GFX_API extern "C" GFX_LIB
#else
	#define GFX_API extern GFX_LIB
#endif


/**
 * groufix struct literal initialization.
 */
#if defined (__cplusplus) && __cplusplus > 201703L
	#define GFX_LITERAL(type) type
#else
	#define GFX_LITERAL(type) (type)
#endif


/**
 * Define an operator| for enum types in C++ mode.
 */
#if defined (__cplusplus)
	#define GFX_BIT_FIELD(T) \
		inline T operator|(T a, T b) { return (T)((long long)a | (long long)b); } \
		inline T& operator|=(T& a, T b) { return a = a | b; }
#else
	#define GFX_BIT_FIELD(T)
#endif


/**
 * groufix public atomic types.
 */
#if defined (__cplusplus)
	#define GFX_ATOMIC(type) GFXAtomic<type>
#else
	#define GFX_ATOMIC(type) atomic_##type
#endif


/**
 * Get pointer to a struct from pointer to one of its member fields.
 * Defined as follows:
 * struct Type { ... FieldType field; ... };
 * ...
 * struct Type obj;
 * assert(&obj == GFX_OBJ_FROM_FIELD(&obj->field, struct Type, field))
 */
#define GFX_OBJ_FROM_FIELD(ptr, type_, member_) \
	((type_*)((char*)(ptr) - offsetof(type_, member_)))


/**
 * Describe member field as zero initialized in C++ mode.
 */
#if defined (__cplusplus)
	#define GFX_SUPPRESS(member) member = {};
#else
	#define GFX_SUPPRESS(member) member;
#endif


/**
 * Describe named struct/union member as optionally anonymous in C mode.
 */
#if defined (__cplusplus)
	#define GFX_ANONYMOUS(type, member, name) \
		type member name;
#else
	#define GFX_ANONYMOUS(type, member, name) \
		type member; \
		type member name;
#endif


/**
 * Platform agnostic size_t print format.
 */
#if defined (GFX_WIN32)
	#define GFX_PRIs "Iu"
#else
	#define GFX_PRIs "zu"
#endif


/**
 * General usefulness.
 */
#define GFX_MIN(x, y) \
	((x) < (y) ? (x) : (y))

#define GFX_MAX(x, y) \
	((x) > (y) ? (x) : (y))

#define GFX_DIFF(x, y) \
	((x) > (y) ? (x) - (y) : (y) - (x))

#define GFX_CLAMP(x, l, u) \
	((x) < (l) ? (l) : (x) > (u) ? (u) : (x))


#define GFX_IS_POWER_OF_TWO(x) /* 0 counts. */ \
	(((x) & ((x) - 1)) == 0)

#define GFX_ALIGN_UP(offset, align) /* align must be a power of 2. */ \
	(((offset) + (align) - 1) & ~((align) - 1))

#define GFX_ALIGN_DOWN(offset, align) /* align must be a power of 2. */ \
	((offset) & ~((align) - 1))


/**
 * Define a copyable atomic type for C++ mode.
 */
#if defined (__cplusplus)

template <typename T>
struct GFXAtomic : public std::atomic<T> {
	using std::atomic<T>::atomic;

	GFXAtomic(const GFXAtomic& other) :
		std::atomic<T>::atomic(other.load(std::memory_order_relaxed)) {}

	GFXAtomic& operator=(const GFXAtomic& other) {
		this->store(other.load(std::memory_order_relaxed), std::memory_order_relaxed);
		return *this;
	}
};

#endif


#endif
