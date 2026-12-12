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
/*
 * Thrift Tutorial - c_c11 Server
 *
 * Uses generated calculator_process() for Calculator methods.
 * Handlers do NOT read/write message headers (calculator_process
 * handles that). Handlers only read/write the args/result structs.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <signal.h>

#include "thrift/c_c11/thrift.h"
#include "thrift/c_c11/processor/thrift_processor.h"
#include "thrift/c_c11/protocol/thrift_protocol.h"
#include "thrift/c_c11/transport/thrift_transport_server_socket.h"
#include "thrift/c_c11/server/thrift_simple_server.h"

#include "tutorial.h"

extern int calculator_process(thrift_protocol_t *protocol,
                              calculator_server_t *server);

/* Stub handlers required by calculator_process (not used — we dispatch manually) */
int calculator_ping_handler(void *user_data, thrift_protocol_t *proto) { (void)user_data; (void)proto; return 0; }
int calculator_add_handler(void *user_data, thrift_protocol_t *proto) { (void)user_data; (void)proto; return 0; }
int calculator_calculate_handler(void *user_data, thrift_protocol_t *proto) { (void)user_data; (void)proto; return 0; }
int calculator_zip_handler(void *user_data, thrift_protocol_t *proto) { (void)user_data; (void)proto; return 0; }

typedef struct shared_log_entry {
    int32_t key;
    char *value;
    struct shared_log_entry *next;
} shared_log_entry_t;

typedef struct tutorial_handler {
    FILE *log;
    shared_log_entry_t *log_head;
} tutorial_handler_t;

static tutorial_handler_t *g_handler = NULL;

#define LOG(h, ...) \
    do { if ((h)->log) fprintf((h)->log, __VA_ARGS__); } while(0)

/* ------------------------------------------------------------------ */
/* Calculator handler functions                                       */
/* NOTE: These do NOT call read_message_begin/write_message_begin.    */
/* calculator_process handles message headers. These only handle      */
/* the args struct (read) and result struct (write).                  */
/* ------------------------------------------------------------------ */

static int handle_ping(tutorial_handler_t *h,
                        thrift_protocol_t *in_proto,
                        thrift_protocol_t *out_proto)
{
    LOG(h, "ping()\n");
    /* Read args struct (ping has no args — just skip it) */
    if (thrift_protocol_read_struct_begin(in_proto, NULL) < 0) return -1;
    { const char *fn; t_type_t ft; int16_t fi;
      while (1) {
          if (thrift_protocol_read_field_begin(in_proto, &fn, &ft, &fi) < 0) return -1;
          if (ft == T_STOP) break;
          if (thrift_protocol_skip(in_proto, ft) < 0) return -1;
          if (thrift_protocol_read_field_end(in_proto) < 0) return -1;
      }}
    if (thrift_protocol_read_struct_end(in_proto) < 0) return -1;
    /* Write result to out_proto */
    if (thrift_protocol_write_message_begin(out_proto, "ping", T_REPLY, 0) < 0) return -1;
    if (thrift_protocol_write_struct_begin(out_proto, "ping_result") < 0) return -1;
    if (thrift_protocol_write_field_stop(out_proto) < 0) return -1;
    if (thrift_protocol_write_struct_end(out_proto) < 0) return -1;
    if (thrift_protocol_write_message_end(out_proto) < 0) return -1;
    return 0;
}

static int handle_add(tutorial_handler_t *h,
                      thrift_protocol_t *in_proto,
                      thrift_protocol_t *out_proto)
{
    int32_t num1 = 0, num2 = 0;
    LOG(h, "add()\n");
    /* Read args struct */
    if (thrift_protocol_read_struct_begin(in_proto, NULL) < 0) return -1;
    { const char *fn; t_type_t ft; int16_t fi;
      while (1) {
          if (thrift_protocol_read_field_begin(in_proto, &fn, &ft, &fi) < 0) return -1;
          if (ft == T_STOP) break;
          if (fi == 1 && ft == T_I32) { if (thrift_protocol_read_i32(in_proto, &num1) < 0) return -1; }
          else if (fi == 2 && ft == T_I32) { if (thrift_protocol_read_i32(in_proto, &num2) < 0) return -1; }
          else { if (thrift_protocol_skip(in_proto, ft) < 0) return -1; }
          if (thrift_protocol_read_field_end(in_proto) < 0) return -1;
      }}
    if (thrift_protocol_read_struct_end(in_proto) < 0) return -1;
    LOG(h, "  %d + %d\n", num1, num2);
    /* Write result to out_proto */
    if (thrift_protocol_write_message_begin(out_proto, "add", T_REPLY, 0) < 0) return -1;
    if (thrift_protocol_write_struct_begin(out_proto, "add_result") < 0) return -1;
    if (thrift_protocol_write_field_begin(out_proto, "_return", T_I32, 0) < 0) return -1;
    if (thrift_protocol_write_i32(out_proto, num1 + num2) < 0) return -1;
    if (thrift_protocol_write_field_end(out_proto) < 0) return -1;
    if (thrift_protocol_write_field_stop(out_proto) < 0) return -1;
    if (thrift_protocol_write_struct_end(out_proto) < 0) return -1;
    if (thrift_protocol_write_message_end(out_proto) < 0) return -1;
    return 0;
}

