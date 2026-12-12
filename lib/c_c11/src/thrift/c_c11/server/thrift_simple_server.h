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

#ifndef THRIFT_SIMPLE_SERVER_H
#define THRIFT_SIMPLE_SERVER_H

#include <stdint.h>

#include "thrift/c_c11/thrift.h"
#include "thrift/c_c11/server/thrift_server.h"

typedef struct thrift_simple_server thrift_simple_server_t;

/*
 * Simple server — single-threaded blocking accept loop.
 *
 * For each accepted client:
 *   1. Create buffered transport wrapping client socket
 *   2. Create binary protocol (input + output)
 *   3. Call processor->process()
 *   4. Free transport/protocol
 */
typedef struct {
    void (*serve)(void *self);
    void (*stop)(void *self);
    void (*free)(void *self);
} thrift_simple_server_vtable_t;

struct thrift_simple_server {
    const thrift_simple_server_vtable_t *vtable;

    thrift_transport_t *server_transport;
    thrift_processor_t *processor;
    int run; /* flag for stop */
};

thrift_status_t thrift_simple_server_new(
    thrift_transport_t *server_transport,
    thrift_processor_t *processor,
    thrift_server_t **out);

void thrift_simple_server_free(thrift_server_t *s);

#endif /* THRIFT_SIMPLE_SERVER_H */
