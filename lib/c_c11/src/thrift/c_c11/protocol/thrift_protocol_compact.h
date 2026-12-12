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

#ifndef THRIFT_PROTOCOL_COMPACT_H
#define THRIFT_PROTOCOL_COMPACT_H

#include <stddef.h>
#include <stdint.h>

#include "thrift/c_c11/thrift.h"
#include "thrift/c_c11/transport/thrift_transport.h"
#include "thrift/c_c11/protocol/thrift_protocol.h"

typedef struct thrift_compact_protocol thrift_compact_protocol_t;

/*
 * Compact protocol — delta-encoded field IDs, zigzag integers.
 * Wire format matches C++ TCompactProtocol (THRIFT-110).
 *
 * Field header: low nibble = C++ compact type code,
 *               high nibble = field ID delta (1-15),
 *               or 0x0 = extended format (type byte + zigzag varint field ID).
 */
struct thrift_compact_protocol {
    const struct thrift_protocol_vtable *vtable;
    thrift_transport_t *transport;

    /* State for delta encoding */
    int16_t last_field_id;
    int16_t last_field_type;

    /* Boolean deferred encoding: T_BOOL writeFieldBegin saves state,
     * writeBool emits the header with type 0x01/0x02 + field ID delta. */
    int has_bool_pending;
    int16_t bool_field_id;
    int16_t bool_last_field_id;  /* last_field_id BEFORE T_BOOL update */

    /* Boolean value from field header (C++ compact encodes bool value in type
     * code 0x01/0x02). Stored by readFieldBegin, consumed by readBool. */
    int has_bool_value;
    int bool_value;  /* true or false */
};

thrift_status_t thrift_compact_protocol_new(
    thrift_transport_t *transport,
    thrift_protocol_t **out);

void thrift_compact_protocol_free(thrift_protocol_t *p);

#endif /* THRIFT_PROTOCOL_COMPACT_H */
