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

/**
 * Integration test: c_c11 client/server round-trip.
 *
 * Single binary — two modes via --server:
 *   ./test_c_c11_integration --server [--port PORT]  (server only)
 *   ./test_c_c11_integration [--port PORT]           (fork server, run client tests)
 */

#define _POSIX_C_SOURCE 200809L

#include "thrift/c_c11/thrift.h"
#include "thrift/c_c11/transport/thrift_transport.h"
#include "thrift/c_c11/transport/thrift_transport_socket.h"
#include "thrift/c_c11/transport/thrift_transport_server_socket.h"
#include "thrift/c_c11/transport/thrift_transport_buffered.h"
#include "thrift/c_c11/transport/thrift_transport_memory.h"
#include "thrift/c_c11/protocol/thrift_protocol.h"
#include "thrift/c_c11/protocol/thrift_protocol_binary.h"
#include "thrift/c_c11/processor/thrift_dispatch_processor.h"
#include "thrift/c_c11/server/thrift_simple_server.h"

#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <signal.h>
#include <errno.h>
#include <netinet/tcp.h>
#include <math.h>
#include <inttypes.h>

/* ====================================================================
 * Handler functions
 * ==================================================================== */

static int handler_test_void(thrift_protocol_t *in, thrift_protocol_t *out)
{
    const char *sname = NULL;
    thrift_protocol_read_struct_begin(in, &sname);
    if (sname) free((void *)sname);
    for (;;) {
        t_type_t ft; int16_t fid;
        int r = thrift_protocol_read_field_begin(in, NULL, &ft, &fid);
        if (r < 0) return -1;
        if (ft == T_STOP) break;
        thrift_protocol_skip(in, ft);
        thrift_protocol_read_field_end(in);
    }
    thrift_protocol_read_struct_end(in);
    thrift_protocol_write_struct_begin(out, "testVoid_result");
    thrift_protocol_write_field_stop(out);
    thrift_protocol_write_struct_end(out);
    return 0;
}

static int handler_test_string(thrift_protocol_t *in, thrift_protocol_t *out)
{
    const char *sname = NULL;
    thrift_protocol_read_struct_begin(in, &sname);
    if (sname) free((void *)sname);
    const char *str = NULL;
    for (;;) {
        t_type_t ft; int16_t fid;
        int r = thrift_protocol_read_field_begin(in, NULL, &ft, &fid);
        if (r < 0) return -1;
        if (ft == T_STOP) break;
        if (fid == 1 && ft == T_STRING) {
            thrift_protocol_read_string(in, &str);
        } else {
            thrift_protocol_skip(in, ft);
        }
        thrift_protocol_read_field_end(in);
    }
    thrift_protocol_read_struct_end(in);
    thrift_protocol_write_struct_begin(out, "testString_result");
    if (str) {
        thrift_protocol_write_field_begin(out, NULL, T_STRING, 1);
        thrift_protocol_write_string(out, str);
        thrift_protocol_write_field_end(out);
        free((void *)str);
    }
    thrift_protocol_write_field_stop(out);
    thrift_protocol_write_struct_end(out);
    return 0;
}

static int handler_test_bool(thrift_protocol_t *in, thrift_protocol_t *out)
{
    const char *sname = NULL;
    thrift_protocol_read_struct_begin(in, &sname);
    if (sname) free((void *)sname);
    int8_t val = 0;
    for (;;) {
        t_type_t ft; int16_t fid;
        int r = thrift_protocol_read_field_begin(in, NULL, &ft, &fid);
        if (r < 0) return -1;
        if (ft == T_STOP) break;
        if (fid == 1 && ft == T_BOOL) {
            thrift_protocol_read_bool(in, &val);
        } else {
            thrift_protocol_skip(in, ft);
        }
        thrift_protocol_read_field_end(in);
    }
    thrift_protocol_read_struct_end(in);
    thrift_protocol_write_struct_begin(out, "testBool_result");
    thrift_protocol_write_field_begin(out, NULL, T_BOOL, 1);
    thrift_protocol_write_bool(out, val);
    thrift_protocol_write_field_end(out);
    thrift_protocol_write_field_stop(out);
    thrift_protocol_write_struct_end(out);
    return 0;
}

static int handler_test_byte(thrift_protocol_t *in, thrift_protocol_t *out)
{
    const char *sname = NULL;
    thrift_protocol_read_struct_begin(in, &sname);
    if (sname) free((void *)sname);
    int8_t val = 0;
    for (;;) {
        t_type_t ft; int16_t fid;
        int r = thrift_protocol_read_field_begin(in, NULL, &ft, &fid);
        if (r < 0) return -1;
        if (ft == T_STOP) break;
        if (fid == 1 && ft == T_BYTE) {
            thrift_protocol_read_byte(in, &val);
        } else {
            thrift_protocol_skip(in, ft);
        }
        thrift_protocol_read_field_end(in);
    }
    thrift_protocol_read_struct_end(in);
    thrift_protocol_write_struct_begin(out, "testByte_result");
    thrift_protocol_write_field_begin(out, NULL, T_BYTE, 1);
    thrift_protocol_write_byte(out, val);
    thrift_protocol_write_field_end(out);
    thrift_protocol_write_field_stop(out);
    thrift_protocol_write_struct_end(out);
    return 0;
}

static int handler_test_i32(thrift_protocol_t *in, thrift_protocol_t *out)
{
    const char *sname = NULL;
    thrift_protocol_read_struct_begin(in, &sname);
    if (sname) free((void *)sname);
    int32_t val = 0;
    for (;;) {
        t_type_t ft; int16_t fid;
        int r = thrift_protocol_read_field_begin(in, NULL, &ft, &fid);
        if (r < 0) return -1;
        if (ft == T_STOP) break;
        if (fid == 1 && ft == T_I32) {
            thrift_protocol_read_i32(in, &val);
        } else {
            thrift_protocol_skip(in, ft);
        }
        thrift_protocol_read_field_end(in);
    }
    thrift_protocol_read_struct_end(in);
    thrift_protocol_write_struct_begin(out, "testI32_result");
    thrift_protocol_write_field_begin(out, NULL, T_I32, 1);
    thrift_protocol_write_i32(out, val);
    thrift_protocol_write_field_end(out);
    thrift_protocol_write_field_stop(out);
    thrift_protocol_write_struct_end(out);
    return 0;
}

static int handler_test_i64(thrift_protocol_t *in, thrift_protocol_t *out)
{
    const char *sname = NULL;
    thrift_protocol_read_struct_begin(in, &sname);
    if (sname) free((void *)sname);
    int64_t val = 0;
    for (;;) {
        t_type_t ft; int16_t fid;
        int r = thrift_protocol_read_field_begin(in, NULL, &ft, &fid);
        if (r < 0) return -1;
        if (ft == T_STOP) break;
        if (fid == 1 && ft == T_I64) {
            thrift_protocol_read_i64(in, &val);
        } else {
            thrift_protocol_skip(in, ft);
        }
        thrift_protocol_read_field_end(in);
    }
    thrift_protocol_read_struct_end(in);
    thrift_protocol_write_struct_begin(out, "testI64_result");
    thrift_protocol_write_field_begin(out, NULL, T_I64, 1);
    thrift_protocol_write_i64(out, val);
    thrift_protocol_write_field_end(out);
    thrift_protocol_write_field_stop(out);
    thrift_protocol_write_struct_end(out);
    return 0;
}

static int handler_test_double(thrift_protocol_t *in, thrift_protocol_t *out)
{
    const char *sname = NULL;
    thrift_protocol_read_struct_begin(in, &sname);
    if (sname) free((void *)sname);
    double val = 0;
    for (;;) {
        t_type_t ft; int16_t fid;
        int r = thrift_protocol_read_field_begin(in, NULL, &ft, &fid);
        if (r < 0) return -1;
        if (ft == T_STOP) break;
        if (fid == 1 && ft == T_DOUBLE) {
            thrift_protocol_read_double(in, &val);
        } else {
            thrift_protocol_skip(in, ft);
        }
        thrift_protocol_read_field_end(in);
    }
    thrift_protocol_read_struct_end(in);
    thrift_protocol_write_struct_begin(out, "testDouble_result");
    thrift_protocol_write_field_begin(out, NULL, T_DOUBLE, 1);
    thrift_protocol_write_double(out, val);
    thrift_protocol_write_field_end(out);
    thrift_protocol_write_field_stop(out);
    thrift_protocol_write_struct_end(out);
    return 0;
}

