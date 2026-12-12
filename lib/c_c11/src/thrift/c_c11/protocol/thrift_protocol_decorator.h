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

#ifndef THRIFT_PROTOCOL_DECORATOR_H
#define THRIFT_PROTOCOL_DECORATOR_H

#include "thrift/c_c11/thrift.h"
#include "thrift/c_c11/protocol/thrift_protocol.h"

/*
 * Protocol Decorator — wraps another protocol and delegates all calls to it.
 *
 * The decorator holds a pointer to an inner protocol. Its vtable forwards
 * every operation to the inner protocol, providing a base class for
 * protocol transformers (e.g. multiplexing, compression, logging).
 *
 * Usage:
 *   thrift_protocol_t *inner = ...;
 *   thrift_protocol_decorator_t *dec;
 *   thrift_protocol_decorator_new(inner, &dec);
 *   thrift_protocol_t *proto = THRIFT_PROTOCOL_FROM_DECORATOR(dec);
 *   // use *proto as a regular protocol
 */

typedef struct thrift_protocol_decorator thrift_protocol_decorator_t;

struct thrift_protocol_decorator {
    const struct thrift_protocol_vtable *vtable;
    thrift_transport_t *transport;
    thrift_protocol_t *inner;
};

thrift_status_t thrift_protocol_decorator_new(
    thrift_protocol_t *inner,
    thrift_protocol_t **out);

/*
 * Access the wrapped inner protocol.
 */
static inline thrift_protocol_t *
thrift_protocol_decorator_get_inner(thrift_protocol_decorator_t *dec)
{
    return dec ? dec->inner : NULL;
}

/*
 * Cast between decorator and protocol types.
 */
#define THRIFT_PROTOCOL_FROM_DECORATOR(d) \
    ((thrift_protocol_t *)(d))

#endif /* THRIFT_PROTOCOL_DECORATOR_H */
