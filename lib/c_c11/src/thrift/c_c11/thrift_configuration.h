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

#ifndef THRIFT_CONFIGURATION_H
#define THRIFT_CONFIGURATION_H

#include <stdint.h>

#include "thrift/c_c11/thrift.h"

/*
 * Configuration — central settings for max message size, frame size,
 * recursion depth, etc.
 */
struct thrift_config {
    int64_t max_message_size;
    int64_t max_frame_size;
    int     recursion_depth;
};

thrift_status_t thrift_config_new(thrift_config_t **out);
void thrift_config_free(thrift_config_t *c);

void thrift_config_set_max_message_size(thrift_config_t *c,
                                        int64_t size);
void thrift_config_set_max_frame_size(thrift_config_t *c,
                                      int64_t size);
void thrift_config_set_recursion_depth(thrift_config_t *c,
                                       int depth);

#endif /* THRIFT_CONFIGURATION_H */
