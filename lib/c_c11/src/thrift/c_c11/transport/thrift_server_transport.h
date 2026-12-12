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

#ifndef THRIFT_SERVER_TRANSPORT_H
#define THRIFT_SERVER_TRANSPORT_H

#include <stdint.h>
#include <stddef.h>

#include "thrift/c_c11/thrift.h"
#include "thrift/c_c11/thrift_configuration.h"

/*
 * Abstract base class for server-side transports.
 *
 * Provides:
 *   - listen()    : put transport into listening mode
 *   - accept()    : accept next client connection
 *   - close()     : close the server socket
 *   - message size tracking: validate and count consumed bytes
 */

typedef struct thrift_server_transport thrift_server_transport_t;

struct thrift_server_transport_vtable {
    /* Server operations */
    thrift_status_t (*listen)(void *self);
    thrift_status_t (*accept)(void *self, thrift_transport_t **client_out);
    thrift_status_t (*close)(void *self);

    /* Message size tracking */
    void (*update_known_message_size)(void *self, int64_t size);
    thrift_status_t (*check_read_bytes_available)(void *self);
    void (*reset_consumed_message_size)(void *self);
    int64_t (*count_consumed_message_bytes)(void *self);

    /* Cleanup */
    void (*free)(void *self);
};

struct thrift_server_transport {
    const struct thrift_server_transport_vtable *vtable;
    thrift_config_t *configuration;
    int64_t remaining_message_size;
    int64_t known_message_size;
    int64_t consumed_message_bytes;
};

/*
 * Public API
 */
thrift_status_t thrift_server_transport_new(
    thrift_server_transport_t **out);

thrift_status_t thrift_server_transport_open(thrift_server_transport_t *st);

thrift_status_t thrift_server_transport_accept(
    thrift_server_transport_t *st,
    thrift_transport_t **client_out);

thrift_status_t thrift_server_transport_close(
    thrift_server_transport_t *st);

void thrift_server_transport_free(thrift_server_transport_t *st);

/* Message size tracking */
void thrift_server_transport_update_known_message_size(
    thrift_server_transport_t *st, int64_t size);

thrift_status_t thrift_server_transport_check_read_bytes_available(
    thrift_server_transport_t *st);

void thrift_server_transport_reset_consumed_message_size(
    thrift_server_transport_t *st);

int64_t thrift_server_transport_count_consumed_message_bytes(
    thrift_server_transport_t *st);

#endif /* THRIFT_SERVER_TRANSPORT_H */