static int handler_test_binary(thrift_protocol_t *in, thrift_protocol_t *out)
{
    const char *sname = NULL;
    thrift_protocol_read_struct_begin(in, &sname);
    if (sname) free((void *)sname);
    int total = 0;
    const uint8_t *buf = NULL;
    for (;;) {
        t_type_t ft; int16_t fid;
        int r = thrift_protocol_read_field_begin(in, NULL, &ft, &fid);
        if (r < 0) return -1;
        if (ft == T_STOP) break;
        if (fid == 1 && ft == T_STRING) {
            total = thrift_protocol_read_binary(in, &buf);
        } else {
            thrift_protocol_skip(in, ft);
        }
        thrift_protocol_read_field_end(in);
    }
    thrift_protocol_read_struct_end(in);
    thrift_protocol_write_struct_begin(out, "testBinary_result");
    if (buf && total > 4) {
        int32_t data_len = total - 4;
        thrift_protocol_write_field_begin(out, NULL, T_STRING, 1);
        thrift_protocol_write_binary(out, buf, (size_t)data_len);
        thrift_protocol_write_field_end(out);
    } else {
        /* Write empty string for zero-length input */
        thrift_protocol_write_field_begin(out, NULL, T_STRING, 1);
        thrift_protocol_write_binary(out, NULL, 0);
        thrift_protocol_write_field_end(out);
    }
    thrift_protocol_write_field_stop(out);
    thrift_protocol_write_struct_end(out);
    return 0;
}

static int handler_test_struct(thrift_protocol_t *in, thrift_protocol_t *out)
{
    const char *sname = NULL;
    thrift_protocol_read_struct_begin(in, &sname);
    if (sname) free((void *)sname);
    const char *s_thing = NULL;
    int8_t byte_thing = 0;
    int32_t i32_thing = 0;
    int64_t i64_thing = 0;
    for (;;) {
        t_type_t ft; int16_t fid;
        int r = thrift_protocol_read_field_begin(in, NULL, &ft, &fid);
        if (r < 0) return -1;
        if (ft == T_STOP) break;
        switch (fid) {
            case 1: if (ft == T_STRING) { thrift_protocol_read_string(in, &s_thing); } else thrift_protocol_skip(in, ft); break;
            case 2: if (ft == T_BYTE)   { thrift_protocol_read_byte(in, &byte_thing); } else thrift_protocol_skip(in, ft); break;
            case 3: if (ft == T_I32)    { thrift_protocol_read_i32(in, &i32_thing); } else thrift_protocol_skip(in, ft); break;
            case 4: if (ft == T_I64)    { thrift_protocol_read_i64(in, &i64_thing); } else thrift_protocol_skip(in, ft); break;
            default: thrift_protocol_skip(in, ft); break;
        }
        thrift_protocol_read_field_end(in);
    }
    thrift_protocol_read_struct_end(in);
    thrift_protocol_write_struct_begin(out, "testStruct_result");
    if (s_thing) {
        thrift_protocol_write_field_begin(out, NULL, T_STRING, 1);
        thrift_protocol_write_string(out, s_thing);
        thrift_protocol_write_field_end(out);
        free((void *)s_thing);
    }
    thrift_protocol_write_field_begin(out, NULL, T_BYTE, 2);
    thrift_protocol_write_byte(out, byte_thing);
    thrift_protocol_write_field_end(out);
    thrift_protocol_write_field_begin(out, NULL, T_I32, 3);
    thrift_protocol_write_i32(out, i32_thing);
    thrift_protocol_write_field_end(out);
    thrift_protocol_write_field_begin(out, NULL, T_I64, 4);
    thrift_protocol_write_i64(out, i64_thing);
    thrift_protocol_write_field_end(out);
    thrift_protocol_write_field_stop(out);
    thrift_protocol_write_struct_end(out);
    return 0;
}

static int handler_test_map(thrift_protocol_t *in, thrift_protocol_t *out)
{
    const char *sname = NULL;
    thrift_protocol_read_struct_begin(in, &sname);
    if (sname) free((void *)sname);
    size_t map_size = 0;
    int in_map = 0;
    for (;;) {
        t_type_t ft; int16_t fid;
        int r = thrift_protocol_read_field_begin(in, NULL, &ft, &fid);
        if (r < 0) return -1;
        if (ft == T_STOP) break;
        if (fid == 1 && ft == T_MAP && !in_map) {
            t_type_t kt, vt;
            thrift_protocol_read_map_begin(in, &kt, &vt, &map_size);
            in_map = 1;
            thrift_protocol_write_field_begin(out, NULL, T_MAP, 1);
            thrift_protocol_write_map_begin(out, kt, vt, map_size);
            for (size_t i = 0; i < map_size; i++) {
                int32_t key = 0, val = 0;
                thrift_protocol_read_i32(in, &key);
                thrift_protocol_read_i32(in, &val);
                thrift_protocol_write_i32(out, key);
                thrift_protocol_write_i32(out, val);
            }
            thrift_protocol_read_map_end(in);
            thrift_protocol_write_map_end(out);
            thrift_protocol_write_field_end(out);
        } else {
            thrift_protocol_skip(in, ft);
        }
        thrift_protocol_read_field_end(in);
    }
    thrift_protocol_read_struct_end(in);
    thrift_protocol_write_struct_begin(out, "testMap_result");
    thrift_protocol_write_field_stop(out);
    thrift_protocol_write_struct_end(out);
    return 0;
}

static int handler_test_string_map(thrift_protocol_t *in, thrift_protocol_t *out)
{
    const char *sname = NULL;
    thrift_protocol_read_struct_begin(in, &sname);
    if (sname) free((void *)sname);
    size_t map_size = 0;
    int in_map = 0;
    for (;;) {
        t_type_t ft; int16_t fid;
        int r = thrift_protocol_read_field_begin(in, NULL, &ft, &fid);
        if (r < 0) return -1;
        if (ft == T_STOP) break;
        if (fid == 1 && ft == T_MAP && !in_map) {
            t_type_t kt, vt;
            thrift_protocol_read_map_begin(in, &kt, &vt, &map_size);
            in_map = 1;
            thrift_protocol_write_field_begin(out, NULL, T_MAP, 1);
            thrift_protocol_write_map_begin(out, kt, vt, map_size);
            for (size_t i = 0; i < map_size; i++) {
                const char *key = NULL, *val = NULL;
                thrift_protocol_read_string(in, &key);
                thrift_protocol_read_string(in, &val);
                thrift_protocol_write_string(out, key);
                free((void *)key);
                thrift_protocol_write_string(out, val);
                free((void *)val);
            }
            thrift_protocol_read_map_end(in);
            thrift_protocol_write_map_end(out);
            thrift_protocol_write_field_end(out);
        } else {
            thrift_protocol_skip(in, ft);
        }
        thrift_protocol_read_field_end(in);
    }
    thrift_protocol_read_struct_end(in);
    thrift_protocol_write_struct_begin(out, "testStringMap_result");
    thrift_protocol_write_field_stop(out);
    thrift_protocol_write_struct_end(out);
    return 0;
}

