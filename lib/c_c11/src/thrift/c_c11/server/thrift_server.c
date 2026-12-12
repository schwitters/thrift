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

#include "thrift/c_c11/server/thrift_server.h"

#include <stdlib.h>

thrift_status_t thrift_server_new(thrift_transport_t *server_transport,
                                  thrift_processor_t *processor,
                                  thrift_server_t **out)
{
    if (server_transport == NULL || processor == NULL || out == NULL)
        return THRIFT_STATUS_INVAL;

    thrift_server_t *s = calloc(1, sizeof(*s));
    if (s == NULL)
        return THRIFT_STATUS_NOMEM;

    s->server_transport = server_transport;
    s->processor        = processor;

    *out = s;
    return THRIFT_STATUS_OK;
}

void thrift_server_free(thrift_server_t *s)
{
    if (s == NULL)
        return;
    if (s->vtable && s->vtable->free)
        s->vtable->free(s);
}
