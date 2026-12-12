/*
 * Licensed to the Apache Software Foundation (ASF) under one
 * or more contributor license agreements. See the NOTICE file
 * distributed with this work for additional information
 * regarding copyright ownership. The ASF licenses this file
 * to you under the Apache License, Version 2.0 (the
 * "License"); you may not use this file except in compliance
 * with the License. You may obtain a copy of the License at
 *
 *   http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing,
 * software distributed under the License is distributed on an
 * "AS IS" BASIS, WITHOUT WARRANTIES OR CONDITIONS OF ANY
 * KIND, either express or implied. See the License for the
 * specific language governing permissions and limitations
 * under the License.
 */

#include "thrift/c_c11/transport/thrift_transport_memory.h"

#include <stdlib.h>
#include <string.h>

/* ------------------------------------------------------------------ */
/* Forward declarations                                                */
/* ------------------------------------------------------------------ */

static thrift_status_t mem_open(void *self);
static thrift_status_t mem_close(void *self);
static thrift_status_t mem_read(void *self,
                                uint8_t *buf, size_t len,
                                size_t *bytes_read);
static thrift_status_t mem_write(void *self,
                                 const uint8_t *buf, size_t len,
                                 size_t *bytes_written);
static thrift_status_t mem_flush(void *self);
static void            mem_free(void *self);

static const struct thrift_transport_vtable mem_vtable = {
    .open      = mem_open,
    .close     = mem_close,
    .read      = mem_read,
    .write     = mem_write,
    .flush     = mem_flush,
    .free      = mem_free,
};

/* ------------------------------------------------------------------ */
/* Transport VTable implementation                                     */
/* ------------------------------------------------------------------ */

static thrift_status_t mem_open(void *self)
{
    thrift_memory_transport_t *mt = (thrift_memory_transport_t *)self;
    (void)mt;
    return THRIFT_STATUS_OK;
}

static thrift_status_t mem_close(void *self)
{
    thrift_memory_transport_t *mt = (thrift_memory_transport_t *)self;
    (void)mt;
    return THRIFT_STATUS_OK;
}

static thrift_status_t mem_read(void *self,
                                uint8_t *buf, size_t len,
                                size_t *bytes_read)
{
    thrift_memory_transport_t *mt = (thrift_memory_transport_t *)self;
    size_t available = mt->size - mt->offset;

    if (buf == NULL && len > 0)
        return THRIFT_STATUS_INVAL;
    if (len == 0) {
        *bytes_read = 0;
        return THRIFT_STATUS_OK;
    }
    if (available == 0)
        return THRIFT_STATUS_EOF;

    *bytes_read = len < available ? len : available;
    memcpy(buf, mt->buffer + mt->offset, *bytes_read);
    mt->offset += *bytes_read;

    return THRIFT_STATUS_OK;
}

static thrift_status_t mem_write(void *self,
                                 const uint8_t *buf, size_t len,
                                 size_t *bytes_written)
{
    thrift_memory_transport_t *mt = (thrift_memory_transport_t *)self;

    if (buf == NULL && len > 0)
        return THRIFT_STATUS_INVAL;
    if (len == 0) {
        *bytes_written = 0;
        return THRIFT_STATUS_OK;
    }

    /* Ensure capacity */
    if (mt->size + len > mt->capacity) {
        size_t new_cap = mt->capacity * 2;
        if (new_cap < mt->size + len)
            new_cap = mt->size + len;
        if (new_cap > THRIFT_DEFAULT_MAX_MESSAGE_SIZE)
            new_cap = THRIFT_DEFAULT_MAX_MESSAGE_SIZE;

        uint8_t *new_buf = realloc(mt->buffer, new_cap);
        if (new_buf == NULL)
            return THRIFT_STATUS_NOMEM;

        mt->buffer  = new_buf;
        mt->capacity = new_cap;
    }

    memcpy(mt->buffer + mt->size, buf, len);
    mt->size += len;
    *bytes_written = len;

    return THRIFT_STATUS_OK;
}

static thrift_status_t mem_flush(void *self)
{
    thrift_memory_transport_t *mt = (thrift_memory_transport_t *)self;
    (void)mt;
    return THRIFT_STATUS_OK; /* memory has no buffer to flush */
}

static void mem_free(void *self)
{
    thrift_memory_transport_t *mt = (thrift_memory_transport_t *)self;
    free(mt->buffer);
    free(mt);
}

/* ------------------------------------------------------------------ */
/* Public API                                                          */
/* ------------------------------------------------------------------ */

thrift_status_t thrift_memory_transport_new(thrift_transport_t **out)
{
    if (out == NULL)
        return THRIFT_STATUS_INVAL;

    thrift_memory_transport_t *mt = calloc(1, sizeof(*mt));
    if (mt == NULL)
        return THRIFT_STATUS_NOMEM;

    mt->vtable    = &mem_vtable;
    mt->buffer    = NULL;
    mt->size      = 0;
    mt->capacity  = 0;
    mt->offset    = 0;

    *out = (thrift_transport_t *)mt;
    return THRIFT_STATUS_OK;
}

thrift_status_t thrift_memory_transport_new_with_buffer(
    uint8_t *buf, size_t cap, thrift_transport_t **out)
{
    if (buf == NULL || cap == 0 || out == NULL)
        return THRIFT_STATUS_INVAL;

    thrift_memory_transport_t *mt = calloc(1, sizeof(*mt));
    if (mt == NULL)
        return THRIFT_STATUS_NOMEM;

    mt->vtable    = &mem_vtable;
    mt->buffer    = buf;
    mt->size      = 0;
    mt->capacity  = cap;
    mt->offset    = 0;

    *out = (thrift_transport_t *)mt;
    return THRIFT_STATUS_OK;
}

const uint8_t *thrift_memory_transport_get_buffer(
    const thrift_transport_t *t, size_t *size_out)
{
    if (t == NULL || size_out == NULL)
        return NULL;

    const thrift_memory_transport_t *mt =
        (const thrift_memory_transport_t *)t;
    *size_out = mt->size;
    return mt->buffer;
}

void thrift_memory_transport_reset(thrift_transport_t *t)
{
    if (t == NULL)
        return;
    thrift_memory_transport_t *mt = (thrift_memory_transport_t *)t;
    mt->offset = 0;
}

size_t thrift_memory_transport_get_offset(const thrift_transport_t *t)
{
    if (t == NULL)
        return 0;
    const thrift_memory_transport_t *mt =
        (const thrift_memory_transport_t *)t;
    return mt->offset;
}

size_t thrift_memory_transport_get_size(const thrift_transport_t *t)
{
    if (t == NULL)
        return 0;
    const thrift_memory_transport_t *mt =
        (const thrift_memory_transport_t *)t;
    return mt->size;
}

void thrift_memory_transport_free(thrift_transport_t *t)
{
    thrift_transport_free(t);
}
