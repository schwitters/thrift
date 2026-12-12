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

#include "thrift/c_c11/processor/thrift_processor.h"

thrift_status_t thrift_processor_process(thrift_processor_t *p,
                                         thrift_protocol_t *in,
                                         thrift_protocol_t *out,
                                         void *connection_context)
{
    if (p == NULL || in == NULL || out == NULL)
        return THRIFT_STATUS_INVAL;
    if (p->vtable == NULL || p->vtable->process == NULL)
        return THRIFT_STATUS_INVAL;

    int bytes = p->vtable->process(p, in, out, connection_context);
    if (bytes < 0)
        return THRIFT_STATUS_PROTOCOL;
    return THRIFT_STATUS_OK;
}

void thrift_processor_free(thrift_processor_t *p)
{
    if (p == NULL)
        return;
    if (p->vtable && p->vtable->free)
        p->vtable->free(p);
}
