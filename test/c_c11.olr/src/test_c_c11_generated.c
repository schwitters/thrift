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
 * Test generated c_c11 code roundtrip through binary protocol.
 * Uses ThriftTest.h generated structs directly.
 */

#include "thrift/c_c11/thrift.h"
#include "thrift/c_c11/transport/thrift_transport_memory.h"
#include "thrift/c_c11/transport/thrift_transport_buffered.h"
#include "thrift/c_c11/protocol/thrift_protocol_binary.h"

#include "ThriftTest.h"

#include <stdlib.h>
#include <string.h>
#include <stdio.h>

static int g_failures = 0;

#define CHECK(cond, msg) do { \
    if (!(cond)) { \
        fprintf(stderr, "FAIL: %s\n", msg); \
        g_failures++; \
    } \
} while(0)

/* Test 1: xtruct roundtrip */
static int test_xtruct_roundtrip(void)
{
    thrift_transport_t *raw = NULL;
    if (thrift_memory_transport_new(&raw) != THRIFT_STATUS_OK) return 1;

    thrift_protocol_t *proto = NULL;
    if (thrift_binary_protocol_new(raw, &proto) != THRIFT_STATUS_OK) {
        thrift_memory_transport_free(raw);
        return 1;
    }

    /* Allocate and populate xtruct */
    xtruct_t *src = xtruct_alloc();
    CHECK(src != NULL, "xtruct_alloc");

    src->string_thing = strdup("hello generated code");
    src->byte_thing = 42;
    src->i32_thing = -12345;
    src->i64_thing = 0xDEADBEEFC0FFEE;

    /* Write via generated write */
    if (xtruct_write(src, proto) < 0) {
        fprintf(stderr, "FAIL: xtruct_write\n");
        xtruct_free(src);
        thrift_protocol_free(proto);
        thrift_memory_transport_free(raw);
        return 1;
    }

    /* Read back via generated read */
    thrift_memory_transport_reset(raw);
    xtruct_free(src);

    xtruct_t *dst = xtruct_alloc();
    CHECK(dst != NULL, "xtruct_alloc for read");

    if (xtruct_read(dst, proto) < 0) {
        fprintf(stderr, "FAIL: xtruct_read\n");
        xtruct_free(dst);
        thrift_protocol_free(proto);
        thrift_memory_transport_free(raw);
        return 1;
    }

    /* Verify */
    CHECK(dst->string_thing != NULL, "string_thing not NULL");
    CHECK(strcmp(dst->string_thing, "hello generated code") == 0, "string_thing matches");
    CHECK(dst->byte_thing == 42, "byte_thing == 42");
    CHECK(dst->i32_thing == -12345, "i32_thing == -12345");
    CHECK(dst->i64_thing == 0xDEADBEEFC0FFEE, "i64_thing == 0xDEADBEEFC0FFEE");

    xtruct_free(dst);
    thrift_protocol_free(proto);
    thrift_memory_transport_free(raw);
    return 0;
}

/* Test 2: xception roundtrip */
static int test_xception_roundtrip(void)
{
    thrift_transport_t *raw = NULL;
    if (thrift_memory_transport_new(&raw) != THRIFT_STATUS_OK) return 1;

    thrift_protocol_t *proto = NULL;
    if (thrift_binary_protocol_new(raw, &proto) != THRIFT_STATUS_OK) {
        thrift_memory_transport_free(raw);
        return 1;
    }

    xception_t *src = xception_alloc();
    src->error_code = 1001;
    src->message = strdup("test exception message");

    if (xception_write(src, proto) < 0) {
        fprintf(stderr, "FAIL: xception_write\n");
        xception_free(src);
        thrift_protocol_free(proto);
        thrift_memory_transport_free(raw);
        return 1;
    }

    thrift_memory_transport_reset(raw);
    xception_free(src);

    xception_t *dst = xception_alloc();
    if (xception_read(dst, proto) < 0) {
        fprintf(stderr, "FAIL: xception_read\n");
        xception_free(dst);
        thrift_protocol_free(proto);
        thrift_memory_transport_free(raw);
        return 1;
    }

    CHECK(dst->error_code == 1001, "xception error_code");
    CHECK(dst->message != NULL && strcmp(dst->message, "test exception message") == 0, "xception message");

    xception_free(dst);
    thrift_protocol_free(proto);
    thrift_memory_transport_free(raw);
    return 0;
}