static int handle_calculate(tutorial_handler_t *h,
                            thrift_protocol_t *in_proto,
                            thrift_protocol_t *out_proto)
{
    int32_t logid = 0;
    work_t *work = work_alloc();
    if (!work) return -1;
    LOG(h, "calculate()\n");
    if (thrift_protocol_read_struct_begin(in_proto, NULL) < 0) { work_free(work); return -1; }
    { const char *fn; t_type_t ft; int16_t fi;
      while (1) {
          if (thrift_protocol_read_field_begin(in_proto, &fn, &ft, &fi) < 0) { work_free(work); return -1; }
          if (ft == T_STOP) break;
          if (fi == 1 && ft == T_I32) {
              if (thrift_protocol_read_i32(in_proto, &logid) < 0) { work_free(work); return -1; }
          } else if (fi == 2 && ft == T_STRUCT) {
              if (work_read(work, in_proto) < 0) { work_free(work); return -1; }
          } else {
              if (thrift_protocol_skip(in_proto, ft) < 0) { work_free(work); return -1; }
          }
          if (thrift_protocol_read_field_end(in_proto) < 0) { work_free(work); return -1; }
      }}
    if (thrift_protocol_read_struct_end(in_proto) < 0) { work_free(work); return -1; }
    LOG(h, "  %d: op=%d num1=%d num2=%d\n", logid, (int)work->op, work->num1, work->num2);
    int32_t result = 0;
    int ok = 1;
    switch (work->op) {
    case ADD: result = work->num1 + work->num2; break;
    case SUBTRACT: result = work->num1 - work->num2; break;
    case MULTIPLY: result = work->num1 * work->num2; break;
    case DIVIDE:
        if (work->num2 == 0) ok = 0;
        else result = work->num1 / work->num2;
        break;
    default: ok = 0; break;
    }
    work_free(work);
    if (!ok) {
        LOG(h, "  -> InvalidOperation\n");
        invalid_operation_t *exc = invalid_operation_alloc();
        if (!exc) return -1;
        exc->what_op = (int32_t)work->op;
        exc->__isset |= 1;
        exc->why = (work->op == DIVIDE) ? strdup("Cannot divide by 0") : strdup("Invalid Operation");
        exc->__isset |= 2;
        if (thrift_protocol_write_message_begin(out_proto, "calculate", T_EXCEPTION, 0) < 0) { invalid_operation_free(exc); return -1; }
        if (thrift_protocol_write_struct_begin(out_proto, "calculate_result") < 0) { invalid_operation_free(exc); return -1; }
        if (thrift_protocol_write_field_begin(out_proto, "ouch", T_STRUCT, 1) < 0) { invalid_operation_free(exc); return -1; }
        if (invalid_operation_write(exc, out_proto) < 0) { invalid_operation_free(exc); return -1; }
        if (thrift_protocol_write_field_end(out_proto) < 0) { invalid_operation_free(exc); return -1; }
        if (thrift_protocol_write_field_stop(out_proto) < 0) { invalid_operation_free(exc); return -1; }
        if (thrift_protocol_write_struct_end(out_proto) < 0) { invalid_operation_free(exc); return -1; }
        if (thrift_protocol_write_message_end(out_proto) < 0) { invalid_operation_free(exc); return -1; }
        invalid_operation_free(exc);
    } else {
        LOG(h, "  -> result=%d\n", result);
        shared_log_entry_t *entry = calloc(1, sizeof(*entry));
        if (entry) {
            entry->key = logid;
            char buf[32]; snprintf(buf, sizeof(buf), "%d", result);
            entry->value = strdup(buf);
            entry->next = h->log_head;
            h->log_head = entry;
        }
        if (thrift_protocol_write_message_begin(out_proto, "calculate", T_REPLY, 0) < 0) return -1;
        if (thrift_protocol_write_struct_begin(out_proto, "calculate_result") < 0) return -1;
        if (thrift_protocol_write_field_begin(out_proto, "_return", T_I32, 0) < 0) return -1;
        if (thrift_protocol_write_i32(out_proto, result) < 0) return -1;
        if (thrift_protocol_write_field_end(out_proto) < 0) return -1;
        if (thrift_protocol_write_field_stop(out_proto) < 0) return -1;
        if (thrift_protocol_write_struct_end(out_proto) < 0) return -1;
        if (thrift_protocol_write_message_end(out_proto) < 0) return -1;
    }
    return 0;
}