static int handler_test_set(thrift_protocol_t *in, thrift_protocol_t *out)
{
    const char *sname = NULL;
    thrift_protocol_read_struct_begin(in, &sname);
    if (sname) free((void *)sname);
    size_t set_size = 0;
    for (;;) {
        t_type_t ft; int16_t fid;
        int r = thrift_protocol_read_field_begin(in, NULL, &ft, &fid);
        if (r < 0) return -1;
        if (ft == T_STOP) break;
        if (fid == 1 && ft == T_SET) {
            t_type_t et;
            thrift_protocol_read_set_begin(in, &et, &set_size);
            thrift_protocol_write_field_begin(out, NULL, T_SET, 1);
            thrift_protocol_write_set_begin(out, et, set_size);
            for (size_t i = 0; i < set_size; i++) {
                int32_t val = 0;
                thrift_protocol_read_i32(in, &val);
                thrift_protocol_write_i32(out, val);
            }
            thrift_protocol_read_set_end(in);
            thrift_protocol_write_set_end(out);
            thrift_protocol_write_field_end(out);
        } else {
            thrift_protocol_skip(in, ft);
        }
        thrift_protocol_read_field_end(in);
    }
    thrift_protocol_read_struct_end(in);
    thrift_protocol_write_struct_begin(out, "testSet_result");
    thrift_protocol_write_field_stop(out);
    thrift_protocol_write_struct_end(out);
    return 0;
}

static int handler_test_list(thrift_protocol_t *in, thrift_protocol_t *out)
{
    const char *sname = NULL;
    thrift_protocol_read_struct_begin(in, &sname);
    if (sname) free((void *)sname);
    size_t list_size = 0;
    for (;;) {
        t_type_t ft; int16_t fid;
        int r = thrift_protocol_read_field_begin(in, NULL, &ft, &fid);
        if (r < 0) return -1;
        if (ft == T_STOP) break;
        if (fid == 1 && ft == T_LIST) {
            t_type_t et;
            thrift_protocol_read_list_begin(in, &et, &list_size);
            thrift_protocol_write_field_begin(out, NULL, T_LIST, 1);
            thrift_protocol_write_list_begin(out, et, list_size);
            for (size_t i = 0; i < list_size; i++) {
                int32_t val = 0;
                thrift_protocol_read_i32(in, &val);
                thrift_protocol_write_i32(out, val);
            }
            thrift_protocol_read_list_end(in);
            thrift_protocol_write_list_end(out);
            thrift_protocol_write_field_end(out);
        } else {
            thrift_protocol_skip(in, ft);
        }
        thrift_protocol_read_field_end(in);
    }
    thrift_protocol_read_struct_end(in);
    thrift_protocol_write_struct_begin(out, "testList_result");
    thrift_protocol_write_field_stop(out);
    thrift_protocol_write_struct_end(out);
    return 0;
}

static int handler_test_enum(thrift_protocol_t *in, thrift_protocol_t *out)
{
    const char *sname = NULL;
    thrift_protocol_read_struct_begin(in, &sname);
    if (sname) free((void *)sname);
    int32_t val = 0;
    for (;;) {
        t_type_t ft; int16_t fid;
        int r = thrift_protocol_read_field_begin(in, NULL, &ft, &fid);
        if (r < 0) return -1;
        if (ft == T_STOP) break;
        if (fid == 1 && (ft == T_I32 || ft == T_BYTE)) {
            thrift_protocol_read_i32(in, &val);
        } else {
            thrift_protocol_skip(in, ft);
        }
        thrift_protocol_read_field_end(in);
    }
    thrift_protocol_read_struct_end(in);
    thrift_protocol_write_struct_begin(out, "testEnum_result");
    thrift_protocol_write_field_begin(out, NULL, T_I32, 1);
    thrift_protocol_write_i32(out, val);
    thrift_protocol_write_field_end(out);
    thrift_protocol_write_field_stop(out);
    thrift_protocol_write_struct_end(out);
    return 0;
}

static int handler_test_typedef(thrift_protocol_t *in, thrift_protocol_t *out)
{
    const char *sname = NULL;
    thrift_protocol_read_struct_begin(in, &sname);
    if (sname) free((void *)sname);
    int64_t val = 0;
    for (;;) {
        t_type_t ft; int16_t fid;
        int r = thrift_protocol_read_field_begin(in, NULL, &ft, &fid);
        if (r < 0) return -1;
        if (ft == T_STOP) break;
        if (fid == 1 && ft == T_I64) {
            thrift_protocol_read_i64(in, &val);
        } else {
            thrift_protocol_skip(in, ft);
        }
        thrift_protocol_read_field_end(in);
    }
    thrift_protocol_read_struct_end(in);
    thrift_protocol_write_struct_begin(out, "testTypedef_result");
    thrift_protocol_write_field_begin(out, NULL, T_I64, 1);
    thrift_protocol_write_i64(out, val);
    thrift_protocol_write_field_end(out);
    thrift_protocol_write_field_stop(out);
    thrift_protocol_write_struct_end(out);
    return 0;
}

static int handler_test_multi(thrift_protocol_t *in, thrift_protocol_t *out)
{
    const char *sname = NULL;
    thrift_protocol_read_struct_begin(in, &sname);
    if (sname) free((void *)sname);
    int32_t arg1 = 0, arg2 = 0;
    for (;;) {
        t_type_t ft; int16_t fid;
        int r = thrift_protocol_read_field_begin(in, NULL, &ft, &fid);
        if (r < 0) return -1;
        if (ft == T_STOP) break;
        if (fid == 1 && ft == T_I32) {
            thrift_protocol_read_i32(in, &arg1);
        } else if (fid == 2 && ft == T_I32) {
            thrift_protocol_read_i32(in, &arg2);
        } else {
            thrift_protocol_skip(in, ft);
        }
        thrift_protocol_read_field_end(in);
    }
    thrift_protocol_read_struct_end(in);
    thrift_protocol_write_struct_begin(out, "testMulti_result");
    thrift_protocol_write_field_begin(out, NULL, T_I32, 1);
    thrift_protocol_write_i32(out, arg1);
    thrift_protocol_write_field_end(out);
    thrift_protocol_write_field_stop(out);
    thrift_protocol_write_struct_end(out);
    return 0;
}

static int handler_test_exception(thrift_protocol_t *in, thrift_protocol_t *out)
{
    const char *sname = NULL;
    thrift_protocol_read_struct_begin(in, &sname);
    if (sname) free((void *)sname);
    const char *exception_type = NULL;
    for (;;) {
        t_type_t ft; int16_t fid;
        int r = thrift_protocol_read_field_begin(in, NULL, &ft, &fid);
        if (r < 0) return -1;
        if (ft == T_STOP) break;
        if (fid == 1 && ft == T_STRING) {
            thrift_protocol_read_string(in, &exception_type);
        } else {
            thrift_protocol_skip(in, ft);
        }
        thrift_protocol_read_field_end(in);
    }
    thrift_protocol_read_struct_end(in);

    if (exception_type && strcmp(exception_type, "Xception") == 0) {
        thrift_protocol_write_struct_begin(out, "testException_result");
        thrift_protocol_write_field_begin(out, NULL, T_STRUCT, 1);
        thrift_protocol_write_struct_begin(out, "Xception");
        thrift_protocol_write_field_begin(out, NULL, T_I32, 1);
        thrift_protocol_write_i32(out, 9001);
        thrift_protocol_write_field_end(out);
        thrift_protocol_write_field_begin(out, NULL, T_STRING, 2);
        thrift_protocol_write_string(out, "Xception");
        thrift_protocol_write_field_end(out);
        thrift_protocol_write_field_stop(out);
        thrift_protocol_write_struct_end(out);
        thrift_protocol_write_field_end(out);
        thrift_protocol_write_field_stop(out);
        thrift_protocol_write_struct_end(out);
    } else {
        thrift_protocol_write_struct_begin(out, "testException_result");
        thrift_protocol_write_field_stop(out);
        thrift_protocol_write_struct_end(out);
    }
    if (exception_type) free((void *)exception_type);
    return 0;
}

