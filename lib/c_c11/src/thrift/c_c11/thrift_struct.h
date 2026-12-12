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

#ifndef THRIFT_STRUCT_H
#define THRIFT_STRUCT_H

#include <stdint.h>
#include <stddef.h>

#include "thrift/c_c11/thrift.h"
#include "thrift/c_c11/protocol/thrift_protocol.h"

typedef struct thrift_struct thrift_struct_t;

/*
 * Struct base — generated structs inherit read/write through fn pointers.
 *
 * Every generated Thrift struct has:
 *   - a thrift_struct_t base header
 *   - a vtable with alloc/free/read/write methods
 */
struct thrift_struct {
    const struct {
        void    *(*alloc)(void);
        void     (*free)(void *self);
        int      (*read)(void *self, thrift_protocol_t *proto);
        int      (*write)(const void *self, thrift_protocol_t *proto);
    } *vtable;
};

/*
 * Public API
 */
thrift_status_t thrift_struct_read(thrift_struct_t *s,
                                   thrift_protocol_t *proto);
thrift_status_t thrift_struct_write(const thrift_struct_t *s,
                                    thrift_protocol_t *proto);

#endif /* THRIFT_STRUCT_H */