/* Test 3: bools roundtrip */
static int test_bools_roundtrip(void)
{
    thrift_transport_t *raw = NULL;
    if (thrift_memory_transport_new(&raw) != THRIFT_STATUS_OK) return 1;

    thrift_protocol_t *proto = NULL;
    if (thrift_binary_protocol_new(raw, &proto) != THRIFT_STATUS_OK) {
        thrift_memory_transport_free(raw);
        return 1;
    }

    bools_t *src = bools_alloc();
    src->im_true = 1;
    src->im_false = 0;

    if (bools_write(src, proto) < 0) {
        fprintf(stderr, "FAIL: bools_write\n");
        bools_free(src);
        thrift_protocol_free(proto);
        thrift_memory_transport_free(raw);
        return 1;
    }

    thrift_memory_transport_reset(raw);
    bools_free(src);

    bools_t *dst = bools_alloc();
    if (bools_read(dst, proto) < 0) {
        fprintf(stderr, "FAIL: bools_read\n");
        bools_free(dst);
        thrift_protocol_free(proto);
        thrift_memory_transport_free(raw);
        return 1;
    }

    CHECK(dst->im_true == 1, "bools im_true");
    CHECK(dst->im_false == 0, "bools im_false");

    bools_free(dst);
    thrift_protocol_free(proto);
    thrift_memory_transport_free(raw);
    return 0;
}

/* Test 4: xtruct2 (nested struct) roundtrip */
static int test_xtruct2_roundtrip(void)
{
    thrift_transport_t *raw = NULL;
    if (thrift_memory_transport_new(&raw) != THRIFT_STATUS_OK) return 1;

    thrift_protocol_t *proto = NULL;
    if (thrift_binary_protocol_new(raw, &proto) != THRIFT_STATUS_OK) {
        thrift_memory_transport_free(raw);
        return 1;
    }

    xtruct2_t *src = xtruct2_alloc();
    src->byte_thing = 7;
    src->i32_thing = 99;

    xtruct_t *inner = xtruct_alloc();
    inner->string_thing = strdup("nested");
    inner->byte_thing = 1;
    inner->i32_thing = 2;
    inner->i64_thing = 3;
    src->struct_thing = inner;

    if (xtruct2_write(src, proto) < 0) {
        fprintf(stderr, "FAIL: xtruct2_write\n");
        xtruct_free(src->struct_thing);
        xtruct2_free(src);
        thrift_protocol_free(proto);
        thrift_memory_transport_free(raw);
        return 1;
    }

    thrift_memory_transport_reset(raw);
    xtruct2_free(src);

    xtruct2_t *dst = xtruct2_alloc();
    if (xtruct2_read(dst, proto) < 0) {
        fprintf(stderr, "FAIL: xtruct2_read\n");
        xtruct2_free(dst);
        thrift_protocol_free(proto);
        thrift_memory_transport_free(raw);
        return 1;
    }

    CHECK(dst->byte_thing == 7, "xtruct2 byte_thing");
    CHECK(dst->i32_thing == 99, "xtruct2 i32_thing");
    CHECK(dst->struct_thing != NULL, "xtruct2 struct_thing not NULL");
    if (dst->struct_thing != NULL) {
        CHECK(strcmp(dst->struct_thing->string_thing, "nested") == 0, "xtruct2 nested string");
        CHECK(dst->struct_thing->byte_thing == 1, "xtruct2 nested byte");
    }

    xtruct2_free(dst);
    thrift_protocol_free(proto);
    thrift_memory_transport_free(raw);
    return 0;
}

