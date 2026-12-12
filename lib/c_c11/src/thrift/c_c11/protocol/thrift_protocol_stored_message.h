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

#ifndef THRIFT_PROTOCOL_STORED_MESSAGE_H
#define THRIFT_PROTOCOL_STORED_MESSAGE_H

#include <stddef.h>

#include "thrift/c_c11/thrift.h"
#include "thrift/c_c11/transport/thrift_transport.h"
#include "thrift/c_c11/protocol/thrift_protocol.h"
#include "thrift/c_c11/protocol/thrift_protocol_decorator.h"

/*
 * Stored Message Protocol — overrides read_message_begin to return
 * pre-stored values instead of reading from the wire.
 *
 * Used when the message header has already been read elsewhere
 * (e.g. by a multiplexed server that extracted the service name
 * and method from the wire, and now passes control to a per-service
 * protocol that "remembers" the header).
 *
 * Usage:
 *   thrift_protocol_t *inner = ...;
 *   thrift_protocol_t *proto;
 *   thrift_protocol_stored_message_new(inner, "MyMethod", T_CALL, 1, &proto);
 *   // read_message_begin will return "MyMethod", T_CALL, 1
 */

typedef struct thrift_protocol_stored_message thrift_protocol_stored_message_t;

struct thrift_protocol_stored_message {
    const struct thrift_protocol_vtable *vtable;
    thrift_transport_t *transport;
    thrift_protocol_t *inner;
    char *name;
    t_message_type_t msg_type;
    int32_t seqid;
};

thrift_status_t thrift_protocol_stored_message_new(
    thrift_protocol_t *inner,
    const char *name,
    t_message_type_t msg_type,
    int32_t seqid,
    thrift_protocol_t **out);

void thrift_protocol_stored_message_free(thrift_protocol_t *p);

#endif /* THRIFT_PROTOCOL_STORED_MESSAGE_H */
