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

#include <stdlib.h>
#include <stdio.h>

#include "thrift/c_c11/server/thrift_simple_server.h"
#include "thrift/c_c11/transport/thrift_transport_buffered.h"
#include "thrift/c_c11/transport/thrift_transport_server_socket.h"
#include "thrift/c_c11/protocol/thrift_protocol_binary.h"
#include "thrift/c_c11/processor/thrift_processor.h"

/* ------------------------------------------------------------------ */
/* Forward declarations                                                */
/* ------------------------------------------------------------------ */

static void simple_serve(void *self);
static void simple_stop(void *self);
static void simple_free(void *self);

static const thrift_simple_server_vtable_t simple_vtable = {
    .serve = simple_serve,
    .stop  = simple_stop,
    .free  = simple_free,
};

/* ------------------------------------------------------------------ */
/* Server loop — single-threaded, blocking                             */
/* ------------------------------------------------------------------ */

static void simple_serve(void *self)
{
    thrift_simple_server_t *ss = (thrift_simple_server_t *)self;
    ss->run = 1;

    if (thrift_transport_open(ss->server_transport) != THRIFT_STATUS_OK)
        return;

    while (ss->run) {
        thrift_transport_t *client_transport = NULL;
        thrift_status_t st = thrift_transport_server_socket_accept(
            ss->server_transport, &client_transport);
        if (st != THRIFT_STATUS_OK) {
            if (ss->run)
                fprintf(stderr, "accept failed: %d\n", (int)st);
            break;
        }

        thrift_transport_t *buffered = NULL;
        st = thrift_buffered_transport_new(client_transport, &buffered);
       if (st != THRIFT_STATUS_OK) {
            thrift_transport_free(client_transport);
            continue;
        }

        thrift_protocol_t *proto_in = NULL;
        st = thrift_binary_protocol_new(buffered, &proto_in);
        if (st != THRIFT_STATUS_OK) {
            thrift_buffered_transport_free(buffered);
            continue;
        }

        thrift_protocol_t *proto_out = NULL;
        st = thrift_binary_protocol_new(buffered, &proto_out);
        if (st != THRIFT_STATUS_OK) {
            thrift_binary_protocol_free(proto_in);
            thrift_buffered_transport_free(buffered);
            continue;
        }

        /* Process multiple requests on the same connection */
        while (ss->run) {
            thrift_status_t process_st = thrift_processor_process(ss->processor, proto_in, proto_out, NULL);

            thrift_buffered_transport_flush(buffered);

            if (process_st != THRIFT_STATUS_OK)
                break;
        }

        /* Clean up protocols and transport for this connection */
        thrift_binary_protocol_free(proto_out);
        thrift_binary_protocol_free(proto_in);
        thrift_buffered_transport_free(buffered);
    }

    thrift_transport_close(ss->server_transport);
}

static void simple_stop(void *self)
{
    thrift_simple_server_t *ss = (thrift_simple_server_t *)self;
    ss->run = 0;
}

static void simple_free(void *self)
{
    thrift_simple_server_t *ss = (thrift_simple_server_t *)self;
    (void)ss;
    /* server_transport and processor are external — not freed here */
}

/* ------------------------------------------------------------------ */
/* Public API                                                          */
/* ------------------------------------------------------------------ */

thrift_status_t thrift_simple_server_new(
    thrift_transport_t *server_transport,
    thrift_processor_t *processor,
    thrift_server_t **out)
{
    if (server_transport == NULL || processor == NULL || out == NULL)
        return THRIFT_STATUS_INVAL;

    thrift_simple_server_t *ss = calloc(1, sizeof(*ss));
    if (ss == NULL)
        return THRIFT_STATUS_NOMEM;

    ss->vtable           = &simple_vtable;
    ss->server_transport = server_transport;
    ss->processor        = processor;
    ss->run              = 0;

    *out = (thrift_server_t *)ss;
    return THRIFT_STATUS_OK;
}

void thrift_simple_server_free(thrift_server_t *s)
{
    thrift_server_free(s);
}