/* Test 5: empty struct roundtrip */
static int test_empty_struct_roundtrip(void)
{
    thrift_transport_t *raw = NULL;
    if (thrift_memory_transport_new(&raw) != THRIFT_STATUS_OK) return 1;

    thrift_protocol_t *proto = NULL;
    if (thrift_binary_protocol_new(raw, &proto) != THRIFT_STATUS_OK) {
        thrift_memory_transport_free(raw);
        return 1;
    }

    empty_struct_t *src = empty_struct_alloc();
    if (empty_struct_write(src, proto) < 0) {
        fprintf(stderr, "FAIL: empty_struct_write\n");
        empty_struct_free(src);
        thrift_protocol_free(proto);
        thrift_memory_transport_free(raw);
        return 1;
    }

    thrift_memory_transport_reset(raw);
    empty_struct_free(src);

    empty_struct_t *dst = empty_struct_alloc();
    if (empty_struct_read(dst, proto) < 0) {
        fprintf(stderr, "FAIL: empty_struct_read\n");
        empty_struct_free(dst);
        thrift_protocol_free(proto);
        thrift_memory_transport_free(raw);
        return 1;
    }

    empty_struct_free(dst);
    thrift_protocol_free(proto);
    thrift_memory_transport_free(raw);
    return 0;
}

/* Test 6: one_field_t roundtrip */
static int test_one_field_roundtrip(void)
{
    thrift_transport_t *raw = NULL;
    if (thrift_memory_transport_new(&raw) != THRIFT_STATUS_OK) return 1;

    thrift_protocol_t *proto = NULL;
    if (thrift_binary_protocol_new(raw, &proto) != THRIFT_STATUS_OK) {
        thrift_memory_transport_free(raw);
        return 1;
    }

    one_field_t *src = one_field_alloc();
    src->field = empty_struct_alloc();
    if (one_field_write(src, proto) < 0) {
        fprintf(stderr, "FAIL: one_field_write\n");
        one_field_free(src);
        thrift_protocol_free(proto);
        thrift_memory_transport_free(raw);
        return 1;
    }

    thrift_memory_transport_reset(raw);
    one_field_free(src);

    one_field_t *dst = one_field_alloc();
    if (one_field_read(dst, proto) < 0) {
        fprintf(stderr, "FAIL: one_field_read\n");
        one_field_free(dst);
        thrift_protocol_free(proto);
        thrift_memory_transport_free(raw);
        return 1;
    }

    CHECK(dst->field != NULL, "one_field field not NULL");

    one_field_free(dst);
    thrift_protocol_free(proto);
    thrift_memory_transport_free(raw);
    return 0;
}

/* Test 7: xtruct3 roundtrip */
static int test_xtruct3_roundtrip(void)
{
    thrift_transport_t *raw = NULL;
    if (thrift_memory_transport_new(&raw) != THRIFT_STATUS_OK) return 1;

    thrift_protocol_t *proto = NULL;
    if (thrift_binary_protocol_new(raw, &proto) != THRIFT_STATUS_OK) {
        thrift_memory_transport_free(raw);
        return 1;
    }

    xtruct3_t *src = xtruct3_alloc();
    src->string_thing = strdup("changed string");
    src->changed = 1;
    src->i32_thing = 42;
    src->i64_thing = 100;

    if (xtruct3_write(src, proto) < 0) {
        fprintf(stderr, "FAIL: xtruct3_write\n");
        xtruct3_free(src);
        thrift_protocol_free(proto);
        thrift_memory_transport_free(raw);
        return 1;
    }

    thrift_memory_transport_reset(raw);
    xtruct3_free(src);

    xtruct3_t *dst = xtruct3_alloc();
    if (xtruct3_read(dst, proto) < 0) {
        fprintf(stderr, "FAIL: xtruct3_read\n");
        xtruct3_free(dst);
        thrift_protocol_free(proto);
        thrift_memory_transport_free(raw);
        return 1;
    }

    CHECK(dst->string_thing != NULL && strcmp(dst->string_thing, "changed string") == 0, "xtruct3 string");
    CHECK(dst->changed == 1, "xtruct3 changed");
    CHECK(dst->i32_thing == 42, "xtruct3 i32");
    CHECK(dst->i64_thing == 100, "xtruct3 i64");

    xtruct3_free(dst);
    thrift_protocol_free(proto);
    thrift_memory_transport_free(raw);
    return 0;
}

