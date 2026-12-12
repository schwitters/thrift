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

#include "thrift/c_c11/thrift_configuration.h"

#include <stdlib.h>

thrift_status_t thrift_config_new(thrift_config_t **out)
{
    if (out == NULL)
        return THRIFT_STATUS_INVAL;

    thrift_config_t *c = calloc(1, sizeof(*c));
    if (c == NULL)
        return THRIFT_STATUS_NOMEM;

    c->max_message_size = THRIFT_DEFAULT_MAX_MESSAGE_SIZE;
    c->max_frame_size   = THRIFT_DEFAULT_MAX_FRAME_SIZE;
    c->recursion_depth  = THRIFT_DEFAULT_RECURSION_DEPTH;

    *out = c;
    return THRIFT_STATUS_OK;
}

void thrift_config_free(thrift_config_t *c)
{
    free(c);
}

void thrift_config_set_max_message_size(thrift_config_t *c,
                                        int64_t size)
{
    if (c == NULL)
        return;
    c->max_message_size = size;
}

void thrift_config_set_max_frame_size(thrift_config_t *c,
                                      int64_t size)
{
    if (c == NULL)
        return;
    c->max_frame_size = size;
}

void thrift_config_set_recursion_depth(thrift_config_t *c,
                                       int depth)
{
    if (c == NULL)
        return;
    c->recursion_depth = depth;
}