/* Dispatch table — NULL-terminated */
static const thrift_dispatch_method_t g_methods[] = {
    { "testVoid",          handler_test_void },
    { "testString",        handler_test_string },
    { "testBool",          handler_test_bool },
    { "testByte",          handler_test_byte },
    { "testI32",           handler_test_i32 },
    { "testI64",           handler_test_i64 },
    { "testDouble",        handler_test_double },
    { "testBinary",        handler_test_binary },
    { "testStruct",        handler_test_struct },
    { "testMap",           handler_test_map },
    { "testStringMap",     handler_test_string_map },
    { "testSet",           handler_test_set },
    { "testList",          handler_test_list },
    { "testEnum",          handler_test_enum },
    { "testTypedef",       handler_test_typedef },
    { "testMulti",         handler_test_multi },
    { "testException",     handler_test_exception },
    { NULL, NULL },
};

/* ====================================================================
 * Server
 * ==================================================================== */
static void server_run(int port)
{
    thrift_transport_server_socket_t *server_socket = NULL;
    thrift_status_t st;

    st = thrift_transport_server_socket_new("0.0.0.0", (uint16_t)port, 0, &server_socket);
    if (st != THRIFT_STATUS_OK) {
        fprintf(stderr, "server: thrift_transport_server_socket_new failed\n");
        exit(1);
    }

    thrift_transport_t *server_transport = (thrift_transport_t *)server_socket;
    st = thrift_transport_open(server_transport);
    if (st != THRIFT_STATUS_OK) {
        fprintf(stderr, "server: thrift_transport_open failed\n");
        thrift_transport_server_socket_free(server_transport);
        exit(1);
    }

    size_t method_count = 0;
    while (g_methods[method_count].name) method_count++;

    thrift_processor_t *processor = NULL;
    st = thrift_dispatch_processor_new(g_methods, method_count, &processor);
    if (st != THRIFT_STATUS_OK) {
        fprintf(stderr, "server: thrift_dispatch_processor_new failed\n");
        thrift_transport_close(server_transport);
        thrift_transport_server_socket_free(server_transport);
        exit(1);
    }

    thrift_server_t *thrift_server = NULL;
    st = thrift_simple_server_new(server_transport, processor, &thrift_server);
    if (st != THRIFT_STATUS_OK) {
        fprintf(stderr, "server: thrift_simple_server_new failed\n");
        thrift_dispatch_processor_free(processor);
        thrift_transport_close(server_transport);
        exit(1);
    }

    printf("c_c11 integration server listening on port %d\n", port);
    fflush(stdout);
    thrift_server->vtable->serve(thrift_server);
    printf("c_c11 integration server stopped\n");
}

/* ====================================================================
 * Client helpers
 *
 * Protocol-level request/response builder.
 * The caller can inject args between struct_begin and field_stop.
 * ==================================================================== */

/* Write the request header: message_begin + struct_begin. Returns 0 ok. */
static int client_send_begin(thrift_protocol_t *proto, const char *method_name, int seqid)
{
    int r;
    r = thrift_protocol_write_message_begin(proto, method_name, T_CALL, seqid);
    if (r < 0) return -1;
    r = thrift_protocol_write_struct_begin(proto, "test_args");
    (void)r; /* binary protocol struct begin returns 0 — valid */
    return 0;
}

/* Write the request footer: field_stop + struct_end + message_end + flush. Returns 0 ok. */
static int client_send_end(thrift_protocol_t *proto)
{
    int r;
    r = thrift_protocol_write_field_stop(proto);
    if (r < 0) return -1;
    r = thrift_protocol_write_struct_end(proto);
    if (r < 0) return -1;
    r = thrift_protocol_write_message_end(proto);
    if (r < 0) return -1;
    return thrift_buffered_transport_flush(proto->transport);
}

/* Read and skip a response. Sets *got_exception if T_EXCEPTION. Returns 0 ok. */
static int client_recv_skip(thrift_protocol_t *proto, int *got_exception)
{
    const char *resp_name = NULL;
    t_message_type_t resp_type;
    int32_t resp_seqid;
    int r;

    r = thrift_protocol_read_message_begin(proto, &resp_name, &resp_type, &resp_seqid);
    if (r < 0) { free((void *)resp_name); return -1; }
    if (got_exception) *got_exception = (resp_type == T_EXCEPTION);

    if (resp_type == T_EXCEPTION) {
        const char *exc_name = NULL;
        thrift_protocol_read_struct_begin(proto, &exc_name);
        if (exc_name) free((void *)exc_name);
        for (;;) {
            t_type_t ft = (t_type_t)0; int16_t fid = 0;
            r = thrift_protocol_read_field_begin(proto, NULL, &ft, &fid);
            if (r < 0 || ft == T_STOP) break;
            thrift_protocol_skip(proto, ft);
            thrift_protocol_read_field_end(proto);
        }
        thrift_protocol_read_struct_end(proto);
    } else if (resp_type == T_REPLY) {
        const char *result_name = NULL;
        r = thrift_protocol_read_struct_begin(proto, &result_name);
        if (r < 0) { free((void *)resp_name); return -1; }
        for (;;) {
            t_type_t ft = (t_type_t)0; int16_t fid = 0;
            r = thrift_protocol_read_field_begin(proto, NULL, &ft, &fid);
            if (r < 0) break;
            if (ft == T_STOP) break;
            thrift_protocol_skip(proto, ft);
            thrift_protocol_read_field_end(proto);
        }
        thrift_protocol_read_struct_end(proto);
        free((void *)result_name);
    } else {
        fprintf(stderr, "  unexpected response type: %d\n", (int)resp_type);
        thrift_protocol_read_message_end(proto);
        free((void *)resp_name);
        return -1;
    }
    thrift_protocol_read_message_end(proto);
    free((void *)resp_name);
    return 0;
}

/* Read response, extracting i32 from field 1. Returns 0 ok. */
static int client_recv_i32(thrift_protocol_t *proto, int32_t *success_value, int *got_exception)
{
    const char *resp_name = NULL;
    t_message_type_t resp_type;
    int32_t resp_seqid;
    int r;

    r = thrift_protocol_read_message_begin(proto, &resp_name, &resp_type, &resp_seqid);
    if (r < 0) { free((void *)resp_name); return -1; }
    if (got_exception) *got_exception = (resp_type == T_EXCEPTION);

    if (resp_type == T_EXCEPTION) {
        const char *exc_name = NULL;
        thrift_protocol_read_struct_begin(proto, &exc_name);
        if (exc_name) free((void *)exc_name);
        for (;;) {
            t_type_t ft = (t_type_t)0; int16_t fid = 0;
            r = thrift_protocol_read_field_begin(proto, NULL, &ft, &fid);
            if (r < 0 || ft == T_STOP) break;
            thrift_protocol_skip(proto, ft);
            thrift_protocol_read_field_end(proto);
        }
        thrift_protocol_read_struct_end(proto);
    } else if (resp_type == T_REPLY) {
        const char *result_name = NULL;
        r = thrift_protocol_read_struct_begin(proto, &result_name);
        if (r < 0) { free((void *)resp_name); return -1; }
        for (;;) {
            t_type_t ft = (t_type_t)0; int16_t fid = 0;
            r = thrift_protocol_read_field_begin(proto, NULL, &ft, &fid);
            if (r < 0) break;
            if (ft == T_STOP) break;
            if (fid == 1 && ft == T_I32) {
                thrift_protocol_read_i32(proto, success_value);
            } else {
                thrift_protocol_skip(proto, ft);
            }
            thrift_protocol_read_field_end(proto);
        }
        thrift_protocol_read_struct_end(proto);
        free((void *)result_name);
    } else {
        fprintf(stderr, "  unexpected response type: %d\n", (int)resp_type);
        thrift_protocol_read_message_end(proto);
        free((void *)resp_name);
        return -1;
    }
    thrift_protocol_read_message_end(proto);
    free((void *)resp_name);
    return 0;
}