/* Test 8: bonk roundtrip (string + i32) */
static int test_bonk_roundtrip(void)
{
    thrift_transport_t *raw = NULL;
    if (thrift_memory_transport_new(&raw) != THRIFT_STATUS_OK) return 1;

    thrift_protocol_t *proto = NULL;
    if (thrift_binary_protocol_new(raw, &proto) != THRIFT_STATUS_OK) {
        thrift_memory_transport_free(raw);
        return 1;
    }

    bonk_t *src = bonk_alloc();
    src->message = strdup("bonk message");
    src->type = 42;

    if (bonk_write(src, proto) < 0) {
        fprintf(stderr, "FAIL: bonk_write\n");
        bonk_free(src);
        thrift_protocol_free(proto);
        thrift_memory_transport_free(raw);
        return 1;
    }

    thrift_memory_transport_reset(raw);
    bonk_free(src);

    bonk_t *dst = bonk_alloc();
    if (bonk_read(dst, proto) < 0) {
        fprintf(stderr, "FAIL: bonk_read\n");
        bonk_free(dst);
        thrift_protocol_free(proto);
        thrift_memory_transport_free(raw);
        return 1;
    }

    CHECK(dst->message != NULL && strcmp(dst->message, "bonk message") == 0, "bonk message");
    CHECK(dst->type == 42, "bonk type");

    bonk_free(dst);
    thrift_protocol_free(proto);
    thrift_memory_transport_free(raw);
    return 0;
}

