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

#ifndef THRIFT_TRANSPORT_BUFFERED_H
#define THRIFT_TRANSPORT_BUFFERED_H

#include <stddef.h>

#include "thrift/c_c11/thrift.h"
#include "thrift/c_c11/transport/thrift_transport.h"

typedef struct thrift_buffered_transport thrift_buffered_transport_t;

/*
 * Buffered transport — adds read-ahead and write buffering to an
 * underlying transport.
 */
#define THRIFT_BUFFER_DEFAULT_SIZE 4096

struct thrift_buffered_transport {
    const struct thrift_transport_vtable *vtable;

    thrift_transport_t *underlying;
    uint8_t *read_buffer;
    size_t  read_pos;
    size_t  read_end;
    size_t  read_buf_size;
    uint8_t *write_buffer;
    size_t  write_size;
    size_t  write_buf_size;
};

/*
 * Create a buffered transport wrapping an underlying transport.
 * Ownership of `inner` is transferred — the buffered transport
 * will free it when freed.
 */
thrift_status_t thrift_buffered_transport_new(
    thrift_transport_t *inner, thrift_transport_t **out);

void thrift_buffered_transport_free(thrift_transport_t *t);

/*
 * Flush buffered write data to the underlying transport.
 */
thrift_status_t thrift_buffered_transport_flush(
    thrift_transport_t *t);

#endif /* THRIFT_TRANSPORT_BUFFERED_H */
