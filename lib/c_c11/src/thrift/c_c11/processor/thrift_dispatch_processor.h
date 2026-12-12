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

#ifndef THRIFT_DISPATCH_PROCESSOR_H
#define THRIFT_DISPATCH_PROCESSOR_H

#include "thrift/c_c11/thrift.h"
#include "thrift/c_c11/protocol/thrift_protocol.h"
#include "thrift/c_c11/processor/thrift_processor.h"

typedef struct thrift_dispatch_processor thrift_dispatch_processor_t;

/*
 * Handler function type — generated code provides these.
 * Reads an args struct from `in`, writes a result struct to `out`.
 * Returns bytes written on success, negative on error.
 */
typedef int (*thrift_dispatch_fn)(thrift_protocol_t *in,
                                  thrift_protocol_t *out);

/*
 * Method table entry — maps a method name to its handler function.
 * The last entry must have name == NULL.
 */
typedef struct {
    const char *name;
    thrift_dispatch_fn handler;
} thrift_dispatch_method_t;

/*
 * Dispatch processor — reads message header, looks up method name,
 * dispatches to registered handler.
 */
struct thrift_dispatch_processor {
    const thrift_processor_vtable_t *vtable;

    /* Method name -> handler mapping */
    thrift_dispatch_method_t *methods;
    size_t method_count;
};

/*
 * Create a dispatch processor with a set of methods.
 * `methods` is an array of name/handler pairs, terminated by { NULL, NULL }.
 * The array is NOT owned by the processor — caller must keep it alive.
 */
thrift_status_t thrift_dispatch_processor_new(
    const thrift_dispatch_method_t *methods,
    size_t method_count,
    thrift_processor_t **out);
void thrift_dispatch_processor_free(thrift_processor_t *p);

#endif /* THRIFT_DISPATCH_PROCESSOR_H */
