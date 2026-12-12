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

#define _POSIX_C_SOURCE 200809L

#include <signal.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "thrift/c_c11/thrift.h"
#include "thrift/c_c11/processor/thrift_processor.h"
#include "thrift/c_c11/protocol/thrift_protocol.h"
#include "thrift/c_c11/protocol/thrift_protocol_stored_message.h"
#include "thrift/c_c11/server/thrift_simple_server.h"
#include "thrift/c_c11/transport/thrift_transport_buffered.h"
#include "thrift/c_c11/transport/thrift_transport_server_socket.h"

#include "ThriftTest.h"
#include "thrift_test_handler.h"

/* Forward declarations — process functions are in generated code but not
   declared in the header */
extern int thrift_test_process(thrift_protocol_t *protocol,
                                thrift_test_server_t *server);
extern int second_service_process(thrift_protocol_t *protocol,
                                   second_service_server_t *server);

/* Global server pointer for SIGINT handler */
static thrift_server_t *g_server = NULL;

static void sigint_handler(int sig)
{
    (void)sig;
    if (g_server)
        g_server->vtable->stop(g_server);
}

/* ------------------------------------------------------------------ */
/* Multiplexed processor that routes to thrift_test_process /          */
/* second_service_process                                              */
/* ------------------------------------------------------------------ */

typedef struct {
    const thrift_processor_vtable_t *vtable;
    char *default_name;
    const thrift_processor_t **processors;
    const char **service_names;
    size_t count;
    size_t capacity;
} mux_router_t;

static int mux_router_process(void *self,
                              thrift_protocol_t *in,
                              thrift_protocol_t *out,
                              void *connection_context);
static void mux_router_free(void *self);

static const thrift_processor_vtable_t mux_router_vtable = {
    .process = mux_router_process,
    .free    = mux_router_free,
};

/* Global server objects */
static thrift_test_server_t *g_test_server = NULL;
static second_service_server_t *g_second_server = NULL;

#define MUX_SELF ((mux_router_t *)self)

static int mux_router_process(void *self,
                              thrift_protocol_t *in,
                              thrift_protocol_t *out,
                              void *connection_context)
{
    (void)connection_context;
    mux_router_t *mux = MUX_SELF;

    const char *msg_name = NULL;
    t_message_type_t msg_type;
    int32_t seqid;

    thrift_status_t st = thrift_protocol_read_message_begin(
        in, &msg_name, &msg_type, &seqid);
    if (st != THRIFT_STATUS_OK)
        return -1;

    if (msg_name == NULL) {
        thrift_protocol_skip(in, T_STRUCT);
        free((void *)msg_name);
        return -1;
    }

    const char *sep = strstr(msg_name, ":");
    if (sep != NULL) {
        /* Multiplexed: "ServiceName:methodName" */
        size_t name_len = (size_t)(sep - msg_name);

        /* Find the matching service processor */
        int idx = -1;
        for (size_t i = 0; i < mux->count; i++) {
            if (strncmp(mux->service_names[i], msg_name, name_len) == 0 &&
                mux->service_names[i][name_len] == '\0') {
                idx = (int)i;
                break;
            }
        }

        if (idx < 0) {
            thrift_protocol_skip(in, T_STRUCT);
            free((void *)msg_name);
            return -1;
        }

        const char *method_name = sep + 1;

        /* Create stored message protocol for the inner method */
        thrift_protocol_t *stored = NULL;
        st = thrift_protocol_stored_message_new(
            in, method_name, msg_type, seqid, &stored);
        if (st != THRIFT_STATUS_OK) {
            free((void *)msg_name);
            return -1;
        }

        /* Dispatch to the per-service process function */
        int result;
        if (strncmp(mux->service_names[idx], "ThriftTest", 10) == 0) {
            result = thrift_test_process(stored, g_test_server);
        } else if (strncmp(mux->service_names[idx], "SecondService", 13) == 0) {
            result = second_service_process(stored, g_second_server);
        } else {
            result = -1;
        }

        thrift_protocol_t *stored_free = stored;
        thrift_protocol_free(stored_free);
        free((void *)msg_name);
        return result;
    }

    /* Non-multiplexed: check if it matches default */
    if (mux->default_name != NULL && strcmp(msg_name, mux->default_name) == 0) {
        int result;
        if (strncmp(mux->default_name, "ThriftTest", 10) == 0) {
            result = thrift_test_process(in, g_test_server);
        } else {
            result = second_service_process(in, g_second_server);
        }
        free((void *)msg_name);
        return result;
    }

    /* Not recognized */
    thrift_protocol_skip(in, T_STRUCT);
    free((void *)msg_name);
    return -1;
}

static void mux_router_free(void *self)
{
    mux_router_t *mux = MUX_SELF;
    free(mux->default_name);
    free(mux->processors);
    free(mux->service_names);
    free(self);
}

/* ------------------------------------------------------------------ */
/* Log helper — adapts fprintf to the handler log callback signature  */
/* ------------------------------------------------------------------ */