/* Read response, extracting int8_t (bool) from field 1. Returns 0 ok. */
static int client_recv_bool(thrift_protocol_t *proto, int8_t *success_value, int *got_exception)
{
    const char *resp_name = NULL;
    t_message_type_t resp_type;
    int32_t resp_seqid;
    int r;

    r = thrift_protocol_read_message_begin(proto, &resp_name, &resp_type, &resp_seqid);
    if (r < 0) { free((void *)resp_name); return -1; }
    if (got_exception) *got_exception = (resp_type == T_EXCEPTION);

    if (resp_type == T_EXCEPTION) {
        const char *exc_name = NULL;
        thrift_protocol_read_struct_begin(proto, &exc_name);
        if (exc_name) free((void *)exc_name);
        for (;;) {
            t_type_t ft = (t_type_t)0; int16_t fid = 0;
            r = thrift_protocol_read_field_begin(proto, NULL, &ft, &fid);
            if (r < 0 || ft == T_STOP) break;
            thrift_protocol_skip(proto, ft);
            thrift_protocol_read_field_end(proto);
        }
        thrift_protocol_read_struct_end(proto);
    } else if (resp_type == T_REPLY) {
        const char *result_name = NULL;
        r = thrift_protocol_read_struct_begin(proto, &result_name);
        if (r < 0) { free((void *)resp_name); return -1; }
        for (;;) {
            t_type_t ft = (t_type_t)0; int16_t fid = 0;
            r = thrift_protocol_read_field_begin(proto, NULL, &ft, &fid);
            if (r < 0) break;
            if (ft == T_STOP) break;
            if (fid == 1 && ft == T_BOOL) {
                thrift_protocol_read_bool(proto, success_value);
            } else {
                thrift_protocol_skip(proto, ft);
            }
            thrift_protocol_read_field_end(proto);
        }
        thrift_protocol_read_struct_end(proto);
        free((void *)result_name);
    } else {
        fprintf(stderr, "  unexpected response type: %d\n", (int)resp_type);
        thrift_protocol_read_message_end(proto);
        free((void *)resp_name);
        return -1;
    }
    thrift_protocol_read_message_end(proto);
    free((void *)resp_name);
    return 0;
}

/* Read response, extracting int8_t (byte) from field 1. Returns 0 ok. */
static int client_recv_byte(thrift_protocol_t *proto, int8_t *success_value, int *got_exception)
{
    const char *resp_name = NULL;
    t_message_type_t resp_type;
    int32_t resp_seqid;
    int r;

    r = thrift_protocol_read_message_begin(proto, &resp_name, &resp_type, &resp_seqid);
    if (r < 0) { free((void *)resp_name); return -1; }
    if (got_exception) *got_exception = (resp_type == T_EXCEPTION);

    if (resp_type == T_EXCEPTION) {
        const char *exc_name = NULL;
        thrift_protocol_read_struct_begin(proto, &exc_name);
        if (exc_name) free((void *)exc_name);
        for (;;) {
            t_type_t ft = (t_type_t)0; int16_t fid = 0;
            r = thrift_protocol_read_field_begin(proto, NULL, &ft, &fid);
            if (r < 0 || ft == T_STOP) break;
            thrift_protocol_skip(proto, ft);
            thrift_protocol_read_field_end(proto);
        }
        thrift_protocol_read_struct_end(proto);
    } else if (resp_type == T_REPLY) {
        const char *result_name = NULL;
        r = thrift_protocol_read_struct_begin(proto, &result_name);
        if (r < 0) { free((void *)resp_name); return -1; }
        for (;;) {
            t_type_t ft = (t_type_t)0; int16_t fid = 0;
            r = thrift_protocol_read_field_begin(proto, NULL, &ft, &fid);
            if (r < 0) break;
            if (ft == T_STOP) break;
            if (fid == 1 && ft == T_BYTE) {
                thrift_protocol_read_byte(proto, success_value);
            } else {
                thrift_protocol_skip(proto, ft);
            }
            thrift_protocol_read_field_end(proto);
        }
        thrift_protocol_read_struct_end(proto);
        free((void *)result_name);
    } else {
        fprintf(stderr, "  unexpected response type: %d\n", (int)resp_type);
        thrift_protocol_read_message_end(proto);
        free((void *)resp_name);
        return -1;
    }
    thrift_protocol_read_message_end(proto);
    free((void *)resp_name);
    return 0;
}

/* ====================================================================
 * Client test functions
 * ==================================================================== */

static int client_test_void(thrift_protocol_t *proto, int seqid)
{
    printf("testVoid()");
    fflush(stdout);
    client_send_begin(proto, "testVoid", seqid);
    client_send_end(proto);
    if (client_recv_skip(proto, NULL) < 0) {
        printf(" = FAILED\n"); return 1;
    }
    printf(" = void\n");
    return 0;
}

static int client_test_string(thrift_protocol_t *proto, int seqid)
{
    printf("testString(\"Test\")");
    client_send_begin(proto, "testString", seqid);
    thrift_protocol_write_field_begin(proto, NULL, T_STRING, 1);
    thrift_protocol_write_string(proto, "Test");
    client_send_end(proto);

    /* Read response: extract string from field 1 */
    {
        const char *resp_name = NULL;
        t_message_type_t resp_type;
        int32_t resp_seqid;
        int r = thrift_protocol_read_message_begin(proto, &resp_name, &resp_type, &resp_seqid);
        if (r < 0) { free((void *)resp_name); printf(" = FAILED\n"); return 1; }
        if (resp_type != T_REPLY) { free((void *)resp_name); printf(" = FAILED\n"); return 1; }
        const char *result_name = NULL;
        r = thrift_protocol_read_struct_begin(proto, &result_name);
        if (r < 0) { free((void *)resp_name); free((void *)result_name); printf(" = FAILED\n"); return 1; }
        const char *result_str = NULL;
        int got = 0;
        for (;;) {
            t_type_t ft = (t_type_t)0; int16_t fid = 0;
            r = thrift_protocol_read_field_begin(proto, NULL, &ft, &fid);
            if (r < 0) break;
            if (ft == T_STOP) break;
            if (fid == 1 && ft == T_STRING) {
                thrift_protocol_read_string(proto, &result_str);
                got = 1;
            } else {
                thrift_protocol_skip(proto, ft);
            }
            thrift_protocol_read_field_end(proto);
        }
        thrift_protocol_read_struct_end(proto);
        free((void *)result_name);
        thrift_protocol_read_message_end(proto);
        free((void *)resp_name);
        if (!got || !result_str) { printf(" = FAILED\n"); return 1; }
        printf(" = \"%s\"\n", result_str);
        free((void *)result_str);
        return 0;
    }
}

static int client_test_bool(thrift_protocol_t *proto, int seqid, int8_t val, int8_t expected)
{
    printf("testBool(%s)", val ? "true" : "false");
    int got_exception = 0;
    int8_t sv;
    client_send_begin(proto, "testBool", seqid);
    thrift_protocol_write_field_begin(proto, NULL, T_BOOL, 1);
    thrift_protocol_write_bool(proto, val);
    client_send_end(proto);
    if (client_recv_bool(proto, &sv, &got_exception) < 0) {
        printf(" = FAILED\n"); return 1;
    }
    if (got_exception) { printf(" = EXCEPTION\n"); return 1; }
    printf(" = %s", sv ? "true" : "false");
    if (sv != expected) { printf(" FAIL\n"); return 1; }
    printf("\n");
    return 0;
}

static int client_test_byte(thrift_protocol_t *proto, int seqid, int8_t val, int8_t expected)
{
    printf("testByte(%d)", val);
    int got_exception = 0;
    int8_t sv;
    client_send_begin(proto, "testByte", seqid);
    thrift_protocol_write_field_begin(proto, NULL, T_BYTE, 1);
    thrift_protocol_write_byte(proto, val);
    client_send_end(proto);
    if (client_recv_byte(proto, &sv, &got_exception) < 0) {
        printf(" = FAILED\n"); return 1;
    }
    if (got_exception) { printf(" = EXCEPTION\n"); return 1; }
    printf(" = %d", sv);
    if (sv != expected) { printf(" FAIL\n"); return 1; }
    printf("\n");
    return 0;
}

