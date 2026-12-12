/* SPDX-License-Identifier: Apache-2.0 */
/* CBMC harnesses for the allocation helpers: thrift_alloc(), the internal
 * bounded buffer, list/map growth and owned byte strings. CBMC explores every
 * input within the bounds below, with malloc free to fail at any call, and
 * checks memory safety (bounds, pointers, leaks, signed overflow) plus the
 * contracts asserted here. This is bounded verification: STEPS operations with
 * small element sizes and budgets, not a proof for all sizes. Run one harness
 * with: cbmc --function harness_<name> ... (see CMakeLists.txt). */
#include <thrift/c11/thrift.h>
#include "thrift_buffer_internal.h"
#include <stdlib.h>
#include <string.h>
size_t nondet_size(void); _Bool nondet_bool(void); unsigned char nondet_uchar(void);
enum { STEPS = 4, MAX_CHUNK = 6, MAX_ELEMENT = 8 };

void harness_alloc(void)
{
    size_t count = nondet_size(), size = nondet_size(), budget = nondet_size(), before = budget;
    _Bool use_budget = nondet_bool();
    void *out = (void *)1;
    enum thrift_status status;
    __CPROVER_assume(count <= 64 && size <= 64 || count == SIZE_MAX || size == SIZE_MAX);
    status = thrift_alloc(count, size, use_budget ? &budget : NULL, &out);
    if (status == THRIFT_OK) {
        __CPROVER_assert(size != 0 && count <= SIZE_MAX / size, "no overflow accepted");
        __CPROVER_assert(count * size == 0 || out != NULL, "nonempty allocation is non-NULL");
        if (use_budget) __CPROVER_assert(budget == before - count * size, "budget charged exactly");
        if (out) { ((unsigned char *)out)[count * size - 1] = 1; __CPROVER_assert(((unsigned char *)out)[0] == 0 || count * size == 1, "zeroed"); }
    } else {
        __CPROVER_assert(out == NULL, "failure clears output");
        if (use_budget) __CPROVER_assert(budget == before, "failure does not charge budget");
    }
    free(out);
}

void harness_buffer(void)
{
    struct thrift_buffer buffer = {0};
    unsigned char chunk[MAX_CHUNK], sink[MAX_CHUNK];
    size_t step, written = 0;
    buffer.limit = nondet_size();
    __CPROVER_assume(buffer.limit <= 3 * MAX_CHUNK);
    for (step = 0; step < STEPS; ++step) {
        size_t size = nondet_size();
        enum thrift_status status;
        __CPROVER_assume(size <= MAX_CHUNK);
        if (nondet_bool()) {
            size_t before = buffer.size;
            status = thrift_buffer_append(&buffer, chunk, size);
            if (status == THRIFT_OK) { written += size; __CPROVER_assert(buffer.size == before + size, "append grows by size"); }
            else __CPROVER_assert(buffer.size == before, "failed append leaves size");
        } else {
            size_t before = buffer.position;
            status = thrift_buffer_read(&buffer, sink, size);
            if (status != THRIFT_OK) __CPROVER_assert(buffer.position == before, "failed read leaves position");
        }
        __CPROVER_assert(buffer.size <= buffer.limit && buffer.size <= buffer.capacity && buffer.position <= buffer.size, "buffer invariant");
        __CPROVER_assert(buffer.capacity == 0 || buffer.data != NULL, "storage present");
    }
    thrift_buffer_clear(&buffer);
    __CPROVER_assert(buffer.data == NULL && buffer.size == 0, "cleared");
}

void harness_list(void)
{
    struct thrift_list list = {0};
    unsigned char element[MAX_ELEMENT];
    size_t element_size = nondet_size(), budget = nondet_size(), step;
    _Bool use_budget = nondet_bool();
    __CPROVER_assume(element_size >= 1 && element_size <= MAX_ELEMENT && budget <= 64);
    for (step = 0; step < STEPS; ++step) {
        size_t before_size = list.size, before_budget = budget;
        enum thrift_status status;
        if (nondet_bool()) {
            status = thrift_list_append(&list, element, element_size, use_budget ? &budget : NULL);
            if (status == THRIFT_OK) __CPROVER_assert(list.size == before_size + 1, "append adds one");
        } else {
            size_t count = nondet_size();
            __CPROVER_assume(count <= 12);
            status = thrift_list_reserve(&list, count, element_size, use_budget ? &budget : NULL);
            if (status == THRIFT_OK) __CPROVER_assert((list.capacity ? list.capacity : list.size) >= count, "reserve honoured");
        }
        if (status != THRIFT_OK) __CPROVER_assert(list.size == before_size && budget == before_budget, "failure is transactional");
        __CPROVER_assert(list.size <= (list.capacity ? list.capacity : list.size), "size within capacity");
        __CPROVER_assert(list.size == 0 || list.data != NULL, "data present");
        if (list.size) { unsigned char *last = (unsigned char *)list.data + (list.size - 1) * element_size; last[element_size - 1] = 0; }
    }
    free(list.data);
}

void harness_map(void)
{
    struct thrift_map map = {0};
    unsigned char key[MAX_ELEMENT], value[MAX_ELEMENT];
    size_t key_size = nondet_size(), value_size = nondet_size(), budget = nondet_size(), step;
    _Bool use_budget = nondet_bool();
    __CPROVER_assume(key_size >= 1 && key_size <= MAX_ELEMENT && value_size >= 1 && value_size <= MAX_ELEMENT && budget <= 96);
    for (step = 0; step < STEPS; ++step) {
        size_t before_size = map.size, before_budget = budget;
        enum thrift_status status;
        if (nondet_bool())
            status = thrift_map_append(&map, key, value, key_size, value_size, use_budget ? &budget : NULL);
        else {
            size_t count = nondet_size();
            __CPROVER_assume(count <= 12);
            status = thrift_map_reserve(&map, count, key_size, value_size, use_budget ? &budget : NULL);
        }
        if (status != THRIFT_OK) __CPROVER_assert(map.size == before_size && budget == before_budget, "failure is transactional");
        __CPROVER_assert(map.size == 0 || (map.keys != NULL && map.values != NULL), "storage present");
        if (map.size) {
            ((unsigned char *)map.keys)[map.size * key_size - 1] = 0;
            ((unsigned char *)map.values)[map.size * value_size - 1] = 0;
        }
    }
    free(map.keys); free(map.values);
}

void harness_bytes(void)
{
    struct thrift_bytes bytes = {0};
    unsigned char data[MAX_CHUNK];
    size_t step, budget = nondet_size();
    __CPROVER_assume(budget <= 32);
    for (step = 0; step < 3; ++step) {
        size_t size = nondet_size(), before = bytes.size;
        enum thrift_status status;
        __CPROVER_assume(size <= MAX_CHUNK);
        status = thrift_bytes_set_limited(&bytes, data, size, nondet_bool() ? &budget : NULL);
        if (status == THRIFT_OK) { __CPROVER_assert(bytes.size == size, "size set"); if (size) __CPROVER_assert(bytes.data[size] == 0, "NUL terminated"); }
        else __CPROVER_assert(bytes.size == before, "failure preserves value");
    }
    free(bytes.data);
}
