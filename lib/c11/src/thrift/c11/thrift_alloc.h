/* SPDX-License-Identifier: Apache-2.0 */
#ifndef THRIFT_C11_ALLOC_H
#define THRIFT_C11_ALLOC_H

#include <stddef.h>
#include <thrift/c11/thrift.h>

/**
 * @brief Custom memory allocator callbacks for the C11 Thrift runtime.
 *
 * Allows embedding thrift_c11 inside host environments with custom memory
 * managers (such as database server extensions using mi_dalloc/mi_free or
 * custom arenas) without calling libc malloc/calloc/realloc/free directly.
 *
 * All four function pointers must be non-NULL when installed via
 * thrift_allocator_set().
 */
struct thrift_allocator {
    void *(*alloc)(size_t size, void *context);
    void *(*calloc)(size_t count, size_t size, void *context);
    void *(*realloc)(void *ptr, size_t size, void *context);
    void (*free)(void *ptr, void *context);
    void *context;
};

/**
 * @brief Install a process-wide custom allocator for thrift_c11.
 *
 * Must be called before any Thrift allocations occur (e.g. during module init)
 * and must not be changed while live Thrift allocations exist.
 *
 * @param[in] allocator Non-NULL descriptor with all four callbacks populated.
 * @return THRIFT_OK on success, or THRIFT_INVALID if any callback is NULL.
 */
enum thrift_status thrift_allocator_set(const struct thrift_allocator *allocator);

/**
 * @brief Reset the runtime allocator back to the built-in default.
 */
void thrift_allocator_reset(void);

/** @brief Allocate @p size uninitialized bytes via the active allocator. */
void *thrift_mem_alloc(size_t size);

/** @brief Allocate zero-initialized storage for @p count elements of @p size bytes. */
void *thrift_mem_calloc(size_t count, size_t size);

/** @brief Resize an allocation previously returned by thrift_mem_*(). */
void *thrift_mem_realloc(void *ptr, size_t size);

/** @brief Release an allocation previously returned by thrift_mem_*() (NULL is a no-op). */
void thrift_mem_free(void *ptr);

#endif /* THRIFT_C11_ALLOC_H */