static int client_test_i32(thrift_protocol_t *proto, int seqid, int32_t val, int32_t expected)
{
    printf("testI32(%d)", val);
    int got_exception = 0;
    int32_t sv;
    client_send_begin(proto, "testI32", seqid);
    thrift_protocol_write_field_begin(proto, NULL, T_I32, 1);
    thrift_protocol_write_i32(proto, val);
    client_send_end(proto);
    if (client_recv_i32(proto, &sv, &got_exception) < 0) {
        printf(" = FAILED\n"); return 1;
    }
    if (got_exception) { printf(" = EXCEPTION\n"); return 1; }
    printf(" = %d", sv);
    if (sv != expected) { printf(" FAIL\n"); return 1; }
    printf("\n");
    return 0;
}

static int client_test_i64(thrift_protocol_t *proto, int seqid, int64_t val, int64_t expected)
{
    printf("testI64(%" PRId64 ")", val);
    int got_exception = 0;
    int64_t sv;
    const char *resp_name = NULL;
    t_message_type_t resp_type;
    int32_t resp_seqid;
    int r;

    client_send_begin(proto, "testI64", seqid);
    thrift_protocol_write_field_begin(proto, NULL, T_I64, 1);
    thrift_protocol_write_i64(proto, val);
    client_send_end(proto);

    r = thrift_protocol_read_message_begin(proto, &resp_name, &resp_type, &resp_seqid);
    if (r < 0) { free((void *)resp_name); printf(" = FAILED\n"); return 1; }
    if (resp_type != T_REPLY) { free((void *)resp_name); printf(" = FAILED\n"); return 1; }
    const char *result_name = NULL;
    r = thrift_protocol_read_struct_begin(proto, &result_name);
    if (r < 0) { free((void *)resp_name); free((void *)result_name); printf(" = FAILED\n"); return 1; }
    sv = 0;
    for (;;) {
        t_type_t ft = (t_type_t)0; int16_t fid = 0;
        r = thrift_protocol_read_field_begin(proto, NULL, &ft, &fid);
        if (r < 0) break;
        if (ft == T_STOP) break;
        if (fid == 1 && ft == T_I64) {
            thrift_protocol_read_i64(proto, &sv);
        } else {
            thrift_protocol_skip(proto, ft);
        }
        thrift_protocol_read_field_end(proto);
    }
    thrift_protocol_read_struct_end(proto);
    free((void *)result_name);
    thrift_protocol_read_message_end(proto);
    free((void *)resp_name);
    printf(" = %" PRId64, sv);
    if (sv != expected) { printf(" FAIL\n"); return 1; }
    printf("\n");
    return 0;
}

static int client_test_double(thrift_protocol_t *proto, int seqid, double val, double expected)
{
    printf("testDouble(%f)", val);
    int got_exception = 0;
    double sv;
    const char *resp_name = NULL;
    t_message_type_t resp_type;
    int32_t resp_seqid;
    int r;

    client_send_begin(proto, "testDouble", seqid);
    thrift_protocol_write_field_begin(proto, NULL, T_DOUBLE, 1);
    thrift_protocol_write_double(proto, val);
    client_send_end(proto);

    r = thrift_protocol_read_message_begin(proto, &resp_name, &resp_type, &resp_seqid);
    if (r < 0) { free((void *)resp_name); printf(" = FAILED\n"); return 1; }
    if (resp_type != T_REPLY) { free((void *)resp_name); printf(" = FAILED\n"); return 1; }
    const char *result_name = NULL;
    r = thrift_protocol_read_struct_begin(proto, &result_name);
    if (r < 0) { free((void *)resp_name); free((void *)result_name); printf(" = FAILED\n"); return 1; }
    sv = 0;
    for (;;) {
        t_type_t ft = (t_type_t)0; int16_t fid = 0;
        r = thrift_protocol_read_field_begin(proto, NULL, &ft, &fid);
        if (r < 0) break;
        if (ft == T_STOP) break;
        if (fid == 1 && ft == T_DOUBLE) {
            thrift_protocol_read_double(proto, &sv);
        } else {
            thrift_protocol_skip(proto, ft);
        }
        thrift_protocol_read_field_end(proto);
    }
    thrift_protocol_read_struct_end(proto);
    free((void *)result_name);
    thrift_protocol_read_message_end(proto);
    free((void *)resp_name);
    printf(" = %f", sv);
    if (fabs(sv - expected) > 0.001) { printf(" FAIL\n"); return 1; }
    printf("\n");
    return 0;
}

static int client_test_binary(thrift_protocol_t *proto, int seqid, const uint8_t *data, int len)
{
    printf("testBinary(%d bytes)", len);
    int got_exception = 0;
    const char *resp_name = NULL;
    t_message_type_t resp_type;
    int32_t resp_seqid;
    int r;

    client_send_begin(proto, "testBinary", seqid);
    thrift_protocol_write_field_begin(proto, NULL, T_STRING, 1);
    thrift_protocol_write_binary(proto, data, (size_t)len);
    client_send_end(proto);

    r = thrift_protocol_read_message_begin(proto, &resp_name, &resp_type, &resp_seqid);
    if (r < 0) { free((void *)resp_name); printf(" = FAILED\n"); return 1; }
    if (resp_type != T_REPLY) { free((void *)resp_name); printf(" = FAILED\n"); return 1; }
    const char *result_name = NULL;
    r = thrift_protocol_read_struct_begin(proto, &result_name);
    if (r < 0) { free((void *)resp_name); free((void *)result_name); printf(" = FAILED\n"); return 1; }
    int got = 0;
    int resp_total = 0;
    const uint8_t *resp_buf = NULL;
    for (;;) {
        t_type_t ft = (t_type_t)0; int16_t fid = 0;
        r = thrift_protocol_read_field_begin(proto, NULL, &ft, &fid);
        if (r < 0) break;
        if (ft == T_STOP) break;
        if (fid == 1 && ft == T_STRING) {
            resp_total = thrift_protocol_read_binary(proto, &resp_buf);
            got = 1;
        } else {
            thrift_protocol_skip(proto, ft);
        }
        thrift_protocol_read_field_end(proto);
    }
    thrift_protocol_read_struct_end(proto);
    free((void *)result_name);
    thrift_protocol_read_message_end(proto);
    free((void *)resp_name);
    if (!got) { printf(" = FAILED (no result)\n"); return 1; }
    int resp_len = (resp_total > 4) ? resp_total - 4 : 0;
    printf(" = %d bytes", resp_len);
    if (resp_len != len) { printf(" FAIL (size mismatch)\n"); return 1; }
    if (len > 0 && memcmp(resp_buf, data, (size_t)len) != 0) { printf(" FAIL (content)\n"); return 1; }
    printf(" OK\n");
    return 0;
}

static int client_test_struct(thrift_protocol_t *proto, int seqid)
{
    printf("testStruct({\"Zero\", 1, -3, -5})");
    int got_exception = 0;
    int32_t sv;

    client_send_begin(proto, "testStruct", seqid);
    thrift_protocol_write_field_begin(proto, NULL, T_STRING, 1);
    thrift_protocol_write_string(proto, "Zero");
    thrift_protocol_write_field_end(proto);
    thrift_protocol_write_field_begin(proto, NULL, T_BYTE, 2);
    thrift_protocol_write_byte(proto, (int8_t)1);
    thrift_protocol_write_field_end(proto);
    thrift_protocol_write_field_begin(proto, NULL, T_I32, 3);
    thrift_protocol_write_i32(proto, -3);
    thrift_protocol_write_field_end(proto);
    thrift_protocol_write_field_begin(proto, NULL, T_I64, 4);
    thrift_protocol_write_i64(proto, (int64_t)-5);
    thrift_protocol_write_field_end(proto);
    client_send_end(proto);

    if (client_recv_skip(proto, &got_exception) < 0) {
        printf(" = FAILED\n"); return 1;
    }
    if (got_exception) { printf(" = EXCEPTION\n"); return 1; }
    printf(" = OK\n");
    return 0;
}

