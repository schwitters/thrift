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

#ifndef THRIFT_PROTOCOL_MULTIPLEXED_H
#define THRIFT_PROTOCOL_MULTIPLEXED_H

#include <stddef.h>

#include "thrift/c_c11/thrift.h"
#include "thrift/c_c11/transport/thrift_transport.h"
#include "thrift/c_c11/protocol/thrift_protocol.h"
#include "thrift/c_c11/protocol/thrift_protocol_decorator.h"

/*
 * Multiplexed Protocol — prepends "service_name:" to method names
 * so multiple services can share a single connection.
 *
 * Usage:
 *   thrift_protocol_t *inner = ...;
 *   thrift_protocol_t *proto;
 *   thrift_protocol_multiplexed_new(inner, "MyService", &proto);
 *   // write_message_begin(proto, "Foo", ...) → wire name = "MyService:Foo"
 */

#define THRIFT_MULTIPLEXED_SEPARATOR ":"

typedef struct thrift_protocol_multiplexed thrift_protocol_multiplexed_t;

struct thrift_protocol_multiplexed {
    const struct thrift_protocol_vtable *vtable;
    thrift_transport_t *transport;
    thrift_protocol_t *inner;
    char *service_name;
};

thrift_status_t thrift_protocol_multiplexed_new(
    thrift_protocol_t *inner,
    const char *service_name,
    thrift_protocol_t **out);

void thrift_protocol_multiplexed_free(thrift_protocol_t *p);

#endif /* THRIFT_PROTOCOL_MULTIPLEXED_H */
