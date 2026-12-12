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

#include "thrift/c_c11/thrift_struct.h"

thrift_status_t thrift_struct_read(thrift_struct_t *s,
                                   thrift_protocol_t *proto)
{
    if (s == NULL || proto == NULL)
        return THRIFT_STATUS_INVAL;
    if (s->vtable == NULL || s->vtable->read == NULL)
        return THRIFT_STATUS_INVAL;

    int bytes = s->vtable->read(s, proto);
    if (bytes < 0)
        return THRIFT_STATUS_PROTOCOL;
    return THRIFT_STATUS_OK;
}

thrift_status_t thrift_struct_write(const thrift_struct_t *s,
                                    thrift_protocol_t *proto)
{
    if (s == NULL || proto == NULL)
        return THRIFT_STATUS_INVAL;
    if (s->vtable == NULL || s->vtable->write == NULL)
        return THRIFT_STATUS_INVAL;

    int bytes = s->vtable->write(s, proto);
    if (bytes < 0)
        return THRIFT_STATUS_PROTOCOL;
    return THRIFT_STATUS_OK;
}