static int client_test_map(thrift_protocol_t *proto, int seqid)
{
    printf("testMap({5 entries})");
    client_send_begin(proto, "testMap", seqid);
    {
        size_t map_size = 5;
        thrift_protocol_write_field_begin(proto, NULL, T_MAP, 1);
        thrift_protocol_write_map_begin(proto, T_I32, T_I32, map_size);
        for (int i = 0; i < 5; i++) {
            thrift_protocol_write_i32(proto, i);
            thrift_protocol_write_i32(proto, i - 10);
        }
        thrift_protocol_write_map_end(proto);
        thrift_protocol_write_field_end(proto);
    }
    client_send_end(proto);

    int got_exception = 0;
    if (client_recv_skip(proto, &got_exception) < 0) {
        printf(" = FAILED\n"); return 1;
    }
    printf(" = OK\n");
    return 0;
}

static int client_test_string_map(thrift_protocol_t *proto, int seqid)
{
    printf("testStringMap({3 entries})");
    client_send_begin(proto, "testStringMap", seqid);
    {
        size_t map_size = 3;
        const char *keys[] = { "a", "b", "some" };
        const char *vals[] = { "2", "blah", "thing" };
        thrift_protocol_write_field_begin(proto, NULL, T_MAP, 1);
        thrift_protocol_write_map_begin(proto, T_STRING, T_STRING, map_size);
        for (size_t i = 0; i < map_size; i++) {
            thrift_protocol_write_string(proto, keys[i]);
            thrift_protocol_write_string(proto, vals[i]);
        }
        thrift_protocol_write_map_end(proto);
        thrift_protocol_write_field_end(proto);
    }
    client_send_end(proto);

    int got_exception = 0;
    if (client_recv_skip(proto, &got_exception) < 0) {
        printf(" = FAILED\n"); return 1;
    }
    printf(" = OK\n");
    return 0;
}

static int client_test_set(thrift_protocol_t *proto, int seqid)
{
    printf("testSet({-2,-1,0,1,2})");
    client_send_begin(proto, "testSet", seqid);
    {
        size_t set_size = 5;
        thrift_protocol_write_field_begin(proto, NULL, T_SET, 1);
        thrift_protocol_write_set_begin(proto, T_I32, set_size);
        for (int i = -2; i < 3; i++) {
            thrift_protocol_write_i32(proto, i);
        }
        thrift_protocol_write_set_end(proto);
        thrift_protocol_write_field_end(proto);
    }
    client_send_end(proto);

    int got_exception = 0;
    int r = client_recv_skip(proto, &got_exception);
    if (r < 0) {
        printf(" = FAILED\n"); return 1;
    }
    if (got_exception) { printf(" = EXCEPTION\n"); return 1; }
    printf(" = OK\n");
    return 0;
}

static int client_test_list(thrift_protocol_t *proto, int seqid)
{
    printf("testList({-2,-1,0,1,2})");
    client_send_begin(proto, "testList", seqid);
    {
        size_t list_size = 5;
        thrift_protocol_write_field_begin(proto, NULL, T_LIST, 1);
        thrift_protocol_write_list_begin(proto, T_I32, list_size);
        for (int i = -2; i < 3; i++) {
            thrift_protocol_write_i32(proto, i);
        }
        thrift_protocol_write_list_end(proto);
        thrift_protocol_write_field_end(proto);
    }
    client_send_end(proto);

    int got_exception = 0;
    if (client_recv_skip(proto, &got_exception) < 0) {
        printf(" = FAILED\n"); return 1;
    }
    printf(" = OK\n");
    return 0;
}

static int client_test_enum(thrift_protocol_t *proto, int seqid, int32_t val, int32_t expected)
{
    printf("testEnum(%d)", val);
    int got_exception = 0;
    int32_t sv;
    client_send_begin(proto, "testEnum", seqid);
    thrift_protocol_write_field_begin(proto, NULL, T_I32, 1);
    thrift_protocol_write_i32(proto, val);
    client_send_end(proto);
    if (client_recv_i32(proto, &sv, &got_exception) < 0) {
        printf(" = FAILED\n"); return 1;
    }
    if (got_exception) { printf(" = EXCEPTION\n"); return 1; }
    printf(" = %d", sv);
    if (sv != expected) { printf(" FAIL\n"); return 1; }
    printf("\n");
    return 0;
}

static int client_test_typedef(thrift_protocol_t *proto, int seqid, int64_t val, int64_t expected)
{
    printf("testTypedef(%" PRId64 ")", val);
    int got_exception = 0;
    int64_t sv;
    const char *resp_name = NULL;
    t_message_type_t resp_type;
    int32_t resp_seqid;
    int r;

    client_send_begin(proto, "testTypedef", seqid);
    thrift_protocol_write_field_begin(proto, NULL, T_I64, 1);
    thrift_protocol_write_i64(proto, val);
    client_send_end(proto);

    r = thrift_protocol_read_message_begin(proto, &resp_name, &resp_type, &resp_seqid);
    if (r < 0) { free((void *)resp_name); printf(" = FAILED\n"); return 1; }
    if (resp_type != T_REPLY) { free((void *)resp_name); printf(" = FAILED\n"); return 1; }
    const char *result_name = NULL;
    r = thrift_protocol_read_struct_begin(proto, &result_name);
    if (r < 0) { free((void *)resp_name); free((void *)result_name); printf(" = FAILED\n"); return 1; }
    sv = 0;
    for (;;) {
        t_type_t ft = (t_type_t)0; int16_t fid = 0;
        r = thrift_protocol_read_field_begin(proto, NULL, &ft, &fid);
        if (r < 0) break;
        if (ft == T_STOP) break;
        if (fid == 1 && ft == T_I64) {
            thrift_protocol_read_i64(proto, &sv);
        } else {
            thrift_protocol_skip(proto, ft);
        }
        thrift_protocol_read_field_end(proto);
    }
    thrift_protocol_read_struct_end(proto);
    free((void *)result_name);
    thrift_protocol_read_message_end(proto);
    free((void *)resp_name);
    printf(" = %" PRId64, sv);
    if (sv != expected) { printf(" FAIL\n"); return 1; }
    printf("\n");
    return 0;
}

static int client_test_multi(thrift_protocol_t *proto, int seqid, int32_t a, int32_t b, int32_t expected)
{
    printf("testMulti(%d, %d)", a, b);
    int got_exception = 0;
    int32_t sv;
    client_send_begin(proto, "testMulti", seqid);
    thrift_protocol_write_field_begin(proto, NULL, T_I32, 1);
    thrift_protocol_write_i32(proto, a);
    thrift_protocol_write_field_end(proto);
    thrift_protocol_write_field_begin(proto, NULL, T_I32, 2);
    thrift_protocol_write_i32(proto, b);
    thrift_protocol_write_field_end(proto);
    client_send_end(proto);
    if (client_recv_i32(proto, &sv, &got_exception) < 0) {
        printf(" = FAILED\n"); return 1;
    }
    if (got_exception) { printf(" = EXCEPTION\n"); return 1; }
    printf(" = %d", sv);
    if (sv != expected) { printf(" FAIL\n"); return 1; }
    printf("\n");
    return 0;
}

