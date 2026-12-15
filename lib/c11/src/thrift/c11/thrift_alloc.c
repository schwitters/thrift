/* SPDX-License-Identifier: Apache-2.0 */
#include <thrift/c11/thrift_alloc.h>

#include <stdbool.h>
#ifndef THRIFT_C11_NO_LIBC_ALLOC
#include <stdlib.h>
#endif

static struct thrift_allocator g_allocator;
static bool g_has_custom_allocator = false;

enum thrift_status thrift_allocator_set(const struct thrift_allocator *allocator)
{
    if (!allocator || !allocator->alloc || !allocator->calloc ||
        !allocator->realloc || !allocator->free) {
        return THRIFT_INVALID;
    }
    g_allocator = *allocator;
    g_has_custom_allocator = true;
    return THRIFT_OK;
}

void thrift_allocator_reset(void)
{
    g_has_custom_allocator = false;
    g_allocator.alloc = NULL;
    g_allocator.calloc = NULL;
    g_allocator.realloc = NULL;
    g_allocator.free = NULL;
    g_allocator.context = NULL;
}

void *thrift_mem_alloc(size_t size)
{
    if (g_has_custom_allocator) {
        return g_allocator.alloc(size, g_allocator.context);
    }
#ifdef THRIFT_C11_NO_LIBC_ALLOC
    (void)size;
    return NULL;
#else
    return malloc(size);
#endif
}

void *thrift_mem_calloc(size_t count, size_t size)
{
    if (g_has_custom_allocator) {
        return g_allocator.calloc(count, size, g_allocator.context);
    }
#ifdef THRIFT_C11_NO_LIBC_ALLOC
    (void)count;
    (void)size;
    return NULL;
#else
    return calloc(count, size);
#endif
}

void *thrift_mem_realloc(void *ptr, size_t size)
{
    if (g_has_custom_allocator) {
        return g_allocator.realloc(ptr, size, g_allocator.context);
    }
#ifdef THRIFT_C11_NO_LIBC_ALLOC
    (void)ptr;
    (void)size;
    return NULL;
#else
    return realloc(ptr, size);
#endif
}

void thrift_mem_free(void *ptr)
{
    if (!ptr) {
        return;
    }
    if (g_has_custom_allocator) {
        g_allocator.free(ptr, g_allocator.context);
        return;
    }
#ifndef THRIFT_C11_NO_LIBC_ALLOC
    free(ptr);
#endif
}
