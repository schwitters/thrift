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

#ifndef THRIFT_APPLICATION_EXCEPTION_H
#define THRIFT_APPLICATION_EXCEPTION_H

#include <stdint.h>

#include "thrift/c_c11/thrift.h"

/*
 * TApplicationException — protocol-level error struct.
 *
 * Wire format (Thrift struct "TApplicationException"):
 *   field 1: message  (T_STRING)
 *   field 2: type     (T_I32)
 */

typedef enum thrift_application_exception_type {
    THRIFT_APPLICATION_EXCEPTION_UNKNOWN          = 0,
    THRIFT_APPLICATION_EXCEPTION_UNKNOWN_METHOD   = 1,
    THRIFT_APPLICATION_EXCEPTION_INVALID_HANDLER  = 2,
    THRIFT_APPLICATION_EXCEPTION_UNKNOWN_DESERIALIZE_TYPE = 3,
    THRIFT_APPLICATION_EXCEPTION_UNKNOWN_DESERIALIZE_RESULT = 4,
    THRIFT_APPLICATION_EXCEPTION_UNKNOWN_DESERIALIZE_SET_ELEMENT = 5,
    THRIFT_APPLICATION_EXCEPTION_UNKNOWN_DESERIALIZE_MAP_KEY = 6,
    THRIFT_APPLICATION_EXCEPTION_UNKNOWN_DESERIALIZE_MAP_VALUE = 7,
    THRIFT_APPLICATION_EXCEPTION_UNKNOWN_DESERIALIZE_LIST_ELEMENT = 8,
    THRIFT_APPLICATION_EXCEPTION_UNKNOWN_DESERIALIZE_STRUCT = 9,
    THRIFT_APPLICATION_EXCEPTION_UNKNOWN_DESERIALIZE_FIELD = 10,
} thrift_application_exception_type_t;

typedef struct thrift_application_exception
    thrift_application_exception_t;

/*
 * VTable — alloc/free/read/write.
 */
typedef struct {
    void               *(*alloc)(void);
    void               (*free)(void *self);
    thrift_status_t       (*read)(void *self, thrift_protocol_t *proto);
    thrift_status_t       (*write)(const void *self, thrift_protocol_t *proto);
} thrift_application_exception_vtable_t;

struct thrift_application_exception {
    const thrift_application_exception_vtable_t *vtable;
    int32_t  type;
    char    *message;
};

/*
 * Public API
 */
thrift_status_t thrift_application_exception_new(
    int32_t type, const char *message,
    thrift_application_exception_t **out);

void thrift_application_exception_free(
    thrift_application_exception_t *e);

#endif /* THRIFT_APPLICATION_EXCEPTION_H */