static int client_test_exception(thrift_protocol_t *proto, int seqid, const char *type, int expect_exc)
{
    printf("testException(\"%s\")", type);
    int got_exception = 0;
    client_send_begin(proto, "testException", seqid);
    thrift_protocol_write_field_begin(proto, NULL, T_STRING, 1);
    thrift_protocol_write_string(proto, type);
    client_send_end(proto);

    /* We need a custom recv that detects exceptions properly.
     * For the exception handler, the server writes a result struct
     * with field 1 containing an exception struct. So it's not a
     * T_EXCEPTION message but a normal reply with exception data. */
    {
        const char *resp_name = NULL;
        t_message_type_t resp_type;
        int32_t resp_seqid;
        int r = thrift_protocol_read_message_begin(proto, &resp_name, &resp_type, &resp_seqid);
        if (r < 0) { free((void *)resp_name); printf(" = FAILED\n"); free((void *)resp_name); return 1; }

        int got_exc_field = 0;
        if (resp_type == T_EXCEPTION) {
            got_exception = 1;
            const char *exc_name = NULL;
            thrift_protocol_read_struct_begin(proto, &exc_name);
            if (exc_name) free((void *)exc_name);
            for (;;) {
                t_type_t ft = (t_type_t)0; int16_t fid = 0;
                r = thrift_protocol_read_field_begin(proto, NULL, &ft, &fid);
                if (r < 0 || ft == T_STOP) break;
                thrift_protocol_skip(proto, ft);
                thrift_protocol_read_field_end(proto);
            }
            thrift_protocol_read_struct_end(proto);
        } else if (resp_type == T_REPLY) {
            const char *result_name = NULL;
            r = thrift_protocol_read_struct_begin(proto, &result_name);
            if (r < 0) { free((void *)resp_name); free((void *)result_name); printf(" = FAILED\n"); return 1; }
            for (;;) {
                t_type_t ft = (t_type_t)0; int16_t fid = 0;
                r = thrift_protocol_read_field_begin(proto, NULL, &ft, &fid);
                if (r < 0) break;
                if (ft == T_STOP) break;
                /* field 1 = exception struct */
                if (fid == 1 && ft == T_STRUCT) {
                    got_exc_field = 1;
                    const char *exc_name = NULL;
                    thrift_protocol_read_struct_begin(proto, &exc_name);
                    if (exc_name) free((void *)exc_name);
                    for (;;) {
                        t_type_t f2t = (t_type_t)0; int16_t f2fid = 0;
                        int r2 = thrift_protocol_read_field_begin(proto, NULL, &f2t, &f2fid);
                        if (r2 < 0 || f2t == T_STOP) break;
                        thrift_protocol_skip(proto, f2t);
                        thrift_protocol_read_field_end(proto);
                    }
                    thrift_protocol_read_struct_end(proto);
                } else {
                    thrift_protocol_skip(proto, ft);
                }
                thrift_protocol_read_field_end(proto);
            }
            thrift_protocol_read_struct_end(proto);
            free((void *)result_name);
        } else {
            fprintf(stderr, "  unexpected response type: %d\n", (int)resp_type);
        }
        thrift_protocol_read_message_end(proto);
        free((void *)resp_name);

        if (expect_exc) {
            if (!got_exc_field && !got_exception) {
                printf(" = FAILED (expected exception)\n"); return 1;
            }
            printf(" = exception OK\n");
        } else {
            if (got_exc_field || got_exception) {
                printf(" = FAILED (unexpected exception)\n"); return 1;
            }
            printf(" = OK\n");
        }
    }
    return 0;
}

/* ====================================================================
 * Client main — forks server if needed
 * ==================================================================== */
static int run_client_tests(int port)
{
    thrift_socket_t *socket = NULL;
    thrift_transport_t *transport = NULL;
    thrift_protocol_t *protocol = NULL;
    int failures = 0;
    int seqid = 1;

    if (thrift_socket_new("localhost", (uint16_t)port, (thrift_transport_t **)&socket) != THRIFT_STATUS_OK) {
        fprintf(stderr, "client: thrift_socket_new failed\n");
        return 1;
    }

    /* Set receive timeout to detect hangs */
    thrift_socket_set_timeout((thrift_transport_t *)socket, 5000);

    /* Disable Nagle's algorithm for immediate sends */
#if !defined(_WIN32) && !defined(_WIN64)
    {
        int one = 1;
#ifndef IPPROTO_TCP
#define IPPROTO_TCP 6
#endif
        setsockopt(socket->sock_fd, IPPROTO_TCP, TCP_NODELAY, &one, sizeof(one));
    }
#endif

    if (thrift_buffered_transport_new((thrift_transport_t *)socket, &transport) != THRIFT_STATUS_OK) {
        fprintf(stderr, "client: thrift_buffered_transport_new failed\n");
        return 1;
    }

    if (thrift_binary_protocol_new(transport, &protocol) != THRIFT_STATUS_OK) {
        fprintf(stderr, "client: thrift_binary_protocol_new failed\n");
        return 1;
    }

    if (thrift_transport_open((thrift_transport_t *)socket) != THRIFT_STATUS_OK) {
        fprintf(stderr, "client: thrift_transport_open failed\n");
        return 1;
    }

    printf("Connecting to server on port %d\n", port);

    /* Basic types */
    failures += client_test_void(protocol, seqid++);
    failures += client_test_string(protocol, seqid++);
    failures += client_test_bool(protocol, seqid++, 1, 1);
    failures += client_test_bool(protocol, seqid++, 0, 0);
    failures += client_test_byte(protocol, seqid++, 1, 1);
    failures += client_test_byte(protocol, seqid++, -1, -1);
    failures += client_test_i32(protocol, seqid++, -1, -1);
    failures += client_test_i64(protocol, seqid++, (int64_t)-34359738368, (int64_t)-34359738368);
    failures += client_test_double(protocol, seqid++, -5.2098523, -5.2098523);

    /* Flush any remaining buffered writes between phases */
    thrift_buffered_transport_flush(protocol->transport);

    /* Binary */
    failures += client_test_binary(protocol, seqid++, NULL, 0);
    {
        uint8_t data[256];
        for (int i = 0; i < 256; i++) data[i] = (uint8_t)(i - 128);
        failures += client_test_binary(protocol, seqid++, data, 256);
    }

    /* Complex types */
    failures += client_test_struct(protocol, seqid++);
    failures += client_test_map(protocol, seqid++);
    failures += client_test_string_map(protocol, seqid++);
    failures += client_test_set(protocol, seqid++);
    failures += client_test_list(protocol, seqid++);

    /* Enum */
    failures += client_test_enum(protocol, seqid++, 1, 1);
    failures += client_test_enum(protocol, seqid++, 2, 2);
    failures += client_test_enum(protocol, seqid++, 3, 3);
    failures += client_test_enum(protocol, seqid++, 5, 5);
    failures += client_test_enum(protocol, seqid++, 8, 8);

    /* Typedef */
    failures += client_test_typedef(protocol, seqid++, 309858235082523LL, 309858235082523LL);

    /* Multi */
    failures += client_test_multi(protocol, seqid++, 42, 99, 42);

    /* Exception */
    failures += client_test_exception(protocol, seqid++, "Xception", 1);
    failures += client_test_exception(protocol, seqid++, "success", 0);

    printf("\nAll tests done.\n");
    printf("Number of failures: %d\n", failures);

    thrift_protocol_free(protocol);
    thrift_transport_close((thrift_transport_t *)socket);
    return failures;
}


/* ====================================================================
 * Main — parse args, fork server if --server, else run client
 * ==================================================================== */
int main(int argc, char *argv[])
{
    int port = 19876;
    int run_server = 0;
    int run_client = 0;

    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--server") == 0) {
            run_server = 1;
        } else if (strcmp(argv[i], "--client") == 0) {
            run_client = 1;
        } else if (strcmp(argv[i], "--port") == 0 && i + 1 < argc) {
            port = atoi(argv[++i]);
        }
    }

    if (run_server) {
        server_run(port);
        return 0;
    }

    if (run_client) {
        return run_client_tests(port);
    }

    /* Fork server in background */
    pid_t pid = fork();
    if (pid < 0) {
        perror("fork");
        return 1;
    }
    if (pid == 0) {
        /* Child: become process group leader, run server */
        setsid();
        server_run(port);
        exit(0);
    }

    /* Parent: wait for server to start */
    sleep(1);

    int result = run_client_tests(port);

    /* Kill server */
    kill(pid, SIGTERM);
    waitpid(pid, NULL, 0);

    return result;
}