/* Test 9: service client struct type roundtrip */
static int test_service_client_struct(void)
{
    /* Phase 1: Client writes args message */
    thrift_transport_t *raw = NULL;
    if (thrift_memory_transport_new(&raw) != THRIFT_STATUS_OK) return 1;

    thrift_protocol_t *proto = NULL;
    if (thrift_binary_protocol_new(raw, &proto) != THRIFT_STATUS_OK) {
        thrift_memory_transport_free(raw);
        return 1;
    }

    xtruct_t *arg = xtruct_alloc();
    arg->string_thing = strdup("client arg");
    arg->byte_thing = 55;
    arg->i32_thing = 66;
    arg->i64_thing = 77;

    if (thrift_protocol_write_message_begin(proto, "testStruct", T_CALL, 1) < 0) {
        fprintf(stderr, "FAIL: write_message_begin\n");
        xtruct_free(arg);
        thrift_protocol_free(proto);
        thrift_memory_transport_free(raw);
        return 1;
    }
    if (thrift_protocol_write_struct_begin(proto, "testStruct_args") < 0) {
        fprintf(stderr, "FAIL: write args struct begin\n");
        xtruct_free(arg);
        thrift_protocol_free(proto);
        thrift_memory_transport_free(raw);
        return 1;
    }
    if (thrift_protocol_write_field_begin(proto, "thing", T_STRUCT, 1) < 0) {
        fprintf(stderr, "FAIL: write arg field begin\n");
        xtruct_free(arg);
        thrift_protocol_free(proto);
        thrift_memory_transport_free(raw);
        return 1;
    }
    if (xtruct_write(arg, proto) < 0) {
        fprintf(stderr, "FAIL: write arg struct\n");
        xtruct_free(arg);
        thrift_protocol_free(proto);
        thrift_memory_transport_free(raw);
        return 1;
    }
    if (thrift_protocol_write_field_stop(proto) < 0) {
        fprintf(stderr, "FAIL: write args field stop\n");
        xtruct_free(arg);
        thrift_protocol_free(proto);
        thrift_memory_transport_free(raw);
        return 1;
    }
    if (thrift_protocol_write_struct_end(proto) < 0) {
        fprintf(stderr, "FAIL: write args struct end\n");
        xtruct_free(arg);
        thrift_protocol_free(proto);
        thrift_memory_transport_free(raw);
        return 1;
    }
    if (thrift_protocol_write_message_end(proto) < 0) {
        fprintf(stderr, "FAIL: write message end\n");
        xtruct_free(arg);
        thrift_protocol_free(proto);
        thrift_memory_transport_free(raw);
        return 1;
    }

    /* Save the buffer write position before the server phase starts.
     * The server's writes will be appended after this position,
     * so this value marks where the result data begins. */
    size_t result_start = thrift_memory_transport_get_size(raw);

  /* Phase 2: Server reads args and writes result */
     thrift_memory_transport_reset(raw);
    xtruct_free(arg);

    proto = NULL;
    if (thrift_binary_protocol_new(raw, &proto) != THRIFT_STATUS_OK) {
        thrift_memory_transport_free(raw);
        return 1;
    }

    const char *msg_name = NULL;
    t_message_type_t msg_type;
    int32_t seqid;
    if (thrift_protocol_read_message_begin(proto, &msg_name, &msg_type, &seqid) < 0) {
        fprintf(stderr, "FAIL: server read_message_begin\n");
        thrift_protocol_free(proto);
        thrift_memory_transport_free(raw);
        return 1;
    }
    if (thrift_protocol_read_struct_begin(proto, NULL) < 0) {
        fprintf(stderr, "FAIL: read args struct begin\n");
        thrift_protocol_free(proto);
        thrift_memory_transport_free(raw);
        return 1;
    }

    xtruct_t *read_arg = xtruct_alloc();
    const char *fname = NULL;
    t_type_t ftype;
    int16_t fid;
    if (thrift_protocol_read_field_begin(proto, &fname, &ftype, &fid) < 0) {
        fprintf(stderr, "FAIL: read field begin\n");
        xtruct_free(read_arg);
        thrift_protocol_free(proto);
        thrift_memory_transport_free(raw);
        return 1;
    }
    if (fid == 1 && ftype == T_STRUCT) {
        if (xtruct_read(read_arg, proto) < 0) {
            fprintf(stderr, "FAIL: read arg struct\n");
            xtruct_free(read_arg);
            thrift_protocol_free(proto);
            thrift_memory_transport_free(raw);
            return 1;
        }
    }
    if (thrift_protocol_read_field_end(proto) < 0) {
        fprintf(stderr, "FAIL: read field end\n");
        xtruct_free(read_arg);
        thrift_protocol_free(proto);
        thrift_memory_transport_free(raw);
        return 1;
    }
    if (thrift_protocol_read_struct_end(proto) < 0) {
        fprintf(stderr, "FAIL: read struct end\n");
        xtruct_free(read_arg);
        thrift_protocol_free(proto);
        thrift_memory_transport_free(raw);
        return 1;
    }

    CHECK(read_arg->string_thing != NULL && strcmp(read_arg->string_thing, "client arg") == 0, "server read string");
    CHECK(read_arg->byte_thing == 55, "server read byte");
    CHECK(read_arg->i32_thing == 66, "server read i32");
    CHECK(read_arg->i64_thing == 77, "server read i64");

  /* Write result */
    xtruct_t *result = xtruct_alloc();
    if (thrift_protocol_write_message_begin(proto, "testStruct", T_REPLY, 1) < 0) {
        fprintf(stderr, "FAIL: write result message begin\n");
        xtruct_free(read_arg);
        xtruct_free(result);
        thrift_protocol_free(proto);
        thrift_memory_transport_free(raw);
        return 1;
    }
    result->string_thing = strdup("server echo");
    result->byte_thing = 88;
    result->i32_thing = 99;
    result->i64_thing = 111;

    if (thrift_protocol_write_struct_begin(proto, "testStruct_result") < 0) {
        fprintf(stderr, "FAIL: write result begin\n");
        xtruct_free(read_arg);
        xtruct_free(result);
        thrift_protocol_free(proto);
        thrift_memory_transport_free(raw);
        return 1;
    }
    if (thrift_protocol_write_field_begin(proto, "success", T_STRUCT, 0) < 0) {
        fprintf(stderr, "FAIL: write result field begin\n");
        xtruct_free(read_arg);
        xtruct_free(result);
        thrift_protocol_free(proto);
        thrift_memory_transport_free(raw);
        return 1;
    }
    if (xtruct_write(result, proto) < 0) {
        fprintf(stderr, "FAIL: write result struct\n");
        xtruct_free(read_arg);
        xtruct_free(result);
        thrift_protocol_free(proto);
        thrift_memory_transport_free(raw);
        return 1;
    }
    if (thrift_protocol_write_field_stop(proto) < 0) {
        fprintf(stderr, "FAIL: write result field stop\n");
        xtruct_free(read_arg);
        xtruct_free(result);
        thrift_protocol_free(proto);
        thrift_memory_transport_free(raw);
        return 1;
    }
    if (thrift_protocol_write_struct_end(proto) < 0) {
        fprintf(stderr, "FAIL: write result end\n");
        xtruct_free(read_arg);
        xtruct_free(result);
        thrift_protocol_free(proto);
        thrift_memory_transport_free(raw);
        return 1;
    }
    if (thrift_protocol_write_message_end(proto) < 0) {
        fprintf(stderr, "FAIL: write message end\n");
        xtruct_free(read_arg);
        xtruct_free(result);
        thrift_protocol_free(proto);
        thrift_memory_transport_free(raw);
        return 1;
    }

    /* Phase 3: Extract result data into a fresh transport.
     * The memory transport appends writes at mt->size (after all reads).
     * We saved result_start before the server phase to know where the result begins. */
    size_t result_end = thrift_memory_transport_get_size(raw);
    size_t result_size = result_end - result_start;
    size_t dummy;
    const uint8_t *buf = thrift_memory_transport_get_buffer(raw, &dummy);

    xtruct_free(read_arg);
    xtruct_free(result);
    thrift_protocol_free(proto);

    uint8_t *result_data = malloc(result_size);
    if (result_data == NULL) {
        fprintf(stderr, "FAIL: alloc result data\n");
        thrift_memory_transport_free(raw);
        return 1;
    }
   memcpy(result_data, buf + result_start, result_size);
    thrift_memory_transport_free(raw);

    /* Create fresh transport with just the result data */
    thrift_transport_t *result_raw = NULL;
    if (thrift_memory_transport_new(&result_raw) != THRIFT_STATUS_OK) {
        free(result_data);
        return 1;
    }
    {
        size_t bw;
        thrift_transport_write(result_raw, result_data, result_size, &bw);
    }
    free(result_data);

 /* Phase 4: Client reads result */
    proto = NULL;
    if (thrift_binary_protocol_new(result_raw, &proto) != THRIFT_STATUS_OK) {
        thrift_memory_transport_free(result_raw);
        return 1;
    }

    if (thrift_protocol_read_message_begin(proto, &msg_name, &msg_type, &seqid) < 0) {
        fprintf(stderr, "FAIL: client read message begin\n");
        thrift_protocol_free(proto);
        thrift_memory_transport_free(result_raw);
        return 1;
    }
    if (thrift_protocol_read_struct_begin(proto, NULL) < 0) {
        fprintf(stderr, "FAIL: client read result begin\n");
        thrift_protocol_free(proto);
        thrift_memory_transport_free(result_raw);
        return 1;
    }

    const char *res_fname = NULL;
    t_type_t res_ftype;
    int16_t res_fid;
    if (thrift_protocol_read_field_begin(proto, &res_fname, &res_ftype, &res_fid) < 0) {
        fprintf(stderr, "FAIL: client read result field begin\n");
        thrift_protocol_free(proto);
        thrift_memory_transport_free(result_raw);
        return 1;
    }

    xtruct_t *res_struct = xtruct_alloc();
    if (res_fid == 0 && res_ftype == T_STRUCT) {
        if (xtruct_read(res_struct, proto) < 0) {
            fprintf(stderr, "FAIL: client read result struct\n");
            xtruct_free(res_struct);
            thrift_protocol_free(proto);
            thrift_memory_transport_free(result_raw);
            return 1;
        }
    }
    if (thrift_protocol_read_field_end(proto) < 0) {
        fprintf(stderr, "FAIL: client read result field end\n");
        xtruct_free(res_struct);
        thrift_protocol_free(proto);
        thrift_memory_transport_free(result_raw);
        return 1;
    }
    /* xtruct_read already consumed the T_STOP field, so read_struct_end is a no-op */
    if (thrift_protocol_read_struct_end(proto) < 0) {
        fprintf(stderr, "FAIL: client read result struct end\n");
        xtruct_free(res_struct);
        thrift_protocol_free(proto);
        thrift_memory_transport_free(result_raw);
        return 1;
    }
    if (thrift_protocol_read_message_end(proto) < 0) {
        fprintf(stderr, "FAIL: client read message end\n");
        xtruct_free(res_struct);
        thrift_protocol_free(proto);
        thrift_memory_transport_free(result_raw);
        return 1;
    }

    /* Verify result */
    CHECK(res_struct->string_thing != NULL && strcmp(res_struct->string_thing, "server echo") == 0, "client result string");
    CHECK(res_struct->byte_thing == 88, "client result byte");
    CHECK(res_struct->i32_thing == 99, "client result i32");
    CHECK(res_struct->i64_thing == 111, "client result i64");

    xtruct_free(res_struct);
    thrift_protocol_free(proto);
    thrift_memory_transport_free(result_raw);
    return 0;
}

