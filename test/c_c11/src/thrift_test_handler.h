/*
 * Licensed to the Apache Software Foundation (ASF) under one
 * or more contributor license agreements.  See the NOTICE file
 * distributed with this work for additional information
 * regarding copyright ownership.  The ASF licenses this file
 * to you under the Apache License, Version 2.0 (the
 * "License"); you may not use this file except in compliance
 * with the License.  You may obtain a copy of the License at
 *
 *   http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing,
 * software distributed under the License is distributed on an
 * "AS IS" BASIS, WITHOUT WARRANTIES OR CONDITIONS OF ANY
 * KIND, either express or implied.  See the License for the
 * specific language governing permissions and limitations
 * under the License.
 */

#ifndef THRIFT_TEST_HANDLER_H
#define THRIFT_TEST_HANDLER_H

#include "thrift/c_c11/thrift.h"
#include "ThriftTest.h"

/*
 * Handler context — holds all the per-instance state for service methods.
 * Each handler method receives this pointer as user_data.
 */
typedef struct thrift_test_handler {
    /* Log callback for test output */
    int (*log)(void *ctx, const char *fmt, ...);
    void *log_ctx;
} thrift_test_handler_t;

/*
 * Second service handler context
 */
typedef struct second_service_handler {
    int (*log)(void *ctx, const char *fmt, ...);
    void *log_ctx;
} second_service_handler_t;

#endif /* THRIFT_TEST_HANDLER_H */
