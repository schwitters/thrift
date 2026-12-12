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

#ifndef THRIFT_MULTIPLEXED_PROCESSOR_H
#define THRIFT_MULTIPLEXED_PROCESSOR_H

#include <stddef.h>

#include "thrift/c_c11/thrift.h"
#include "thrift/c_c11/processor/thrift_processor.h"

/*
 * Multiplexed Processor — routes incoming messages to per-service
 * processors based on the service name prefix.
 *
 * The multiplexed protocol (client-side) prefixes method names with
 * "service_name:" before writing them to the wire. This processor
 * reads the prefix, looks up the corresponding per-service processor,
 * strips the prefix, and dispatches the message to it.
 *
 * Usage:
 *   thrift_multiplexed_processor_t *mux;
 *   thrift_multiplexed_processor_new("DefaultService", &mux);
 *
 *   thrift_multiplexed_processor_register_processor(
 *       mux, "Calculator", calc_processor);
 *   thrift_multiplexed_processor_register_processor(
 *       mux, "WeatherReport", weather_processor);
 *
 *   // Then use mux as your server-side processor:
 *   thrift_multiplexed_processor_process(mux, in, out, ctx);
 *
 * Requires: thrift_protocol_stored_message (for stripping the prefix
 *           when dispatching to the per-service processor).
 */

typedef struct thrift_multiplexed_processor thrift_multiplexed_processor_t;

struct thrift_multiplexed_processor {
    const thrift_processor_vtable_t *vtable;

    /* Default service name (used when no prefix is present) */
    char *default_name;

    /* Service name -> processor mapping */
    const thrift_processor_t **processors;
    const char **service_names;
    size_t count;
    size_t capacity;
};

/*
 * Create a multiplexed processor with the given default service name.
 * The default is used when an incoming message has no "service:" prefix.
 */
thrift_status_t thrift_multiplexed_processor_new(
    const char *default_name,
    thrift_multiplexed_processor_t **out);

/*
 * Register a per-service processor under the given service name.
 * The processor must already be created and is NOT owned by the
 * multiplexed processor.
 */
thrift_status_t thrift_multiplexed_processor_register_processor(
    thrift_multiplexed_processor_t *mux,
    const char *service_name,
    thrift_processor_t *processor);

/*
 * Free the multiplexed processor (does NOT free inner processors).
 */
void thrift_multiplexed_processor_free(thrift_processor_t *p);

/*
 * Process an incoming multiplexed request.
 * This is the main entry point — reads the message header,
 * dispatches to the appropriate per-service processor.
 */
thrift_status_t thrift_multiplexed_processor_process(
    thrift_multiplexed_processor_t *mux,
    thrift_protocol_t *in,
    thrift_protocol_t *out,
    void *connection_context);

#endif /* THRIFT_MULTIPLEXED_PROCESSOR_H */