static int log_to_stdout(void *ctx, const char *fmt, ...)
{
    (void)ctx;
    va_list args;
    va_start(args, fmt);
    vfprintf(stdout, fmt, args);
    va_end(args);
    return 0;
}

/* ------------------------------------------------------------------ */
/* Main                                                                */
/* ------------------------------------------------------------------ */

int main(int argc, char **argv)
{
    static int port = 9090;
    static char *path_option = NULL;
    static int multiplexed = 0;

    /* Parse minimal command-line args */
    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--port") == 0 && i + 1 < argc) {
            port = atoi(argv[++i]);
        } else if (strcmp(argv[i], "--domain-socket") == 0 && i + 1 < argc) {
            path_option = argv[++i];
        } else if (strcmp(argv[i], "--multiplexed") == 0) {
            multiplexed = 1;
        } else if (strcmp(argv[i], "--help") == 0) {
            printf("Usage: %s [--port N] [--domain-socket PATH] [--multiplexed]\n",
                   argv[0]);
            return 0;
        }
    }

    /* Create handler contexts */
    thrift_test_handler_t test_handler;
    memset(&test_handler, 0, sizeof(test_handler));
    test_handler.log = log_to_stdout;
    test_handler.log_ctx = NULL;

    second_service_handler_t second_handler;
    memset(&second_handler, 0, sizeof(second_handler));
    second_handler.log = log_to_stdout;
    second_handler.log_ctx = NULL;

    /* Create generated server objects */
    g_test_server = thrift_test_server_new(&test_handler);
    g_second_server = second_service_server_new(&second_handler);
    if (!g_test_server || !g_second_server) {
        fprintf(stderr, "Failed to create server objects\n");
        return 1;
    }

    /* Create mux router for multiplexed or single service */
    mux_router_t *mux = calloc(1, sizeof(*mux));
    if (!mux) {
        fprintf(stderr, "malloc failed\n");
        return 1;
    }
    mux->vtable = &mux_router_vtable;
    mux->default_name = strdup("ThriftTest");
    mux->processors = NULL;
    mux->service_names = NULL;
    mux->count = 0;
    mux->capacity = 0;

    if (multiplexed) {
        /* Register services for multiplexed routing */
        #define MUX_REG(name) do { \
            if (mux->count >= mux->capacity) { \
                size_t nc = mux->capacity == 0 ? 8 : mux->capacity * 2; \
                const thrift_processor_t **np = realloc(mux->processors, \
                    nc * sizeof(*mux->processors)); \
                const char **ns = realloc(mux->service_names, \
                    nc * sizeof(*mux->service_names)); \
                if (!np || !ns) { free(np); free(ns); goto fail; } \
                mux->processors = np; \
                mux->service_names = ns; \
                mux->capacity = nc; \
            } \
            mux->processors[mux->count] = NULL; \
            mux->service_names[mux->count] = (name); \
            mux->count++; \
        } while(0)

        MUX_REG("ThriftTest");
        MUX_REG("SecondService");
    }

    /* Create processor from mux_router */
    thrift_processor_t *processor = (thrift_processor_t *)mux;

    /* Create server transport */
    thrift_transport_server_socket_t *srv_sock = NULL;
    thrift_status_t st;
    if (path_option) {
        st = thrift_transport_server_socket_new_unix(path_option, 1024, &srv_sock);
    } else {
        st = thrift_transport_server_socket_new("0.0.0.0", (uint16_t)port, 1024, &srv_sock);
    }
    if (st != THRIFT_STATUS_OK) {
        fprintf(stderr, "Failed to create server socket\n");
        goto fail;
    }
    thrift_transport_t *server_transport = (thrift_transport_t *)srv_sock;

    /* Create simple server */
    thrift_server_t *server = NULL;
    st = thrift_simple_server_new(server_transport, processor, &server);
    if (st != THRIFT_STATUS_OK) {
        fprintf(stderr, "Failed to create server\n");
        goto fail;
    }

    /* Install SIGINT handler */
    struct sigaction sa;
    memset(&sa, 0, sizeof(sa));
    sa.sa_handler = sigint_handler;
    sigaction(SIGINT, &sa, NULL);

    if (path_option) {
        printf("Starting %s server on: %s\n",
               multiplexed ? "multiplexed" : "single", path_option);
    } else {
        printf("Starting %s server on port: %d\n",
               multiplexed ? "multiplexed" : "single", port);
    }
    fflush(stdout);

    g_server = server;
    server->vtable->serve(server);

    puts("done.");

    /* Cleanup */
    g_server = NULL;
    thrift_server_free(server);
    thrift_transport_free(server_transport);
    /* processor/mux not freed — they're global/static */
    if (g_test_server) thrift_test_server_free(g_test_server);
    if (g_second_server) second_service_server_free(g_second_server);
    return 0;

fail:
    if (g_test_server) thrift_test_server_free(g_test_server);
    if (g_second_server) second_service_server_free(g_second_server);
    free(mux->default_name);
    free(mux->processors);
    free(mux->service_names);
    free(mux);
    return 1;
}
