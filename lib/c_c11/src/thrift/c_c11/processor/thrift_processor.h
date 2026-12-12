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

#ifndef THRIFT_PROCESSOR_H
#define THRIFT_PROCESSOR_H

#include "thrift/c_c11/thrift.h"
#include "thrift/c_c11/protocol/thrift_protocol.h"

typedef struct {
    int (*process)(void *self,
                   thrift_protocol_t *in,
                   thrift_protocol_t *out,
                   void *connection_context);
    void (*free)(void *self);
} thrift_processor_vtable_t;

/*
 * Processor base — parses incoming messages and dispatches.
 *
 * Each processor must implement process(), which reads a message
 * from the input protocol and writes the response to the output
 * protocol.  The connection context is currently unused.
 */
struct thrift_processor {
    const thrift_processor_vtable_t *vtable;
};

thrift_status_t thrift_processor_process(thrift_processor_t *p,
                                         thrift_protocol_t *in,
                                         thrift_protocol_t *out,
                                         void *connection_context);
void thrift_processor_free(thrift_processor_t *p);

#endif /* THRIFT_PROCESSOR_H */