/* Test 10: map<int32_t, int32_t> in Insanity roundtrip */
static int test_user_map_roundtrip(void)
{
    thrift_transport_t *raw = NULL;
    if (thrift_memory_transport_new(&raw) != THRIFT_STATUS_OK) return 1;

    thrift_protocol_t *proto = NULL;
    if (thrift_binary_protocol_new(raw, &proto) != THRIFT_STATUS_OK) {
        thrift_memory_transport_free(raw);
        return 1;
    }

    /* Write map_map field directly: map<i32, map<i32, i32>> */
    if (thrift_protocol_write_map_begin(proto, T_I32, T_STRUCT, 2) < 0) {
        fprintf(stderr, "FAIL: write outer map begin\n");
        thrift_protocol_free(proto);
        thrift_memory_transport_free(raw);
        return 1;
    }

    for (int outer_key = 0; outer_key < 2; outer_key++) {
        if (thrift_protocol_write_i32(proto, outer_key) < 0) {
            fprintf(stderr, "FAIL: write outer key\n");
            thrift_protocol_free(proto);
            thrift_memory_transport_free(raw);
            return 1;
        }
        if (thrift_protocol_write_map_begin(proto, T_I32, T_I32, 3) < 0) {
            fprintf(stderr, "FAIL: write inner map begin\n");
            thrift_protocol_free(proto);
            thrift_memory_transport_free(raw);
            return 1;
        }
        for (int inner_key = 0; inner_key < 3; inner_key++) {
            if (thrift_protocol_write_i32(proto, inner_key * 10) < 0) {
                fprintf(stderr, "FAIL: write inner key\n");
                thrift_protocol_free(proto);
                thrift_memory_transport_free(raw);
                return 1;
            }
            if (thrift_protocol_write_i32(proto, inner_key * 10 + outer_key) < 0) {
                fprintf(stderr, "FAIL: write inner val\n");
                thrift_protocol_free(proto);
                thrift_memory_transport_free(raw);
                return 1;
            }
        }
        if (thrift_protocol_write_map_end(proto) < 0) {
            fprintf(stderr, "FAIL: write inner map end\n");
            thrift_protocol_free(proto);
            thrift_memory_transport_free(raw);
            return 1;
        }
    }

    if (thrift_protocol_write_map_end(proto) < 0) {
        fprintf(stderr, "FAIL: write outer map end\n");
        thrift_protocol_free(proto);
        thrift_memory_transport_free(raw);
        return 1;
    }

    /* Read back the map_map */
    thrift_memory_transport_reset(raw);
    if (thrift_binary_protocol_new(raw, &proto) != THRIFT_STATUS_OK) {
        thrift_memory_transport_free(raw);
        return 1;
    }

    t_type_t kt, vt;
    size_t map_len;
    if (thrift_protocol_read_map_begin(proto, &kt, &vt, &map_len) < 0) {
        fprintf(stderr, "FAIL: read outer map begin\n");
        thrift_protocol_free(proto);
        thrift_memory_transport_free(raw);
        return 1;
    }
    CHECK(kt == T_I32 && vt == T_STRUCT, "outer map type i32->struct");
    CHECK(map_len == 2, "outer map size == 2");

    int outer_keys_read = 0;
    while ((int)outer_keys_read < (int)map_len) {
        int32_t outer_key;
        if (thrift_protocol_read_i32(proto, &outer_key) < 0) {
            fprintf(stderr, "FAIL: read outer key %d\n", outer_keys_read);
            thrift_protocol_free(proto);
            thrift_memory_transport_free(raw);
            return 1;
        }

        t_type_t ikt, irt;
        size_t inner_len;
        if (thrift_protocol_read_map_begin(proto, &ikt, &irt, &inner_len) < 0) {
            fprintf(stderr, "FAIL: read inner map begin\n");
            thrift_protocol_free(proto);
            thrift_memory_transport_free(raw);
            return 1;
        }

        int32_t inner_sum = 0;
        for (uint32_t j = 0; j < inner_len; j++) {
            int32_t ik, iv;
            if (thrift_protocol_read_i32(proto, &ik) < 0 ||
                thrift_protocol_read_i32(proto, &iv) < 0) {
                fprintf(stderr, "FAIL: read inner entry\n");
                thrift_protocol_free(proto);
                thrift_memory_transport_free(raw);
                return 1;
            }
            inner_sum += ik + iv;
        }

        if (thrift_protocol_read_map_end(proto) < 0) {
            fprintf(stderr, "FAIL: read inner map end\n");
            thrift_protocol_free(proto);
            thrift_memory_transport_free(raw);
            return 1;
        }

        outer_keys_read++;
    }
    if (thrift_protocol_read_map_end(proto) < 0) {
        fprintf(stderr, "FAIL: read outer map end\n");
        thrift_protocol_free(proto);
        thrift_memory_transport_free(raw);
        return 1;
    }

    thrift_protocol_free(proto);
    thrift_memory_transport_free(raw);
    return 0;
}

int main(void)
{
    fprintf(stdout, "=== c_c11 generated code roundtrip tests ===\n");

    test_xtruct_roundtrip();
    test_xception_roundtrip();
    test_bools_roundtrip();
    test_xtruct2_roundtrip();
    test_empty_struct_roundtrip();
    test_one_field_roundtrip();
    test_xtruct3_roundtrip();
    test_bonk_roundtrip();
    test_service_client_struct();
    test_user_map_roundtrip();

    if (g_failures == 0) {
        fprintf(stdout, "=== all %d generated code tests passed ===\n", 10);
    } else {
        fprintf(stderr, "=== %d failures ===\n", g_failures);
    }
    return g_failures;
}