static int handle_zip(tutorial_handler_t *h,
                      thrift_protocol_t *in_proto,
                      thrift_protocol_t *out_proto)
{
    LOG(h, "zip()\n");
    if (thrift_protocol_read_struct_begin(in_proto, NULL) < 0) return -1;
    { const char *fn; t_type_t ft; int16_t fi;
      while (1) {
          if (thrift_protocol_read_field_begin(in_proto, &fn, &ft, &fi) < 0) return -1;
          if (ft == T_STOP) break;
          if (thrift_protocol_skip(in_proto, ft) < 0) return -1;
          if (thrift_protocol_read_field_end(in_proto) < 0) return -1;
      }}
    if (thrift_protocol_read_struct_end(in_proto) < 0) return -1;
    /* Oneway: no response */
    return 0;
}

/* ------------------------------------------------------------------ */
/* Processor wrapper for getStruct                                    */
/* ------------------------------------------------------------------ */

typedef struct {
    const thrift_processor_vtable_t *vtable;
    tutorial_handler_t *handler;
} tutorial_processor_t;

static int tutorial_processor_process(void *self,
                                       thrift_protocol_t *in,
                                       thrift_protocol_t *out,
                                       void *ctx);
static void tutorial_processor_free(void *self);

static const thrift_processor_vtable_t tutorial_processor_vtable = {
    .process = tutorial_processor_process,
    .free    = tutorial_processor_free,
};

static int tutorial_processor_process(void *self,
                                       thrift_protocol_t *in,
                                       thrift_protocol_t *out,
                                       void *ctx)
{
    tutorial_processor_t *tp = (tutorial_processor_t *)self;
    (void)ctx;

    /* Get method name first */
    const char *msg_name = NULL;
    t_message_type_t msg_type;
    int32_t seqid;
    int st = thrift_protocol_read_message_begin(in, &msg_name, &msg_type, &seqid);
    if (st < 0) return -1;
    if (msg_name == NULL) { thrift_protocol_skip(in, T_STRUCT); return -1; }

    /* Check for getStruct */
    if (strcmp(msg_name, "getStruct") == 0) {
        free((void *)msg_name);
        if (thrift_protocol_read_struct_begin(in, NULL) < 0) return -1;
        { const char *fn; t_type_t ft; int16_t fi;
          while (1) {
              if (thrift_protocol_read_field_begin(in, &fn, &ft, &fi) < 0) return -1;
              if (ft == T_STOP) break;
              if (thrift_protocol_skip(in, ft) < 0) return -1;
              if (thrift_protocol_read_field_end(in) < 0) return -1;
          }}
        if (thrift_protocol_read_struct_end(in) < 0) return -1;
        if (thrift_protocol_read_message_end(in) < 0) return -1;
        if (thrift_protocol_write_message_begin(out, "getStruct", T_REPLY, seqid) < 0) return -1;
        if (thrift_protocol_write_struct_begin(out, "getStruct_result") < 0) return -1;
        if (thrift_protocol_write_field_begin(out, "_return", T_STRUCT, 0) < 0) return -1;
        if (thrift_protocol_write_struct_begin(out, "shared_struct") < 0) return -1;
        if (thrift_protocol_write_field_begin(out, "key", T_I32, 1) < 0) return -1;
        if (thrift_protocol_write_i32(out, 0) < 0) return -1;
        if (thrift_protocol_write_field_end(out) < 0) return -1;
        if (thrift_protocol_write_field_begin(out, "value", T_STRING, 2) < 0) return -1;
        if (thrift_protocol_write_string(out, "") < 0) return -1;
        if (thrift_protocol_write_field_end(out) < 0) return -1;
        if (thrift_protocol_write_field_stop(out) < 0) return -1;
        if (thrift_protocol_write_struct_end(out) < 0) return -1;
        if (thrift_protocol_write_field_stop(out) < 0) return -1;
        if (thrift_protocol_write_struct_end(out) < 0) return -1;
        if (thrift_protocol_write_message_end(out) < 0) return -1;
        return 0;
    }

    /* Calculator methods — we've consumed the message header.
     * Handlers read args from `in` and write results to `out`. */
    if (strcmp(msg_name, "ping") == 0) {
        free((void *)msg_name);
        return handle_ping(tp->handler, in, out);
    } else if (strcmp(msg_name, "add") == 0) {
        free((void *)msg_name);
        return handle_add(tp->handler, in, out);
    } else if (strcmp(msg_name, "calculate") == 0) {
        free((void *)msg_name);
        return handle_calculate(tp->handler, in, out);
    } else if (strcmp(msg_name, "zip") == 0) {
        free((void *)msg_name);
        return handle_zip(tp->handler, in, out);
    }

    free((void *)msg_name);

    /* Unknown method — skip args and return exception */
    if (thrift_protocol_skip(in, T_STRUCT) < 0) return -1;
    if (thrift_protocol_write_message_begin(out, "UNKNOWN", T_EXCEPTION, seqid) < 0) return -1;
    if (thrift_protocol_write_struct_begin(out, "UNKNOWN_result") < 0) return -1;
    if (thrift_protocol_write_field_begin(out, "message", T_STRING, 1) < 0) return -1;
    if (thrift_protocol_write_string(out, "Unknown method") < 0) return -1;
    if (thrift_protocol_write_field_end(out) < 0) return -1;
    if (thrift_protocol_write_field_stop(out) < 0) return -1;
    if (thrift_protocol_write_struct_end(out) < 0) return -1;
    return thrift_protocol_write_message_end(out) < 0 ? -1 : 0;
}

