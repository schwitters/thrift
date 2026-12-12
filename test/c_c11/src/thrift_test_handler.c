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

/*
 * Handler implementations for ThriftTest and SecondService.
 * Each handler reads the argument struct from the protocol,
 * performs the operation, and writes the result struct.
 */

#define _POSIX_C_SOURCE 200809L
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <inttypes.h>
#include <unistd.h>
#include <math.h>

#include "thrift/c_c11/thrift.h"
#include "thrift/c_c11/protocol/thrift_protocol.h"
#include "ThriftTest.h"
#include "thrift_test_handler.h"

/* ------------------------------------------------------------------ */
/* Helpers                                                              */
/* ------------------------------------------------------------------ */

#define LOG(h, fmt, ...)                                                 \
    do {                                                                 \
        if ((h) && (h)->log)                                             \
            (h)->log((h)->log_ctx, fmt, ##__VA_ARGS__);                  \
    } while (0)

/* Write result struct begin (empty struct with field stop). */
static int write_result_begin(thrift_protocol_t *proto, const char *name)
{
    if (thrift_protocol_write_struct_begin(proto, name) < 0) return -1;
    return 0;
}

static int write_result_end(thrift_protocol_t *proto)
{
    if (thrift_protocol_write_field_stop(proto) < 0) return -1;
    if (thrift_protocol_write_struct_end(proto) < 0) return -1;
    if (thrift_protocol_write_message_end(proto) < 0) return -1;
    return 0;
}

/* ------------------------------------------------------------------ */
/* ThriftTest: testVoid                                                 */
/* ------------------------------------------------------------------ */

int thrift_test_test_void_handler(void *user_data, thrift_protocol_t *proto)
{
    thrift_test_handler_t *h = (thrift_test_handler_t *)user_data;
    const char *name = NULL;
    t_message_type_t mt = T_STOP;
    int32_t seq = 0;
    int16_t fid = 0;
    t_type_t ft = T_STOP;

    if (thrift_protocol_read_message_begin(proto, &name, &mt, &seq) < 0) return -1;
    LOG(h, "testVoid()\n");

    if (thrift_protocol_read_struct_begin(proto, NULL) < 0) return -1;
    while (1) {
        if (thrift_protocol_read_field_begin(proto, NULL, &ft, &fid) < 0) return -1;
        if (ft == T_STOP) break;
        if (thrift_protocol_skip(proto, ft) < 0) return -1;
        if (thrift_protocol_read_field_end(proto) < 0) return -1;
    }
    if (thrift_protocol_read_struct_end(proto) < 0) return -1;
    if (thrift_protocol_read_message_end(proto) < 0) return -1;

    if (thrift_protocol_write_message_begin(proto, "test_void", T_REPLY, seq) < 0) return -1;
    if (write_result_begin(proto, "test_void_result") < 0) return -1;
    if (write_result_end(proto) < 0) return -1;
    return 0;
}

/* ------------------------------------------------------------------ */
/* ThriftTest: testString                                               */
/* ------------------------------------------------------------------ */

int thrift_test_test_string_handler(void *user_data, thrift_protocol_t *proto)
{
    thrift_test_handler_t *h = (thrift_test_handler_t *)user_data;
    const char *name = NULL;
    t_message_type_t mt = T_STOP;
    int32_t seq = 0;
    int16_t fid = 0;
    t_type_t ft = T_STOP;
    const char *thing = NULL;

    if (thrift_protocol_read_message_begin(proto, &name, &mt, &seq) < 0) goto end;
    if (thrift_protocol_read_struct_begin(proto, NULL) < 0) goto end;
    while (1) {
        if (thrift_protocol_read_field_begin(proto, NULL, &ft, &fid) < 0) goto end;
        if (ft == T_STOP) break;
        if (fid == 1 && ft == T_STRING) {
            if (thrift_protocol_read_string(proto, &thing) < 0) goto end;
        } else {
            if (thrift_protocol_skip(proto, ft) < 0) goto end;
        }
        if (thrift_protocol_read_field_end(proto) < 0) goto end;
    }
    if (thrift_protocol_read_struct_end(proto) < 0) goto end;
    if (thrift_protocol_read_message_end(proto) < 0) goto end;

    LOG(h, "testString(\"%s\")\n", thing ? thing : "(null)");

    if (thrift_protocol_write_message_begin(proto, "test_string", T_REPLY, seq) < 0) goto end;
    if (write_result_begin(proto, "test_string_result") < 0) goto end;
    if (thrift_protocol_write_field_begin(proto, "_return", T_STRING, 0) < 0) goto end;
    if (thrift_protocol_write_string(proto, thing ? thing : "") < 0) goto end;
    if (thrift_protocol_write_field_end(proto) < 0) goto end;
    if (write_result_end(proto) < 0) goto end;

end:
    free((char *)thing);
    return 0;
}

/* ------------------------------------------------------------------ */
/* ThriftTest: testBool                                                 */
/* ------------------------------------------------------------------ */

int thrift_test_test_bool_handler(void *user_data, thrift_protocol_t *proto)
{
    thrift_test_handler_t *h = (thrift_test_handler_t *)user_data;
    const char *name = NULL;
    t_message_type_t mt = T_STOP;
    int32_t seq = 0;
    int16_t fid = 0;
    t_type_t ft = T_STOP;
    int8_t thing = 0;

    if (thrift_protocol_read_message_begin(proto, &name, &mt, &seq) < 0) return -1;
    if (thrift_protocol_read_struct_begin(proto, NULL) < 0) return -1;
    while (1) {
        if (thrift_protocol_read_field_begin(proto, NULL, &ft, &fid) < 0) return -1;
        if (ft == T_STOP) break;
        if (fid == 1 && ft == T_BOOL) {
            if (thrift_protocol_read_byte(proto, &thing) < 0) return -1;
        } else {
            if (thrift_protocol_skip(proto, ft) < 0) return -1;
        }
        if (thrift_protocol_read_field_end(proto) < 0) return -1;
    }
    if (thrift_protocol_read_struct_end(proto) < 0) return -1;
    if (thrift_protocol_read_message_end(proto) < 0) return -1;

    LOG(h, "testBool(%s)\n", thing ? "true" : "false");

    if (thrift_protocol_write_message_begin(proto, "test_bool", T_REPLY, seq) < 0) return -1;
    if (write_result_begin(proto, "test_bool_result") < 0) return -1;
    if (thrift_protocol_write_field_begin(proto, "_return", T_BOOL, 0) < 0) return -1;
    if (thrift_protocol_write_byte(proto, thing) < 0) return -1;
    if (thrift_protocol_write_field_end(proto) < 0) return -1;
    if (write_result_end(proto) < 0) return -1;
    return 0;
}

/* ------------------------------------------------------------------ */
/* ThriftTest: testByte                                                 */
/* ------------------------------------------------------------------ */

int thrift_test_test_byte_handler(void *user_data, thrift_protocol_t *proto)
{
    thrift_test_handler_t *h = (thrift_test_handler_t *)user_data;
    const char *name = NULL;
    t_message_type_t mt = T_STOP;
    int32_t seq = 0;
    int16_t fid = 0;
    t_type_t ft = T_STOP;
    int8_t thing = 0;

    if (thrift_protocol_read_message_begin(proto, &name, &mt, &seq) < 0) return -1;
    if (thrift_protocol_read_struct_begin(proto, NULL) < 0) return -1;
    while (1) {
        if (thrift_protocol_read_field_begin(proto, NULL, &ft, &fid) < 0) return -1;
        if (ft == T_STOP) break;
        if (fid == 1 && ft == T_BYTE) {
            if (thrift_protocol_read_byte(proto, &thing) < 0) return -1;
        } else {
            if (thrift_protocol_skip(proto, ft) < 0) return -1;
        }
        if (thrift_protocol_read_field_end(proto) < 0) return -1;
    }
    if (thrift_protocol_read_struct_end(proto) < 0) return -1;
    if (thrift_protocol_read_message_end(proto) < 0) return -1;

    LOG(h, "testByte(%d)\n", (int)thing);

    if (thrift_protocol_write_message_begin(proto, "test_byte", T_REPLY, seq) < 0) return -1;
    if (write_result_begin(proto, "test_byte_result") < 0) return -1;
    if (thrift_protocol_write_field_begin(proto, "_return", T_BYTE, 0) < 0) return -1;
    if (thrift_protocol_write_byte(proto, thing) < 0) return -1;
    if (thrift_protocol_write_field_end(proto) < 0) return -1;
    if (write_result_end(proto) < 0) return -1;
    return 0;
}

/* ------------------------------------------------------------------ */
/* ThriftTest: testI32                                                  */
/* ------------------------------------------------------------------ */

int thrift_test_test_i32_handler(void *user_data, thrift_protocol_t *proto)
{
    thrift_test_handler_t *h = (thrift_test_handler_t *)user_data;
    const char *name = NULL;
    t_message_type_t mt = T_STOP;
    int32_t seq = 0;
    int16_t fid = 0;
    t_type_t ft = T_STOP;
    int32_t thing = 0;

    if (thrift_protocol_read_message_begin(proto, &name, &mt, &seq) < 0) return -1;
    if (thrift_protocol_read_struct_begin(proto, NULL) < 0) return -1;
    while (1) {
        if (thrift_protocol_read_field_begin(proto, NULL, &ft, &fid) < 0) return -1;
        if (ft == T_STOP) break;
        if (fid == 1 && ft == T_I32) {
            if (thrift_protocol_read_i32(proto, &thing) < 0) return -1;
        } else {
            if (thrift_protocol_skip(proto, ft) < 0) return -1;
        }
        if (thrift_protocol_read_field_end(proto) < 0) return -1;
    }
    if (thrift_protocol_read_struct_end(proto) < 0) return -1;
    if (thrift_protocol_read_message_end(proto) < 0) return -1;

    LOG(h, "testI32(%d)\n", thing);

    if (thrift_protocol_write_message_begin(proto, "test_i32", T_REPLY, seq) < 0) return -1;
    if (write_result_begin(proto, "test_i32_result") < 0) return -1;
    if (thrift_protocol_write_field_begin(proto, "_return", T_I32, 0) < 0) return -1;
    if (thrift_protocol_write_i32(proto, thing) < 0) return -1;
    if (thrift_protocol_write_field_end(proto) < 0) return -1;
    if (write_result_end(proto) < 0) return -1;
    return 0;
}

/* ------------------------------------------------------------------ */
/* ThriftTest: testI64                                                  */
/* ------------------------------------------------------------------ */

int thrift_test_test_i64_handler(void *user_data, thrift_protocol_t *proto)
{
    thrift_test_handler_t *h = (thrift_test_handler_t *)user_data;
    const char *name = NULL;
    t_message_type_t mt = T_STOP;
    int32_t seq = 0;
    int16_t fid = 0;
    t_type_t ft = T_STOP;
    int64_t thing = 0;

    if (thrift_protocol_read_message_begin(proto, &name, &mt, &seq) < 0) return -1;
    if (thrift_protocol_read_struct_begin(proto, NULL) < 0) return -1;
    while (1) {
        if (thrift_protocol_read_field_begin(proto, NULL, &ft, &fid) < 0) return -1;
        if (ft == T_STOP) break;
        if (fid == 1 && ft == T_I64) {
            if (thrift_protocol_read_i64(proto, &thing) < 0) return -1;
        } else {
            if (thrift_protocol_skip(proto, ft) < 0) return -1;
        }
        if (thrift_protocol_read_field_end(proto) < 0) return -1;
    }
    if (thrift_protocol_read_struct_end(proto) < 0) return -1;
    if (thrift_protocol_read_message_end(proto) < 0) return -1;

    LOG(h, "testI64(%" PRId64 ")\n", thing);

    if (thrift_protocol_write_message_begin(proto, "test_i64", T_REPLY, seq) < 0) return -1;
    if (write_result_begin(proto, "test_i64_result") < 0) return -1;
    if (thrift_protocol_write_field_begin(proto, "_return", T_I64, 0) < 0) return -1;
    if (thrift_protocol_write_i64(proto, thing) < 0) return -1;
    if (thrift_protocol_write_field_end(proto) < 0) return -1;
    if (write_result_end(proto) < 0) return -1;
    return 0;
}

/* ------------------------------------------------------------------ */
/* ThriftTest: testDouble                                               */
/* ------------------------------------------------------------------ */

int thrift_test_test_double_handler(void *user_data, thrift_protocol_t *proto)
{
    thrift_test_handler_t *h = (thrift_test_handler_t *)user_data;
    const char *name = NULL;
    t_message_type_t mt = T_STOP;
    int32_t seq = 0;
    int16_t fid = 0;
    t_type_t ft = T_STOP;
    double thing = 0.0;

    if (thrift_protocol_read_message_begin(proto, &name, &mt, &seq) < 0) return -1;
    if (thrift_protocol_read_struct_begin(proto, NULL) < 0) return -1;
    while (1) {
        if (thrift_protocol_read_field_begin(proto, NULL, &ft, &fid) < 0) return -1;
        if (ft == T_STOP) break;
        if (fid == 1 && ft == T_DOUBLE) {
            if (thrift_protocol_read_double(proto, &thing) < 0) return -1;
        } else {
            if (thrift_protocol_skip(proto, ft) < 0) return -1;
        }
        if (thrift_protocol_read_field_end(proto) < 0) return -1;
    }
    if (thrift_protocol_read_struct_end(proto) < 0) return -1;
    if (thrift_protocol_read_message_end(proto) < 0) return -1;

    LOG(h, "testDouble(%f)\n", thing);

    if (thrift_protocol_write_message_begin(proto, "test_double", T_REPLY, seq) < 0) return -1;
    if (write_result_begin(proto, "test_double_result") < 0) return -1;
    if (thrift_protocol_write_field_begin(proto, "_return", T_DOUBLE, 0) < 0) return -1;
    if (thrift_protocol_write_double(proto, thing) < 0) return -1;
    if (thrift_protocol_write_field_end(proto) < 0) return -1;
    if (write_result_end(proto) < 0) return -1;
    return 0;
}

/* ------------------------------------------------------------------ */
/* ThriftTest: testBinary                                               */
/* ------------------------------------------------------------------ */

int thrift_test_test_binary_handler(void *user_data, thrift_protocol_t *proto)
{
    thrift_test_handler_t *h = (thrift_test_handler_t *)user_data;
    const char *name = NULL;
    t_message_type_t mt = T_STOP;
    int32_t seq = 0;
    int16_t fid = 0;
    t_type_t ft = T_STOP;
    const char *buf = NULL;

    if (thrift_protocol_read_message_begin(proto, &name, &mt, &seq) < 0) goto end;
    if (thrift_protocol_read_struct_begin(proto, NULL) < 0) goto end;
    while (1) {
        if (thrift_protocol_read_field_begin(proto, NULL, &ft, &fid) < 0) goto end;
        if (ft == T_STOP) break;
        if (fid == 1 && ft == T_STRING) {
            /* Binary fields are transmitted as T_STRING in the wire protocol */
            if (thrift_protocol_read_string(proto, &buf) < 0) goto end;
        } else {
            if (thrift_protocol_skip(proto, ft) < 0) goto end;
        }
        if (thrift_protocol_read_field_end(proto) < 0) goto end;
    }
    if (thrift_protocol_read_struct_end(proto) < 0) goto end;
    if (thrift_protocol_read_message_end(proto) < 0) goto end;

    LOG(h, "testBinary(%zu bytes)\n", buf ? strlen(buf) : 0);

    if (thrift_protocol_write_message_begin(proto, "test_binary", T_REPLY, seq) < 0) goto end;
    if (write_result_begin(proto, "test_binary_result") < 0) goto end;
    if (thrift_protocol_write_field_begin(proto, "_return", T_STRING, 0) < 0) goto end;
    if (buf) {
        if (thrift_protocol_write_string(proto, buf) < 0) goto end;
    } else {
        if (thrift_protocol_write_string(proto, "") < 0) goto end;
    }
    if (thrift_protocol_write_field_end(proto) < 0) goto end;
    if (write_result_end(proto) < 0) goto end;

end:
    free((char *)buf);
    return 0;
}

/* ------------------------------------------------------------------ */
/* ThriftTest: testUuid                                                 */
/* ------------------------------------------------------------------ */

int thrift_test_test_uuid_handler(void *user_data, thrift_protocol_t *proto)
{
    thrift_test_handler_t *h = (thrift_test_handler_t *)user_data;
    const char *name = NULL;
    t_message_type_t mt = T_STOP;
    int32_t seq = 0;
    int16_t fid = 0;
    t_type_t ft = T_STOP;
    const char *uuid_str = NULL;

    if (thrift_protocol_read_message_begin(proto, &name, &mt, &seq) < 0) goto end;
    if (thrift_protocol_read_struct_begin(proto, NULL) < 0) goto end;
    while (1) {
        if (thrift_protocol_read_field_begin(proto, NULL, &ft, &fid) < 0) goto end;
        if (ft == T_STOP) break;
        if (fid == 1 && ft == T_UUID) {
            /* UUID fields are transmitted as strings */
            if (thrift_protocol_read_string(proto, &uuid_str) < 0) goto end;
        } else {
            if (thrift_protocol_skip(proto, ft) < 0) goto end;
        }
        if (thrift_protocol_read_field_end(proto) < 0) goto end;
    }
    if (thrift_protocol_read_struct_end(proto) < 0) goto end;
    if (thrift_protocol_read_message_end(proto) < 0) goto end;

    LOG(h, "testUuid()\n");

    if (thrift_protocol_write_message_begin(proto, "test_uuid", T_REPLY, seq) < 0) goto end;
    if (write_result_begin(proto, "test_uuid_result") < 0) goto end;
    if (thrift_protocol_write_field_begin(proto, "_return", T_UUID, 0) < 0) goto end;
    /* Write back the same UUID string we read */
    if (thrift_protocol_write_string(proto, uuid_str ? uuid_str : "") < 0) goto end;
    if (thrift_protocol_write_field_end(proto) < 0) goto end;
    if (write_result_end(proto) < 0) goto end;

end:
    free((char *)uuid_str);
    return 0;
}

/* ------------------------------------------------------------------ */
/* ThriftTest: testStruct                                               */
/* ------------------------------------------------------------------ */

int thrift_test_test_struct_handler(void *user_data, thrift_protocol_t *proto)
{
    thrift_test_handler_t *h = (thrift_test_handler_t *)user_data;
    const char *name = NULL;
    t_message_type_t mt = T_STOP;
    int32_t seq = 0;
    int16_t fid = 0;
    t_type_t ft = T_STOP;

    xtruct_t *arg = xtruct_alloc();
    if (!arg) return -1;

    if (thrift_protocol_read_message_begin(proto, &name, &mt, &seq) < 0) goto end;
    if (thrift_protocol_read_struct_begin(proto, NULL) < 0) goto end;
    while (1) {
        if (thrift_protocol_read_field_begin(proto, NULL, &ft, &fid) < 0) goto end;
        if (ft == T_STOP) break;
        switch (fid) {
            case 1: {
                const char *tmp = NULL;
                if (thrift_protocol_read_string(proto, &tmp) < 0) goto end;
                arg->string_thing = strdup(tmp);
                break;
            }
            case 2: if (thrift_protocol_read_byte(proto, &arg->byte_thing) < 0) goto end; break;
            case 3: if (thrift_protocol_read_i32(proto, &arg->i32_thing) < 0) goto end; break;
            case 4: if (thrift_protocol_read_i64(proto, &arg->i64_thing) < 0) goto end; break;
            default: if (thrift_protocol_skip(proto, ft) < 0) goto end; break;
        }
        if (thrift_protocol_read_field_end(proto) < 0) goto end;
    }
    if (thrift_protocol_read_struct_end(proto) < 0) goto end;
    if (thrift_protocol_read_message_end(proto) < 0) goto end;

    LOG(h, "testStruct({\"%s\", %d, %d, %" PRId64 "})\n",
        arg->string_thing ? arg->string_thing : "",
        (int)arg->byte_thing, arg->i32_thing, arg->i64_thing);

    xtruct_t *result = xtruct_alloc();
    if (!result) goto end;
    result->string_thing = arg->string_thing ? strdup(arg->string_thing) : NULL;
    result->byte_thing = arg->byte_thing;
    result->i32_thing = arg->i32_thing;
    result->i64_thing = arg->i64_thing;

    if (thrift_protocol_write_message_begin(proto, "test_struct", T_REPLY, seq) < 0) goto end;
    if (write_result_begin(proto, "test_struct_result") < 0) goto end;
    if (thrift_protocol_write_field_begin(proto, "_return", T_STRUCT, 0) < 0) goto end;
    if (xtruct_write(result, proto) < 0) goto end;
    if (thrift_protocol_write_field_end(proto) < 0) goto end;
    if (write_result_end(proto) < 0) goto end;

end:
    free(arg->string_thing);
    xtruct_free(arg);
    return 0;
}

/* ------------------------------------------------------------------ */
/* ThriftTest: testNest                                                 */
/* ------------------------------------------------------------------ */

int thrift_test_test_nest_handler(void *user_data, thrift_protocol_t *proto)
{
    thrift_test_handler_t *h = (thrift_test_handler_t *)user_data;
    const char *name = NULL;
    t_message_type_t mt = T_STOP;
    int32_t seq = 0;
    int16_t fid = 0;
    t_type_t ft = T_STOP;

    xtruct2_t *arg = xtruct2_alloc();
    if (!arg) return -1;

    if (thrift_protocol_read_message_begin(proto, &name, &mt, &seq) < 0) goto end;
    if (thrift_protocol_read_struct_begin(proto, NULL) < 0) goto end;
    while (1) {
        if (thrift_protocol_read_field_begin(proto, NULL, &ft, &fid) < 0) goto end;
        if (ft == T_STOP) break;
        switch (fid) {
            case 1: if (thrift_protocol_read_byte(proto, &arg->byte_thing) < 0) goto end; break;
            case 2: if (thrift_protocol_read_i32(proto, &arg->i32_thing) < 0) goto end; break;
            case 3: {
                xtruct_t *inner = xtruct_alloc();
                if (!inner) goto end;
                if (xtruct_read(inner, proto) < 0) { xtruct_free(inner); goto end; }
                arg->struct_thing = inner;
                break;
            }
            default: if (thrift_protocol_skip(proto, ft) < 0) goto end; break;
        }
        if (thrift_protocol_read_field_end(proto) < 0) goto end;
    }
    if (thrift_protocol_read_struct_end(proto) < 0) goto end;
    if (thrift_protocol_read_message_end(proto) < 0) goto end;

    LOG(h, "testNest(...)\n");

    xtruct2_t *result = xtruct2_alloc();
    if (!result) goto end;
    result->byte_thing = arg->byte_thing;
    result->i32_thing = arg->i32_thing;
    if (arg->struct_thing) {
        result->struct_thing = xtruct_alloc();
        if (!result->struct_thing) goto end;
        result->struct_thing->string_thing = arg->struct_thing->string_thing ? strdup(arg->struct_thing->string_thing) : NULL;
        result->struct_thing->byte_thing = arg->struct_thing->byte_thing;
        result->struct_thing->i32_thing = arg->struct_thing->i32_thing;
        result->struct_thing->i64_thing = arg->struct_thing->i64_thing;
    }

    if (thrift_protocol_write_message_begin(proto, "test_nest", T_REPLY, seq) < 0) goto end;
    if (write_result_begin(proto, "test_nest_result") < 0) goto end;
    if (thrift_protocol_write_field_begin(proto, "_return", T_STRUCT, 0) < 0) goto end;
    if (xtruct2_write(result, proto) < 0) goto end;
    if (thrift_protocol_write_field_end(proto) < 0) goto end;
    if (write_result_end(proto) < 0) goto end;

end:
    xtruct2_free(arg);
    return 0;
}

/* ------------------------------------------------------------------ */
/* ThriftTest: testMap                                                  */
/* ------------------------------------------------------------------ */

int thrift_test_test_map_handler(void *user_data, thrift_protocol_t *proto)
{
    thrift_test_handler_t *h = (thrift_test_handler_t *)user_data;
    const char *name = NULL;
    t_message_type_t mt = T_STOP;
    int32_t seq = 0;
    int16_t fid = 0;
    t_type_t ft = T_STOP;
    size_t map_size = 0;
    t_type_t kt = T_STOP, vt = T_STOP;
    int32_t *keys = NULL;
    int32_t *values = NULL;
    int32_t count = 0, cap = 16;

    if (!(keys = calloc(cap, sizeof(*keys)))) return -1;
    if (!(values = calloc(cap, sizeof(*values)))) { free(keys); return -1; }

    if (thrift_protocol_read_message_begin(proto, &name, &mt, &seq) < 0) goto end;
    if (thrift_protocol_read_struct_begin(proto, NULL) < 0) goto end;
    while (1) {
        if (thrift_protocol_read_field_begin(proto, NULL, &ft, &fid) < 0) goto end;
        if (ft == T_STOP) break;
        if (fid == 1 && ft == T_MAP) {
            if (thrift_protocol_read_map_begin(proto, &kt, &vt, &map_size) < 0) goto end;
            for (size_t i = 0; i < map_size; i++) {
                int32_t k, v;
                if (thrift_protocol_read_i32(proto, &k) < 0) goto end;
                if (thrift_protocol_read_i32(proto, &v) < 0) goto end;
                if (count >= cap) {
                    cap *= 2;
                    keys = realloc(keys, cap * sizeof(*keys));
                    values = realloc(values, cap * sizeof(*values));
                    if (!keys || !values) goto end;
                }
                keys[count] = k;
                values[count++] = v;
            }
            if (thrift_protocol_read_map_end(proto) < 0) goto end;
        } else {
            if (thrift_protocol_skip(proto, ft) < 0) goto end;
        }
        if (thrift_protocol_read_field_end(proto) < 0) goto end;
    }
    if (thrift_protocol_read_struct_end(proto) < 0) goto end;
    if (thrift_protocol_read_message_end(proto) < 0) goto end;

    LOG(h, "testMap({");
    for (int32_t i = 0; i < count; i++) { if (i) LOG(h, ", "); LOG(h, "%d => %d", keys[i], values[i]); }
    LOG(h, "})\n");

    if (thrift_protocol_write_message_begin(proto, "test_map", T_REPLY, seq) < 0) goto end;
    if (write_result_begin(proto, "test_map_result") < 0) goto end;
    if (thrift_protocol_write_field_begin(proto, "_return", T_MAP, 0) < 0) goto end;
    if (thrift_protocol_write_map_begin(proto, T_I32, T_I32, (size_t)count) < 0) goto end;
    for (int32_t i = 0; i < count; i++) {
        if (thrift_protocol_write_i32(proto, keys[i]) < 0) goto end;
        if (thrift_protocol_write_i32(proto, values[i]) < 0) goto end;
    }
    if (thrift_protocol_write_map_end(proto) < 0) goto end;
    if (thrift_protocol_write_field_end(proto) < 0) goto end;
    if (write_result_end(proto) < 0) goto end;

end:
    free(keys);
    free(values);
    return 0;
}

/* ------------------------------------------------------------------ */
/* ThriftTest: testStringMap                                            */
/* ------------------------------------------------------------------ */

int thrift_test_test_string_map_handler(void *user_data, thrift_protocol_t *proto)
{
    thrift_test_handler_t *h = (thrift_test_handler_t *)user_data;
    const char *name = NULL;
    t_message_type_t mt = T_STOP;
    int32_t seq = 0;
    int16_t fid = 0;
    t_type_t ft = T_STOP;
    size_t map_size = 0;
    t_type_t kt = T_STOP, vt = T_STOP;
    char **mkeys = NULL;
    char **mvals = NULL;
    int32_t count = 0, cap = 16;

    if (!(mkeys = calloc(cap, sizeof(*mkeys)))) return -1;
    if (!(mvals = calloc(cap, sizeof(*mvals)))) { free(mkeys); return -1; }

    if (thrift_protocol_read_message_begin(proto, &name, &mt, &seq) < 0) goto end;
    if (thrift_protocol_read_struct_begin(proto, NULL) < 0) goto end;
    while (1) {
        if (thrift_protocol_read_field_begin(proto, NULL, &ft, &fid) < 0) goto end;
        if (ft == T_STOP) break;
        if (fid == 1 && ft == T_MAP) {
            if (thrift_protocol_read_map_begin(proto, &kt, &vt, &map_size) < 0) goto end;
            for (size_t i = 0; i < map_size; i++) {
                const char *k = NULL, *v = NULL;
                if (thrift_protocol_read_string(proto, &k) < 0) goto end;
                if (thrift_protocol_read_string(proto, &v) < 0) goto end;
                if (count >= cap) {
                    cap *= 2;
                    mkeys = realloc(mkeys, cap * sizeof(*mkeys));
                    mvals = realloc(mvals, cap * sizeof(*mvals));
                    if (!mkeys || !mvals) goto end;
                }
                mkeys[count] = strdup(k);
                mvals[count] = strdup(v);
                count++;
            }
            if (thrift_protocol_read_map_end(proto) < 0) goto end;
        } else {
            if (thrift_protocol_skip(proto, ft) < 0) goto end;
        }
        if (thrift_protocol_read_field_end(proto) < 0) goto end;
    }
    if (thrift_protocol_read_struct_end(proto) < 0) goto end;
    if (thrift_protocol_read_message_end(proto) < 0) goto end;

    LOG(h, "testStringMap({");
    for (int32_t i = 0; i < count; i++) { if (i) LOG(h, ", "); LOG(h, "\"%s\" => \"%s\"", mkeys[i], mvals[i]); }
    LOG(h, "})\n");

    if (thrift_protocol_write_message_begin(proto, "test_string_map", T_REPLY, seq) < 0) goto end;
    if (write_result_begin(proto, "test_string_map_result") < 0) goto end;
    if (thrift_protocol_write_field_begin(proto, "_return", T_MAP, 0) < 0) goto end;
    if (thrift_protocol_write_map_begin(proto, T_STRING, T_STRING, (size_t)count) < 0) goto end;
    for (int32_t i = 0; i < count; i++) {
        if (thrift_protocol_write_string(proto, mkeys[i]) < 0) goto end;
        if (thrift_protocol_write_string(proto, mvals[i]) < 0) goto end;
    }
    if (thrift_protocol_write_map_end(proto) < 0) goto end;
    if (thrift_protocol_write_field_end(proto) < 0) goto end;
    if (write_result_end(proto) < 0) goto end;

end:
    for (int32_t i = 0; i < count; i++) { free(mkeys[i]); free(mvals[i]); }
    free(mkeys);
    free(mvals);
    return 0;
}

/* ------------------------------------------------------------------ */
/* ThriftTest: testSet / testList                                       */
/* ------------------------------------------------------------------ */

int thrift_test_test_set_handler(void *user_data, thrift_protocol_t *proto)
{
    thrift_test_handler_t *h = (thrift_test_handler_t *)user_data;
    const char *name = NULL;
    t_message_type_t mt = T_STOP;
    int32_t seq = 0;
    int16_t fid = 0;
    t_type_t ft = T_STOP;
    size_t set_size = 0;
    t_type_t et = T_STOP;
    int32_t *elems = NULL;
    int32_t count = 0, cap = 16;

    if (!(elems = calloc(cap, sizeof(*elems)))) return -1;

    if (thrift_protocol_read_message_begin(proto, &name, &mt, &seq) < 0) goto end;
    if (thrift_protocol_read_struct_begin(proto, NULL) < 0) goto end;
    while (1) {
        if (thrift_protocol_read_field_begin(proto, NULL, &ft, &fid) < 0) goto end;
        if (ft == T_STOP) break;
        if (fid == 1 && ft == T_SET) {
            if (thrift_protocol_read_set_begin(proto, &et, &set_size) < 0) goto end;
            for (size_t i = 0; i < set_size; i++) {
                int32_t v;
                if (thrift_protocol_read_i32(proto, &v) < 0) goto end;
                if (count >= cap) {
                    cap *= 2;
                    elems = realloc(elems, cap * sizeof(*elems));
                    if (!elems) goto end;
                }
                elems[count++] = v;
            }
            if (thrift_protocol_read_set_end(proto) < 0) goto end;
        } else {
            if (thrift_protocol_skip(proto, ft) < 0) goto end;
        }
        if (thrift_protocol_read_field_end(proto) < 0) goto end;
    }
    if (thrift_protocol_read_struct_end(proto) < 0) goto end;
    if (thrift_protocol_read_message_end(proto) < 0) goto end;

    LOG(h, "testSet({");
    for (int32_t i = 0; i < count; i++) { if (i) LOG(h, ", "); LOG(h, "%d", elems[i]); }
    LOG(h, "})\n");

    if (thrift_protocol_write_message_begin(proto, "test_set", T_REPLY, seq) < 0) goto end;
    if (write_result_begin(proto, "test_set_result") < 0) goto end;
    if (thrift_protocol_write_field_begin(proto, "_return", T_SET, 0) < 0) goto end;
    if (thrift_protocol_write_set_begin(proto, T_I32, (size_t)count) < 0) goto end;
    for (int32_t i = 0; i < count; i++) {
        if (thrift_protocol_write_i32(proto, elems[i]) < 0) goto end;
    }
    if (thrift_protocol_write_set_end(proto) < 0) goto end;
    if (thrift_protocol_write_field_end(proto) < 0) goto end;
    if (write_result_end(proto) < 0) goto end;

end:
    free(elems);
    return 0;
}

int thrift_test_test_list_handler(void *user_data, thrift_protocol_t *proto)
{
    thrift_test_handler_t *h = (thrift_test_handler_t *)user_data;
    const char *name = NULL;
    t_message_type_t mt = T_STOP;
    int32_t seq = 0;
    int16_t fid = 0;
    t_type_t ft = T_STOP;
    size_t list_size = 0;
    t_type_t et = T_STOP;
    int32_t *elems = NULL;
    int32_t count = 0, cap = 16;

    if (!(elems = calloc(cap, sizeof(*elems)))) return -1;

    if (thrift_protocol_read_message_begin(proto, &name, &mt, &seq) < 0) goto end;
    if (thrift_protocol_read_struct_begin(proto, NULL) < 0) goto end;
    while (1) {
        if (thrift_protocol_read_field_begin(proto, NULL, &ft, &fid) < 0) goto end;
        if (ft == T_STOP) break;
        if (fid == 1 && ft == T_LIST) {
            if (thrift_protocol_read_list_begin(proto, &et, &list_size) < 0) goto end;
            for (size_t i = 0; i < list_size; i++) {
                int32_t v;
                if (thrift_protocol_read_i32(proto, &v) < 0) goto end;
                if (count >= cap) {
                    cap *= 2;
                    elems = realloc(elems, cap * sizeof(*elems));
                    if (!elems) goto end;
                }
                elems[count++] = v;
            }
            if (thrift_protocol_read_list_end(proto) < 0) goto end;
        } else {
            if (thrift_protocol_skip(proto, ft) < 0) goto end;
        }
        if (thrift_protocol_read_field_end(proto) < 0) goto end;
    }
    if (thrift_protocol_read_struct_end(proto) < 0) goto end;
    if (thrift_protocol_read_message_end(proto) < 0) goto end;

    LOG(h, "testList({");
    for (int32_t i = 0; i < count; i++) { if (i) LOG(h, ", "); LOG(h, "%d", elems[i]); }
    LOG(h, "})\n");

    if (thrift_protocol_write_message_begin(proto, "test_list", T_REPLY, seq) < 0) goto end;
    if (write_result_begin(proto, "test_list_result") < 0) goto end;
    if (thrift_protocol_write_field_begin(proto, "_return", T_LIST, 0) < 0) goto end;
    if (thrift_protocol_write_list_begin(proto, T_I32, (size_t)count) < 0) goto end;
    for (int32_t i = 0; i < count; i++) {
        if (thrift_protocol_write_i32(proto, elems[i]) < 0) goto end;
    }
    if (thrift_protocol_write_list_end(proto) < 0) goto end;
    if (thrift_protocol_write_field_end(proto) < 0) goto end;
    if (write_result_end(proto) < 0) goto end;

end:
    free(elems);
    return 0;
}

/* ------------------------------------------------------------------ */
/* ThriftTest: testEnum / testTypedef                                   */
/* ------------------------------------------------------------------ */

int thrift_test_test_enum_handler(void *user_data, thrift_protocol_t *proto)
{
    thrift_test_handler_t *h = (thrift_test_handler_t *)user_data;
    const char *name = NULL;
    t_message_type_t mt = T_STOP;
    int32_t seq = 0;
    int16_t fid = 0;
    t_type_t ft = T_STOP;
    int32_t thing = 0;

    if (thrift_protocol_read_message_begin(proto, &name, &mt, &seq) < 0) return -1;
    if (thrift_protocol_read_struct_begin(proto, NULL) < 0) return -1;
    while (1) {
        if (thrift_protocol_read_field_begin(proto, NULL, &ft, &fid) < 0) return -1;
        if (ft == T_STOP) break;
        if (fid == 1) { if (thrift_protocol_read_i32(proto, &thing) < 0) return -1; }
        else { if (thrift_protocol_skip(proto, ft) < 0) return -1; }
        if (thrift_protocol_read_field_end(proto) < 0) return -1;
    }
    if (thrift_protocol_read_struct_end(proto) < 0) return -1;
    if (thrift_protocol_read_message_end(proto) < 0) return -1;

    LOG(h, "testEnum(%d)\n", thing);

    if (thrift_protocol_write_message_begin(proto, "test_enum", T_REPLY, seq) < 0) return -1;
    if (write_result_begin(proto, "test_enum_result") < 0) return -1;
    if (thrift_protocol_write_field_begin(proto, "_return", T_I32, 0) < 0) return -1;
    if (thrift_protocol_write_i32(proto, thing) < 0) return -1;
    if (thrift_protocol_write_field_end(proto) < 0) return -1;
    if (write_result_end(proto) < 0) return -1;
    return 0;
}

int thrift_test_test_typedef_handler(void *user_data, thrift_protocol_t *proto)
{
    thrift_test_handler_t *h = (thrift_test_handler_t *)user_data;
    const char *name = NULL;
    t_message_type_t mt = T_STOP;
    int32_t seq = 0;
    int16_t fid = 0;
    t_type_t ft = T_STOP;
    int64_t thing = 0;

    if (thrift_protocol_read_message_begin(proto, &name, &mt, &seq) < 0) return -1;
    if (thrift_protocol_read_struct_begin(proto, NULL) < 0) return -1;
    while (1) {
        if (thrift_protocol_read_field_begin(proto, NULL, &ft, &fid) < 0) return -1;
        if (ft == T_STOP) break;
        if (fid == 1) { if (thrift_protocol_read_i64(proto, &thing) < 0) return -1; }
        else { if (thrift_protocol_skip(proto, ft) < 0) return -1; }
        if (thrift_protocol_read_field_end(proto) < 0) return -1;
    }
    if (thrift_protocol_read_struct_end(proto) < 0) return -1;
    if (thrift_protocol_read_message_end(proto) < 0) return -1;

    LOG(h, "testTypedef(%" PRId64 ")\n", thing);

    if (thrift_protocol_write_message_begin(proto, "test_typedef", T_REPLY, seq) < 0) return -1;
    if (write_result_begin(proto, "test_typedef_result") < 0) return -1;
    if (thrift_protocol_write_field_begin(proto, "_return", T_I64, 0) < 0) return -1;
    if (thrift_protocol_write_i64(proto, thing) < 0) return -1;
    if (thrift_protocol_write_field_end(proto) < 0) return -1;
    if (write_result_end(proto) < 0) return -1;
    return 0;
}

/* ------------------------------------------------------------------ */
/* ThriftTest: testMapMap                                               */
/* ------------------------------------------------------------------ */

int thrift_test_test_map_map_handler(void *user_data, thrift_protocol_t *proto)
{
    thrift_test_handler_t *h = (thrift_test_handler_t *)user_data;
    const char *name = NULL;
    t_message_type_t mt = T_STOP;
    int32_t seq = 0;
    int16_t fid = 0;
    t_type_t ft = T_STOP;
    int32_t hello = 0;

    if (thrift_protocol_read_message_begin(proto, &name, &mt, &seq) < 0) return -1;
    if (thrift_protocol_read_struct_begin(proto, NULL) < 0) return -1;
    while (1) {
        if (thrift_protocol_read_field_begin(proto, NULL, &ft, &fid) < 0) return -1;
        if (ft == T_STOP) break;
        if (fid == 1) { if (thrift_protocol_read_i32(proto, &hello) < 0) return -1; }
        else { if (thrift_protocol_skip(proto, ft) < 0) return -1; }
        if (thrift_protocol_read_field_end(proto) < 0) return -1;
    }
    if (thrift_protocol_read_struct_end(proto) < 0) return -1;
    if (thrift_protocol_read_message_end(proto) < 0) return -1;

    LOG(h, "testMapMap(%d)\n", hello);

    /* {4: {1:1,2:2,3:3,4:4}, -4: {-4:-4,-3:-3,-2:-2,-1:-1}} */
    if (thrift_protocol_write_message_begin(proto, "test_map_map", T_REPLY, seq) < 0) return -1;
    if (write_result_begin(proto, "test_map_map_result") < 0) return -1;
    if (thrift_protocol_write_field_begin(proto, "_return", T_MAP, 0) < 0) return -1;
    if (thrift_protocol_write_map_begin(proto, T_I32, T_MAP, 2) < 0) return -1;

    /* Outer key 4, inner map {1:1, 2:2, 3:3, 4:4} */
    if (thrift_protocol_write_i32(proto, 4) < 0) return -1;
    if (thrift_protocol_write_map_begin(proto, T_I32, T_I32, 4) < 0) return -1;
    for (int32_t i = 1; i <= 4; i++) {
        if (thrift_protocol_write_i32(proto, i) < 0) return -1;
        if (thrift_protocol_write_i32(proto, i) < 0) return -1;
    }
    if (thrift_protocol_write_map_end(proto) < 0) return -1;

    /* Outer key -4, inner map {-4:-4, -3:-3, -2:-2, -1:-1} */
    if (thrift_protocol_write_i32(proto, -4) < 0) return -1;
    if (thrift_protocol_write_map_begin(proto, T_I32, T_I32, 4) < 0) return -1;
    for (int32_t i = 4; i >= 1; i--) {
        if (thrift_protocol_write_i32(proto, -i) < 0) return -1;
        if (thrift_protocol_write_i32(proto, -i) < 0) return -1;
    }
    if (thrift_protocol_write_map_end(proto) < 0) return -1;

    if (thrift_protocol_write_map_end(proto) < 0) return -1;
    if (thrift_protocol_write_field_end(proto) < 0) return -1;
    if (write_result_end(proto) < 0) return -1;
    return 0;
}

/* ------------------------------------------------------------------ */
/* ThriftTest: testInsanity                                             */
/* ------------------------------------------------------------------ */

int thrift_test_test_insanity_handler(void *user_data, thrift_protocol_t *proto)
{
    thrift_test_handler_t *h = (thrift_test_handler_t *)user_data;
    const char *name = NULL;
    t_message_type_t mt = T_STOP;
    int32_t seq = 0;
    int16_t fid = 0;
    t_type_t ft = T_STOP;

    LOG(h, "testInsanity()\n");

    if (thrift_protocol_read_message_begin(proto, &name, &mt, &seq) < 0) goto end;
    if (thrift_protocol_read_struct_begin(proto, NULL) < 0) goto end;

    insanity_t *arg = NULL;
    while (1) {
        if (thrift_protocol_read_field_begin(proto, NULL, &ft, &fid) < 0) goto end;
        if (ft == T_STOP) break;
        if (fid == 1 && ft == T_STRUCT) {
            arg = insanity_alloc();
            if (!arg) goto end;
            if (insanity_read(arg, proto) < 0) { insanity_free(arg); arg = NULL; goto end; }
        } else {
            if (thrift_protocol_skip(proto, ft) < 0) goto end;
        }
        if (thrift_protocol_read_field_end(proto) < 0) goto end;
    }
    if (thrift_protocol_read_struct_end(proto) < 0) goto end;
    if (thrift_protocol_read_message_end(proto) < 0) goto end;

    /* Return: map<user_id, map<numberz, insanity>>
     *   {1: {2: arg, 3: arg}, 2: {6: empty_insanity}}
     */
    if (thrift_protocol_write_message_begin(proto, "test_insanity", T_REPLY, seq) < 0) goto end;
    if (write_result_begin(proto, "test_insanity_result") < 0) goto end;
    if (thrift_protocol_write_field_begin(proto, "_return", T_MAP, 0) < 0) goto end;

    /* Outer map: key=int64, value=insanity_t struct */
    if (thrift_protocol_write_map_begin(proto, T_I64, T_STRUCT, 2) < 0) goto end;

    /* Entry 1: user_id=1, value = map<numberz, insanity> with {2: arg, 3: arg} */
    if (thrift_protocol_write_i64(proto, (int64_t)1) < 0) goto end;
    if (write_result_begin(proto, NULL) < 0) goto end;
    if (thrift_protocol_write_field_begin(proto, "userMap", T_MAP, 0) < 0) goto end;
    if (thrift_protocol_write_map_begin(proto, T_I32, T_I64, 2) < 0) goto end;
    if (thrift_protocol_write_i32(proto, 2) < 0) goto end;
    if (thrift_protocol_write_i64(proto, (int64_t)1) < 0) goto end;
    if (thrift_protocol_write_i32(proto, 3) < 0) goto end;
    if (thrift_protocol_write_i64(proto, (int64_t)1) < 0) goto end;
    if (thrift_protocol_write_map_end(proto) < 0) goto end;
    if (thrift_protocol_write_field_begin(proto, "xtructs", T_LIST, 0) < 0) goto end;
    if (thrift_protocol_write_list_begin(proto, T_STRUCT, 0) < 0) goto end;
    if (thrift_protocol_write_list_end(proto) < 0) goto end;
    if (thrift_protocol_write_field_stop(proto) < 0) goto end;

    /* Entry 2: user_id=2, value = empty_insanity */
    if (thrift_protocol_write_i64(proto, (int64_t)2) < 0) goto end;
    if (write_result_begin(proto, NULL) < 0) goto end;
    if (thrift_protocol_write_field_begin(proto, "userMap", T_MAP, 0) < 0) goto end;
    if (thrift_protocol_write_map_begin(proto, T_I32, T_I64, 0) < 0) goto end;
    if (thrift_protocol_write_map_end(proto) < 0) goto end;
    if (thrift_protocol_write_field_begin(proto, "xtructs", T_LIST, 0) < 0) goto end;
    if (thrift_protocol_write_list_begin(proto, T_STRUCT, 0) < 0) goto end;
    if (thrift_protocol_write_list_end(proto) < 0) goto end;
    if (thrift_protocol_write_field_stop(proto) < 0) goto end;

    if (thrift_protocol_write_map_end(proto) < 0) goto end;
    if (thrift_protocol_write_field_end(proto) < 0) goto end;
    if (write_result_end(proto) < 0) goto end;

end:
    if (arg) insanity_free(arg);
    return 0;
}

/* ------------------------------------------------------------------ */
/* ThriftTest: testMulti                                                */
/* ------------------------------------------------------------------ */

int thrift_test_test_multi_handler(void *user_data, thrift_protocol_t *proto)
{
    thrift_test_handler_t *h = (thrift_test_handler_t *)user_data;
    const char *name = NULL;
    t_message_type_t mt = T_STOP;
    int32_t seq = 0;
    int16_t fid = 0;
    t_type_t ft = T_STOP;
    int8_t arg0 = 0;
    int32_t arg1 = 0;
    int64_t arg2 = 0;

    LOG(h, "testMulti()\n");

    if (thrift_protocol_read_message_begin(proto, &name, &mt, &seq) < 0) goto end;
    if (thrift_protocol_read_struct_begin(proto, NULL) < 0) goto end;
    while (1) {
        if (thrift_protocol_read_field_begin(proto, NULL, &ft, &fid) < 0) goto end;
        if (ft == T_STOP) break;
        switch (fid) {
            case 1: if (thrift_protocol_read_byte(proto, &arg0) < 0) goto end; break;
            case 2: if (thrift_protocol_read_i32(proto, &arg1) < 0) goto end; break;
            case 3: if (thrift_protocol_read_i64(proto, &arg2) < 0) goto end; break;
            default: if (thrift_protocol_skip(proto, ft) < 0) goto end; break;
        }
        if (thrift_protocol_read_field_end(proto) < 0) goto end;
    }
    if (thrift_protocol_read_struct_end(proto) < 0) goto end;
    if (thrift_protocol_read_message_end(proto) < 0) goto end;

    /* Return xtruct{string_thing="Hello2", byte_thing=arg0, i32_thing=arg1, i64_thing=arg2} */
    if (thrift_protocol_write_message_begin(proto, "test_multi", T_REPLY, seq) < 0) goto end;
    if (write_result_begin(proto, "test_multi_result") < 0) goto end;
    if (thrift_protocol_write_field_begin(proto, "_return", T_STRUCT, 0) < 0) goto end;
    /* Write xtruct manually */
    if (thrift_protocol_write_struct_begin(proto, "xtruct") < 0) goto end;
    if (thrift_protocol_write_field_begin(proto, "string_thing", T_STRING, 0) < 0) goto end;
    if (thrift_protocol_write_string(proto, "Hello2") < 0) goto end;
    if (thrift_protocol_write_field_end(proto) < 0) goto end;
    if (thrift_protocol_write_field_begin(proto, "byte_thing", T_BYTE, 0) < 0) goto end;
    if (thrift_protocol_write_byte(proto, arg0) < 0) goto end;
    if (thrift_protocol_write_field_end(proto) < 0) goto end;
    if (thrift_protocol_write_field_begin(proto, "i32_thing", T_I32, 0) < 0) goto end;
    if (thrift_protocol_write_i32(proto, arg1) < 0) goto end;
    if (thrift_protocol_write_field_end(proto) < 0) goto end;
    if (thrift_protocol_write_field_begin(proto, "i64_thing", T_I64, 0) < 0) goto end;
    if (thrift_protocol_write_i64(proto, arg2) < 0) goto end;
    if (thrift_protocol_write_field_end(proto) < 0) goto end;
    if (thrift_protocol_write_field_stop(proto) < 0) goto end;
    if (thrift_protocol_write_struct_end(proto) < 0) goto end;
    if (thrift_protocol_write_field_end(proto) < 0) goto end;
    if (thrift_protocol_write_field_stop(proto) < 0) goto end;
    if (thrift_protocol_write_struct_end(proto) < 0) goto end;
    if (thrift_protocol_write_message_end(proto) < 0) goto end;
    return 0;

end:
    return -1;
}

/* ------------------------------------------------------------------ */
/* ThriftTest: testException                                            */
/* ------------------------------------------------------------------ */

int thrift_test_test_exception_handler(void *user_data, thrift_protocol_t *proto)
{
    thrift_test_handler_t *h = (thrift_test_handler_t *)user_data;
    const char *name = NULL;
    t_message_type_t mt = T_STOP;
    int32_t seq = 0;
    int16_t fid = 0;
    t_type_t ft = T_STOP;
    const char *arg = NULL;

    LOG(h, "testException()\n");

    if (thrift_protocol_read_message_begin(proto, &name, &mt, &seq) < 0) goto end;
    if (thrift_protocol_read_struct_begin(proto, NULL) < 0) goto end;
    while (1) {
        if (thrift_protocol_read_field_begin(proto, NULL, &ft, &fid) < 0) goto end;
        if (ft == T_STOP) break;
        if (fid == 1 && ft == T_STRING) {
            if (thrift_protocol_read_string(proto, &arg) < 0) goto end;
        } else {
            if (thrift_protocol_skip(proto, ft) < 0) goto end;
        }
        if (thrift_protocol_read_field_end(proto) < 0) goto end;
    }
    if (thrift_protocol_read_struct_end(proto) < 0) goto end;
    if (thrift_protocol_read_message_end(proto) < 0) goto end;

    if (arg && strncmp(arg, "Xception", 8) == 0) {
        LOG(h, "  -> throwing Xception: %s\n", arg);
        /* Write exception: Xception(1001, arg) */
        if (thrift_protocol_write_message_begin(proto, "test_exception", T_EXCEPTION, seq) < 0) goto end;
        if (thrift_protocol_write_struct_begin(proto, "xception") < 0) goto end;
        if (thrift_protocol_write_field_begin(proto, "errorCode", T_I32, 0) < 0) goto end;
        if (thrift_protocol_write_i32(proto, 1001) < 0) goto end;
        if (thrift_protocol_write_field_end(proto) < 0) goto end;
        if (thrift_protocol_write_field_begin(proto, "message", T_STRING, 0) < 0) goto end;
        if (thrift_protocol_write_string(proto, arg) < 0) goto end;
        if (thrift_protocol_write_field_end(proto) < 0) goto end;
        if (thrift_protocol_write_field_stop(proto) < 0) goto end;
        if (thrift_protocol_write_struct_end(proto) < 0) goto end;
        if (thrift_protocol_write_message_end(proto) < 0) goto end;
    } else if (arg && strncmp(arg, "TException", 10) == 0) {
        LOG(h, "  -> throwing TException\n");
        /* Write TException */
        if (thrift_protocol_write_message_begin(proto, "test_exception", T_EXCEPTION, seq) < 0) goto end;
        if (thrift_protocol_write_struct_begin(proto, "TException") < 0) goto end;
        if (thrift_protocol_write_field_begin(proto, "message", T_STRING, 0) < 0) goto end;
        if (thrift_protocol_write_string(proto, "Default TException.") < 0) goto end;
        if (thrift_protocol_write_field_end(proto) < 0) goto end;
        if (thrift_protocol_write_field_stop(proto) < 0) goto end;
        if (thrift_protocol_write_struct_end(proto) < 0) goto end;
        if (thrift_protocol_write_message_end(proto) < 0) goto end;
    } else {
        LOG(h, "  -> success\n");
        if (thrift_protocol_write_message_begin(proto, "test_exception", T_REPLY, seq) < 0) goto end;
        if (write_result_begin(proto, "test_exception_result") < 0) goto end;
        if (write_result_end(proto) < 0) goto end;
    }

end:
    free((char *)arg);
    return 0;
}

/* ------------------------------------------------------------------ */
/* ThriftTest: testMultiException                                       */
/* ------------------------------------------------------------------ */

int thrift_test_test_multi_exception_handler(void *user_data, thrift_protocol_t *proto)
{
    thrift_test_handler_t *h = (thrift_test_handler_t *)user_data;
    const char *name = NULL;
    t_message_type_t mt = T_STOP;
    int32_t seq = 0;
    int16_t fid = 0;
    t_type_t ft = T_STOP;
    const char *arg0 = NULL;
    const char *arg1 = NULL;

    LOG(h, "testMultiException()\n");

    if (thrift_protocol_read_message_begin(proto, &name, &mt, &seq) < 0) goto end;
    if (thrift_protocol_read_struct_begin(proto, NULL) < 0) goto end;
    while (1) {
        if (thrift_protocol_read_field_begin(proto, NULL, &ft, &fid) < 0) goto end;
        if (ft == T_STOP) break;
        if (fid == 1 && ft == T_STRING) {
            if (thrift_protocol_read_string(proto, &arg0) < 0) goto end;
        } else if (fid == 2 && ft == T_STRING) {
            if (thrift_protocol_read_string(proto, &arg1) < 0) goto end;
        } else {
            if (thrift_protocol_skip(proto, ft) < 0) goto end;
        }
        if (thrift_protocol_read_field_end(proto) < 0) goto end;
    }
    if (thrift_protocol_read_struct_end(proto) < 0) goto end;
    if (thrift_protocol_read_message_end(proto) < 0) goto end;

    if (arg0 && strncmp(arg0, "Xception", 8) == 0 && strlen(arg0) == 8) {
        LOG(h, "  -> throwing Xception\n");
        if (thrift_protocol_write_message_begin(proto, "test_multi_exception", T_EXCEPTION, seq) < 0) goto end;
        if (thrift_protocol_write_struct_begin(proto, "xception") < 0) goto end;
        if (thrift_protocol_write_field_begin(proto, "errorCode", T_I32, 0) < 0) goto end;
        if (thrift_protocol_write_i32(proto, 1001) < 0) goto end;
        if (thrift_protocol_write_field_end(proto) < 0) goto end;
        if (thrift_protocol_write_field_begin(proto, "message", T_STRING, 0) < 0) goto end;
        if (thrift_protocol_write_string(proto, "This is an Xception") < 0) goto end;
        if (thrift_protocol_write_field_end(proto) < 0) goto end;
        if (thrift_protocol_write_field_stop(proto) < 0) goto end;
        if (thrift_protocol_write_struct_end(proto) < 0) goto end;
        if (thrift_protocol_write_message_end(proto) < 0) goto end;
    } else if (arg0 && strncmp(arg0, "Xception2", 9) == 0) {
        LOG(h, "  -> throwing Xception2\n");
        if (thrift_protocol_write_message_begin(proto, "test_multi_exception", T_EXCEPTION, seq) < 0) goto end;
        if (thrift_protocol_write_struct_begin(proto, "xception2") < 0) goto end;
        if (thrift_protocol_write_field_begin(proto, "errorCode", T_I32, 0) < 0) goto end;
        if (thrift_protocol_write_i32(proto, 2002) < 0) goto end;
        if (thrift_protocol_write_field_end(proto) < 0) goto end;
        if (thrift_protocol_write_field_begin(proto, "struct_thing", T_STRUCT, 0) < 0) goto end;
        if (thrift_protocol_write_struct_begin(proto, "xtruct") < 0) goto end;
        if (thrift_protocol_write_field_begin(proto, "string_thing", T_STRING, 0) < 0) goto end;
        if (thrift_protocol_write_string(proto, "This is an Xception2") < 0) goto end;
        if (thrift_protocol_write_field_end(proto) < 0) goto end;
        if (thrift_protocol_write_field_stop(proto) < 0) goto end;
        if (thrift_protocol_write_struct_end(proto) < 0) goto end;
        if (thrift_protocol_write_field_end(proto) < 0) goto end;
        if (thrift_protocol_write_field_stop(proto) < 0) goto end;
        if (thrift_protocol_write_struct_end(proto) < 0) goto end;
        if (thrift_protocol_write_message_end(proto) < 0) goto end;
    } else {
        LOG(h, "  -> success\n");
        if (thrift_protocol_write_message_begin(proto, "test_multi_exception", T_REPLY, seq) < 0) goto end;
        if (write_result_begin(proto, "test_multi_exception_result") < 0) goto end;
        if (thrift_protocol_write_field_begin(proto, "_return", T_STRUCT, 0) < 0) goto end;
        /* Write xtruct{string_thing=arg1} */
        if (thrift_protocol_write_struct_begin(proto, "xtruct") < 0) goto end;
        if (thrift_protocol_write_field_begin(proto, "string_thing", T_STRING, 0) < 0) goto end;
        if (thrift_protocol_write_string(proto, arg1 ? arg1 : "") < 0) goto end;
        if (thrift_protocol_write_field_end(proto) < 0) goto end;
        if (thrift_protocol_write_field_stop(proto) < 0) goto end;
        if (thrift_protocol_write_struct_end(proto) < 0) goto end;
        if (thrift_protocol_write_field_end(proto) < 0) goto end;
        if (thrift_protocol_write_field_stop(proto) < 0) goto end;
        if (thrift_protocol_write_struct_end(proto) < 0) goto end;
        if (thrift_protocol_write_message_end(proto) < 0) goto end;
    }

end:
    free((char *)arg0);
    free((char *)arg1);
    return 0;
}

/* ------------------------------------------------------------------ */
/* ThriftTest: testOneway                                               */
/* ------------------------------------------------------------------ */

int thrift_test_test_oneway_handler(void *user_data, thrift_protocol_t *proto)
{
    thrift_test_handler_t *h = (thrift_test_handler_t *)user_data;
    const char *name = NULL;
    t_message_type_t mt = T_STOP;
    int32_t seq = 0;
    int16_t fid = 0;
    t_type_t ft = T_STOP;
    int32_t seconds_to_sleep = 0;

    LOG(h, "testOneway()\n");

    if (thrift_protocol_read_message_begin(proto, &name, &mt, &seq) < 0) goto end;
    if (thrift_protocol_read_struct_begin(proto, NULL) < 0) goto end;
    while (1) {
        if (thrift_protocol_read_field_begin(proto, NULL, &ft, &fid) < 0) goto end;
        if (ft == T_STOP) break;
        if (fid == 1 && ft == T_I32) {
            if (thrift_protocol_read_i32(proto, &seconds_to_sleep) < 0) goto end;
        } else {
            if (thrift_protocol_skip(proto, ft) < 0) goto end;
        }
        if (thrift_protocol_read_field_end(proto) < 0) goto end;
    }
    if (thrift_protocol_read_struct_end(proto) < 0) goto end;
    if (thrift_protocol_read_message_end(proto) < 0) goto end;

    LOG(h, "  Sleeping for %d seconds...\n", seconds_to_sleep);
    sleep(seconds_to_sleep);
    LOG(h, "  Done sleeping!\n");

    /* Oneway: no response written */
    return 0;

end:
    return -1;
}

/* ------------------------------------------------------------------ */
/* SecondService: secondtest_string                                     */
/* ------------------------------------------------------------------ */

int second_service_secondtest_string_handler(void *user_data, thrift_protocol_t *proto)
{
    second_service_handler_t *h = (second_service_handler_t *)user_data;
    const char *name = NULL;
    t_message_type_t mt = T_STOP;
    int32_t seq = 0;
    int16_t fid = 0;
    t_type_t ft = T_STOP;
    const char *thing = NULL;

    LOG(h, "secondtest_string()\n");

    if (thrift_protocol_read_message_begin(proto, &name, &mt, &seq) < 0) goto end;
    if (thrift_protocol_read_struct_begin(proto, NULL) < 0) goto end;
    while (1) {
        if (thrift_protocol_read_field_begin(proto, NULL, &ft, &fid) < 0) goto end;
        if (ft == T_STOP) break;
        if (fid == 1 && ft == T_STRING) {
            if (thrift_protocol_read_string(proto, &thing) < 0) goto end;
        } else {
            if (thrift_protocol_skip(proto, ft) < 0) goto end;
        }
        if (thrift_protocol_read_field_end(proto) < 0) goto end;
    }
    if (thrift_protocol_read_struct_end(proto) < 0) goto end;
    if (thrift_protocol_read_message_end(proto) < 0) goto end;

    if (thing) LOG(h, "  -> %s\n", thing);

    if (thrift_protocol_write_message_begin(proto, "secondtest_string", T_REPLY, seq) < 0) goto end;
    if (write_result_begin(proto, "secondtest_string_result") < 0) goto end;
    if (thrift_protocol_write_field_begin(proto, "_return", T_STRING, 0) < 0) goto end;
    if (thrift_protocol_write_string(proto, thing ? thing : "") < 0) goto end;
    if (thrift_protocol_write_field_end(proto) < 0) goto end;
    if (write_result_end(proto) < 0) goto end;

end:
    free((char *)thing);
    return 0;
}
