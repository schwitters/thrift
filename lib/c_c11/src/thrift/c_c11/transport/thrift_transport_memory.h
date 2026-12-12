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

#ifndef THRIFT_TRANSPORT_MEMORY_H
#define THRIFT_TRANSPORT_MEMORY_H

#include <stdint.h>
#include <stddef.h>

#include "thrift/c_c11/thrift.h"
#include "thrift/c_c11/transport/thrift_transport.h"

typedef struct thrift_memory_transport thrift_memory_transport_t;

/*
 * Memory buffer transport — in-memory byte array.
 *
 * Writes append to the buffer.  Reads advance an internal offset.
 * The buffer grows automatically up to THRIFT_DEFAULT_MAX_MESSAGE_SIZE.
 */
struct thrift_memory_transport {
    const struct thrift_transport_vtable *vtable;

    uint8_t *buffer;
    size_t  size;
    size_t  capacity;
    size_t  offset;
};

/*
 * Create a new memory transport with automatic growth.
 * Returns THRIFT_STATUS_OK on success, or error.
 * The returned transport must be freed with thrift_memory_transport_free().
 */
thrift_status_t thrift_memory_transport_new(thrift_transport_t **out);

/*
 * Create a memory transport backed by a pre-allocated buffer.
 * The transport does NOT take ownership of `buf`.
 * `cap` is the maximum buffer size (no growth).
 */
thrift_status_t thrift_memory_transport_new_with_buffer(
    uint8_t *buf, size_t cap, thrift_transport_t **out);

/*
 * Access the underlying buffer and current size.
 * Valid for reading bytes written so far (from offset 0).
 */
const uint8_t *thrift_memory_transport_get_buffer(
    const thrift_transport_t *t, size_t *size_out);

/*
 * Reset the transport: clear buffer and offset.
 */
void thrift_memory_transport_reset(thrift_transport_t *t);

/*
 * Get current read/write positions.
 */
size_t thrift_memory_transport_get_offset(const thrift_transport_t *t);
size_t thrift_memory_transport_get_size(const thrift_transport_t *t);

/*
 * Free the transport.
 */
void thrift_memory_transport_free(thrift_transport_t *t);

#endif /* THRIFT_TRANSPORT_MEMORY_H */
