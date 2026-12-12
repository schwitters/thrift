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

#include "thrift/c_c11/thrift.h"
#include "thrift/c_c11/transport/thrift_transport.h"
#include "thrift/c_c11/transport/thrift_transport_memory.h"
#include "thrift/c_c11/transport/thrift_transport_buffered.h"
#include "thrift/c_c11/protocol/thrift_protocol_binary.h"
#include "thrift/c_c11/processor/thrift_processor.h"
#include "thrift/c_c11/processor/thrift_dispatch_processor.h"

#include <stdlib.h>
#include <string.h>
#include <stdio.h>

static int g_handler_called = 0;
static int g_handler_read_i32 = 0;

static int test_handler(thrift_protocol_t *in, thrift_protocol_t *out)
{
    g_handler_called = 1;

    const char *args_name = NULL;
    thrift_protocol_read_struct_begin(in, &args_name);
    if (args_name) free((void *)args_name);

    for (;;) {
        t_type_t ftype = T_STOP;
        int16_t fid = 0;
        int r = thrift_protocol_read_field_begin(in, NULL, &ftype, &fid);
        if (r < 0)
            return -1;
        if (ftype == T_STOP)
            break;

        if (fid == 1 && ftype == T_I32) {
            int32_t val = 0;
            thrift_protocol_read_i32(in, &val);
            g_handler_read_i32 = (int)val;
        } else {
            thrift_protocol_skip(in, ftype);
        }
        thrift_protocol_read_field_end(in);
    }
    thrift_protocol_read_struct_end(in);

    /* Write result struct (field 0 = success, T_I32) */
    thrift_protocol_write_struct_begin(out, "Echo_result");
    thrift_protocol_write_field_begin(out, NULL, T_I32, 0);
    thrift_protocol_write_i32(out, g_handler_read_i32);
    thrift_protocol_write_field_end(out);
    thrift_protocol_write_field_stop(out);
    thrift_protocol_write_struct_end(out);

    return 0;
}

static int test_dispatch_one_call(const char *method_name, int call_valid)
{
    thrift_dispatch_method_t methods[] = {
        { "Echo", test_handler },
        { NULL, NULL },
    };

    thrift_processor_t *processor = NULL;
    if (thrift_dispatch_processor_new(methods, 1, &processor) != THRIFT_STATUS_OK) {
        fprintf(stderr, "FAIL: create dispatch processor\n");
        return 1;
    }

    /*
     * Create a single memory transport shared by both in and out protocols.
     * We serialize the client message into it via a temp transport,
     * reset the read offset, then feed it to the processor.
     */
    thrift_transport_t *raw = NULL;
    if (thrift_memory_transport_new(&raw) != THRIFT_STATUS_OK) {
        fprintf(stderr, "FAIL: create memory transport\n");
        thrift_dispatch_processor_free(processor);
        return 1;
    }

    /* Serialize the client message directly into `raw` */
    {
        thrift_protocol_t *write_proto = NULL;
        if (thrift_binary_protocol_new(raw, &write_proto) != THRIFT_STATUS_OK) {
            fprintf(stderr, "FAIL: create binary protocol (write)\n");
            thrift_memory_transport_free(raw);
            thrift_dispatch_processor_free(processor);
            return 1;
        }

  int w = thrift_protocol_write_message_begin(write_proto, method_name, T_CALL, 1);

    if (call_valid) {
            thrift_protocol_write_struct_begin(write_proto, "Echo_args");
            thrift_protocol_write_field_begin(write_proto, NULL, T_I32, 1);
            thrift_protocol_write_i32(write_proto, 42);
            thrift_protocol_write_field_end(write_proto);
            thrift_protocol_write_field_stop(write_proto);
            thrift_protocol_write_struct_end(write_proto);
        } else {
            thrift_protocol_write_struct_begin(write_proto, "Unknown_args");
            thrift_protocol_write_field_stop(write_proto);
            thrift_protocol_write_struct_end(write_proto);
        }

        thrift_protocol_free(write_proto);
    }

  /* Reset read offset so the processor can read from the beginning */
    thrift_memory_transport_reset(raw);

    /*
     * Create in/out protocols directly on raw.
     * Both share the same underlying buffer:
     *   - proto_in reads the client message
     *   - proto_out appends the response after it
     * This mirrors how a socket-based server works (same fd for read/write).
     */
    thrift_protocol_t *proto_in = NULL;
    if (thrift_binary_protocol_new(raw, &proto_in) != THRIFT_STATUS_OK) {
        fprintf(stderr, "FAIL: create binary protocol (in)\n");
        thrift_memory_transport_free(raw);
        thrift_dispatch_processor_free(processor);
        return 1;
    }

    thrift_protocol_t *proto_out = NULL;
    if (thrift_binary_protocol_new(raw, &proto_out) != THRIFT_STATUS_OK) {
        fprintf(stderr, "FAIL: create binary protocol (out)\n");
        thrift_binary_protocol_free(proto_in);
        thrift_memory_transport_free(raw);
        thrift_dispatch_processor_free(processor);
        return 1;
    }

    g_handler_called = 0;
    g_handler_read_i32 = 0;
    int r = thrift_processor_process(processor, proto_in, proto_out, NULL);

    if (call_valid && !g_handler_called) {
        fprintf(stderr, "FAIL: handler was not called (r=%d)\n", r);
        thrift_binary_protocol_free(proto_out);
        thrift_binary_protocol_free(proto_in);
        thrift_memory_transport_free(raw);
        thrift_dispatch_processor_free(processor);
        return 1;
    }
    if (!call_valid && g_handler_called) {
        fprintf(stderr, "FAIL: handler should not have been called\n");
        thrift_binary_protocol_free(proto_out);
        thrift_binary_protocol_free(proto_in);
        thrift_memory_transport_free(raw);
        thrift_dispatch_processor_free(processor);
        return 1;
    }

    if (call_valid && g_handler_read_i32 != 42) {
        fprintf(stderr, "FAIL: handler read %d, expected 42\n", g_handler_read_i32);
        thrift_binary_protocol_free(proto_out);
        thrift_binary_protocol_free(proto_in);
        thrift_memory_transport_free(raw);
        thrift_dispatch_processor_free(processor);
        return 1;
    }

    if (r < 0) {
        fprintf(stderr, "FAIL: processor_process returned %d\n", r);
        thrift_binary_protocol_free(proto_out);
        thrift_binary_protocol_free(proto_in);
        thrift_memory_transport_free(raw);
        thrift_dispatch_processor_free(processor);
        return 1;
    }

    fprintf(stdout, "PASS: test_dispatch_processor_%s\n",
            call_valid ? "call" : "unknown_method");

    thrift_binary_protocol_free(proto_out);
    thrift_binary_protocol_free(proto_in);
    thrift_memory_transport_free(raw);
    thrift_dispatch_processor_free(processor);
    return 0;
}

static int test_dispatch_processor_call(void)
{
    return test_dispatch_one_call("Echo", 1);
}

static int test_dispatch_processor_unknown_method(void)
{
    return test_dispatch_one_call("NoSuchMethod", 0);
}

int main(void)
{
    int failures = 0;

    failures += test_dispatch_processor_call();
    failures += test_dispatch_processor_unknown_method();

    if (failures == 0) {
        fprintf(stdout, "\nAll dispatch processor tests passed (2/2)\n");
    } else {
        fprintf(stderr, "\n%d/2 dispatch processor tests failed\n", failures);
    }

    return failures > 0 ? 1 : 0;
}