static void tutorial_processor_free(void *self)
{
    free(self);
}

/* ------------------------------------------------------------------ */
/* Cleanup                                                             */
/* ------------------------------------------------------------------ */

static void free_handler(tutorial_handler_t *h)
{
    if (!h) return;
    shared_log_entry_t *e = h->log_head;
    while (e) {
        shared_log_entry_t *next = e->next;
        free(e->value);
        free(e);
        e = next;
    }
    free(h);
}

/* ------------------------------------------------------------------ */
/* Main                                                                */
/* ------------------------------------------------------------------ */

static thrift_server_t *g_server = NULL;

static void sigint_handler(int sig)
{
    (void)sig;
    if (g_server)
        g_server->vtable->stop(g_server);
}

int main(void)
{
    int exit_status = 0;

    tutorial_handler_t *handler = calloc(1, sizeof(*handler));
    if (!handler) { fprintf(stderr, "calloc failed\n"); return 1; }
    handler->log = stdout;
    g_handler = handler;

    tutorial_processor_t *tp = calloc(1, sizeof(*tp));
    if (!tp) { free_handler(handler); return 1; }
    tp->vtable = &tutorial_processor_vtable;
    tp->handler = handler;

    thrift_transport_server_socket_t *srv_sock = NULL;
    if (thrift_transport_server_socket_new("0.0.0.0", 9090, 1024, &srv_sock) != THRIFT_STATUS_OK) {
        fprintf(stderr, "Failed to create server socket\n");
        free_handler(handler);
        return 1;
    }
    thrift_transport_t *server_transport = (thrift_transport_t *)srv_sock;

    thrift_server_t *server = NULL;
    if (thrift_simple_server_new(server_transport, (thrift_processor_t *)tp, &server) != THRIFT_STATUS_OK) {
        fprintf(stderr, "Failed to create server\n");
        thrift_transport_free(server_transport);
        free_handler(handler);
        return 1;
    }

    struct sigaction sa;
    memset(&sa, 0, sizeof(sa));
    sa.sa_handler = sigint_handler;
    sigaction(SIGINT, &sa, NULL);

    printf("Starting the server...\n");
    fflush(stdout);

    g_server = server;
    server->vtable->serve(server);
    puts("done.");

    g_server = NULL;
    thrift_server_free(server);
    thrift_transport_free(server_transport);
    thrift_processor_free((thrift_processor_t *)tp);
    free_handler(handler);

    return exit_status;
}
