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

#ifndef THRIFT_H
#define THRIFT_H

#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>

/*
 * thrift_status_t — explicit status return type.
 *
 * Every fallible function returns a thrift_status_t. Positive values
 * are byte counts; negative values are error codes.  Zero means
 * success with no data transferred.
 */
typedef enum thrift_status {
    THRIFT_STATUS_OK              =  0,
    THRIFT_STATUS_EOF             = -1,
    THRIFT_STATUS_AGAIN           = -2,
    THRIFT_STATUS_INVAL           = -3,
    THRIFT_STATUS_NOMEM           = -4,
    THRIFT_STATUS_OVERFLOW        = -5,
    THRIFT_STATUS_PROTOCOL        = -6,
    THRIFT_STATUS_TRANSPORT       = -7,
    THRIFT_STATUS_NOT_OPEN        = -9,
    THRIFT_STATUS_INTERNAL        = -8,
} thrift_status_t;

/*
 * TType — Thrift field types (wire format).
 * Values must match the Thrift specification exactly.
 */
typedef enum {
    T_STOP     =  0,
    T_VOID     =  1,
    T_BOOL     =  2,
    T_BYTE     =  3,
    /* T_I8 reserved for backward compatibility */
    T_I16      =  6,
    T_I32      =  8,
    T_U64      =  9,
    T_I64      = 10,
    T_DOUBLE   =  4,
    T_STRING   = 11,
    T_STRUCT   = 12,
    T_MAP      = 13,
    T_SET      = 14,
    T_LIST     = 15,
    T_UUID     = 16,
} t_type_t;

/*
 * TMessageType — Thrift message types (wire format).
 */
typedef enum {
    T_CALL      = 1,
    T_REPLY     = 2,
    T_EXCEPTION = 3,
    T_ONEWAY    = 4,
} t_message_type_t;

/*
 * TProtocolType — Thrift protocol identifiers.
 */
typedef enum {
    T_BINARY_PROTOCOL      = 0,
    T_JSON_PROTOCOL        = 1,
    T_COMPACT_PROTOCOL     = 2,
} t_protocol_type_t;

/*
 * TProtocolException types.
 */
typedef enum {
    T_PROTOCOL_UNKNOWN              = 0,
    T_PROTOCOL_INVALID_DATA         = 1,
    T_PROTOCOL_NEGATIVE_SIZE        = 2,
    T_PROTOCOL_SIZE_LIMIT           = 3,
    T_PROTOCOL_BAD_VERSION          = 10,
    T_PROTOCOL_NOT_IMPLEMENTED      = 11,
    T_PROTOCOL_DEPTH_LIMIT          = 12,
} t_protocol_exception_type_t;

/*
 * TTransportException types.
 */
typedef enum {
    T_TRANSPORT_UNKNOWN             = 0,
    T_TRANSPORT_NOT_OPEN            = 1,
    T_TRANSPORT_TIMED_OUT           = 2,
    T_TRANSPORT_END_OF_FILE         = 3,
    T_TRANSPORT_INTERRUPTED         = 4,
    T_TRANSPORT_BAD_ARGS            = 5,
    T_TRANSPORT_CORRUPTED_DATA      = 6,
    T_TRANSPORT_INTERNAL_ERROR      = 7,
    T_TRANSPORT_CLIENT_DISCONNECT   = 8,
} t_transport_exception_type_t;

/*
 * Thrift binary protocol version constant.
 * VERSION_MASK = 0xffff0000, VERSION_1 = 0x80010000
 */
#define THRIFT_BINARY_VERSION_1   0x80010000u
#define THRIFT_BINARY_VERSION_MASK 0xffff0000u

/*
 * Default limits (configurable via thrift_configuration_t).
 */
#define THRIFT_DEFAULT_MAX_MESSAGE_SIZE  (104857600) /* 100 MiB */
#define THRIFT_DEFAULT_MAX_FRAME_SIZE    (104857600) /* 100 MiB */
#define THRIFT_DEFAULT_RECURSION_DEPTH   (16)

/*
 * Forward declarations — opaque handles.
 * Each module (transport, protocol, processor, struct) defines its
 * own opaque handle in its respective header.
 */
typedef struct thrift_transport thrift_transport_t;
typedef struct thrift_protocol  thrift_protocol_t;
typedef struct thrift_struct    thrift_struct_t;
typedef struct thrift_processor thrift_processor_t;
typedef struct thrift_config    thrift_config_t;

#endif /* THRIFT_H */
