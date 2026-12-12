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

#ifndef THRIFT_TRANSPORT_FRAMED_H
#define THRIFT_TRANSPORT_FRAMED_H

#include <stddef.h>

#include "thrift/c_c11/thrift.h"
#include "thrift/c_c11/transport/thrift_transport.h"

typedef struct thrift_framed_transport thrift_framed_transport_t;

/*
 * Framed transport — writes length-prefixed frames.
 *
 * Writes: int32 size (big-endian) followed by frame data.
 * Reads:  int32 size then exactly that many bytes.
 */
struct thrift_framed_transport {
    const struct thrift_transport_vtable *vtable;

    thrift_transport_t *underlying;
    uint8_t *write_buffer;
    size_t  write_size;
    size_t  write_buf_size;
};

thrift_status_t thrift_framed_transport_new(
    thrift_transport_t *inner, thrift_transport_t **out);
void thrift_framed_transport_free(thrift_transport_t *t);

#endif /* THRIFT_TRANSPORT_FRAMED_H */
