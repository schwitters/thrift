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

#include "thrift/c_c11/thrift.h"
#include "thrift/c_c11/transport/thrift_transport.h"
#include "thrift/c_c11/transport/thrift_transport_memory.h"
#include "thrift/c_c11/transport/thrift_transport_buffered.h"
#include "thrift/c_c11/transport/thrift_transport_framed.h"
#include "thrift/c_c11/protocol/thrift_protocol.h"
#include "thrift/c_c11/protocol/thrift_protocol_binary.h"
#include "thrift/c_c11/protocol/thrift_protocol_compact.h"
#include "thrift/c_c11/processor/thrift_processor.h"
#include "thrift/c_c11/processor/thrift_dispatch_processor.h"

#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <math.h>

/* Helper: write then read back on the same memory transport */
static int roundtrip_binary(thrift_protocol_t *(*write_fn)(thrift_transport_t *))
{
    thrift_transport_t *raw = NULL;
    if (thrift_memory_transport_new(&raw) != THRIFT_STATUS_OK)
        return 1;

    thrift_protocol_t *wp = NULL;
    if (thrift_binary_protocol_new(raw, &wp) != THRIFT_STATUS_OK) {
        thrift_memory_transport_free(raw);
        return 1;
    }
    write_fn(raw);
    thrift_protocol_free(wp);

    thrift_memory_transport_reset(raw);

    thrift_protocol_t *rp = NULL;
    if (thrift_binary_protocol_new(raw, &rp) != THRIFT_STATUS_OK) {
        thrift_memory_transport_free(raw);
        return 1;
    }
    int ok = write_fn(raw) != NULL ? 0 : 1;
    thrift_protocol_free(rp);
    thrift_memory_transport_free(raw);
    return ok;
}

/* --- test_types_binary --- */
static int test_types_binary(void)
{
    thrift_transport_t *raw = NULL;
    if (thrift_memory_transport_new(&raw) != THRIFT_STATUS_OK)
        return 1;

    int8_t  b_val = 99;
    int16_t i16_val = -200;
    int32_t i32_val = 0x12345678;
    int64_t i64_val = 0xDEADBEEFC0FFEE;
    double  d_val   = 3.14159265;
    int8_t  bool_val = 1;
    const char *str = "hello";

    thrift_protocol_t *proto = NULL;
    if (thrift_binary_protocol_new(raw, &proto) != THRIFT_STATUS_OK) {
        thrift_memory_transport_free(raw);
        return 1;
    }

    thrift_protocol_write_byte(proto, b_val);
    thrift_protocol_write_i16(proto, i16_val);
    thrift_protocol_write_i32(proto, i32_val);
    thrift_protocol_write_i64(proto, i64_val);
    thrift_protocol_write_double(proto, d_val);
    thrift_protocol_write_bool(proto, bool_val);
    thrift_protocol_write_string(proto, str);
    thrift_protocol_free(proto);

    /* Read back */
    thrift_memory_transport_reset(raw);
    if (thrift_binary_protocol_new(raw, &proto) != THRIFT_STATUS_OK) {
        thrift_memory_transport_free(raw);
        return 1;
    }

    int8_t  rb; int16_t ri16; int32_t ri32; int64_t ri64; double rd; int8_t rbool;
    const char *rs = NULL;

    if (thrift_protocol_read_byte(proto, &rb) <= 0)  goto fail;
    if (thrift_protocol_read_i16(proto, &ri16) <= 0) goto fail;
    if (thrift_protocol_read_i32(proto, &ri32) <= 0) goto fail;
    if (thrift_protocol_read_i64(proto, &ri64) <= 0) goto fail;
    if (thrift_protocol_read_double(proto, &rd) <= 0) goto fail;
    if (thrift_protocol_read_bool(proto, &rbool) <= 0) goto fail;
    if (thrift_protocol_read_string(proto, &rs) <= 0) goto fail;

    if (rb != b_val  || ri16 != i16_val || ri32 != i32_val ||
        ri64 != i64_val || fabs(rd - d_val) > 1e-10 || rbool != bool_val ||
        strcmp(rs, str) != 0) {
        fprintf(stderr, "FAIL: types mismatch (binary)\n");
        goto fail;
    }

    fprintf(stdout, "PASS: test_types_binary\n");
    thrift_protocol_free(proto);
    thrift_memory_transport_free(raw);
    return 0;

fail:
    fprintf(stderr, "FAIL: read error (binary)\n");
    thrift_protocol_free(proto);
    thrift_memory_transport_free(raw);
    return 1;
}

/* --- test_types_compact --- */
static int test_types_compact(void)
{
    thrift_transport_t *raw = NULL;
    if (thrift_memory_transport_new(&raw) != THRIFT_STATUS_OK)
        return 1;

    int16_t i16_val = 42;
    int32_t i32_val = -999;
    int64_t i64_val = 0x0102030405060708;
    double  d_val   = 2.718281828;
    int8_t  bool_val = 1;
    const char *str = "compact test";

    thrift_protocol_t *proto = NULL;
    if (thrift_compact_protocol_new(raw, &proto) != THRIFT_STATUS_OK) {
        thrift_memory_transport_free(raw);
        return 1;
    }

    thrift_protocol_write_i16(proto, i16_val);
    thrift_protocol_write_i32(proto, i32_val);
    thrift_protocol_write_i64(proto, i64_val);
    thrift_protocol_write_double(proto, d_val);
    thrift_protocol_write_bool(proto, bool_val);
    thrift_protocol_write_string(proto, str);
    thrift_protocol_free(proto);

    thrift_memory_transport_reset(raw);
    if (thrift_compact_protocol_new(raw, &proto) != THRIFT_STATUS_OK) {
        thrift_memory_transport_free(raw);
        return 1;
    }
    int16_t ri16; int32_t ri32; int64_t ri64; double rd; int8_t rb;
    const char *rs = NULL;

    if (thrift_protocol_read_i16(proto, &ri16) <= 0) goto fail;
    if (thrift_protocol_read_i32(proto, &ri32) <= 0) goto fail;
    if (thrift_protocol_read_i64(proto, &ri64) <= 0) goto fail;
    if (thrift_protocol_read_double(proto, &rd) <= 0) goto fail;
    if (thrift_protocol_read_bool(proto, &rb) <= 0) goto fail;
    if (thrift_protocol_read_string(proto, &rs) <= 0) goto fail;

    if (ri16 != i16_val || ri32 != i32_val || ri64 != i64_val ||
        fabs(rd - d_val) > 1e-10 || rb != bool_val || strcmp(rs, str) != 0) {
        fprintf(stderr, "FAIL: types mismatch (compact)\n");
        goto fail;
    }

    fprintf(stdout, "PASS: test_types_compact\n");
    thrift_protocol_free(proto);
    thrift_memory_transport_free(raw);
    return 0;

fail:
    fprintf(stderr, "FAIL: read error (compact)\n");
    thrift_protocol_free(proto);
    thrift_memory_transport_free(raw);
    return 1;
}

/* --- test_collections --- */
static int test_collections(void)
{
    thrift_transport_t *raw = NULL;
    if (thrift_memory_transport_new(&raw) != THRIFT_STATUS_OK)
        return 1;

    int32_t list_vals[] = {1, 2, 3, -2, 5};
    int list_len = 5;
    int32_t set_vals[] = {-10, 20, 30};
    int set_len = 3;
    const char *keys[] = {"a", "b", "c"};
    const char *vals[] = {"1", "2", "3"};
    int map_len = 3;
    int32_t mkeys[] = {100, 200, 300};
    int32_t mvals[] = {1, 2, 3};
    int mmap_len = 3;

    thrift_protocol_t *proto = NULL;
    if (thrift_binary_protocol_new(raw, &proto) != THRIFT_STATUS_OK) {
        thrift_memory_transport_free(raw);
        return 1;
    }

    thrift_protocol_write_list_begin(proto, T_I32, list_len);
    for (int i = 0; i < list_len; i++)
        thrift_protocol_write_i32(proto, list_vals[i]);
    thrift_protocol_write_list_end(proto);

    thrift_protocol_write_set_begin(proto, T_I32, set_len);
    for (int i = 0; i < set_len; i++)
        thrift_protocol_write_i32(proto, set_vals[i]);
    thrift_protocol_write_set_end(proto);

    thrift_protocol_write_map_begin(proto, T_STRING, T_STRING, map_len);
    for (int i = 0; i < map_len; i++) {
        thrift_protocol_write_string(proto, keys[i]);
        thrift_protocol_write_string(proto, vals[i]);
    }
    thrift_protocol_write_map_end(proto);

    thrift_protocol_write_map_begin(proto, T_I32, T_I32, mmap_len);
    for (int i = 0; i < mmap_len; i++) {
        thrift_protocol_write_i32(proto, mkeys[i]);
        thrift_protocol_write_i32(proto, mvals[i]);
    }
    thrift_protocol_write_map_end(proto);

    thrift_protocol_free(proto);

    /* Read back */
    thrift_memory_transport_reset(raw);
    if (thrift_binary_protocol_new(raw, &proto) != THRIFT_STATUS_OK) {
        thrift_memory_transport_free(raw);
        return 1;
    }

    /* Read list */
    t_type_t elem_type; size_t elem_count;
    if (thrift_protocol_read_list_begin(proto, &elem_type, &elem_count) <= 0) goto fail;
    if (elem_type != T_I32 || elem_count != list_len) goto fail;
    for (int i = 0; i < list_len; i++) {
        int32_t v = 0;
        if (thrift_protocol_read_i32(proto, &v) <= 0) goto fail;
        if (v != list_vals[i]) { fprintf(stderr, "FAIL: list[%d] mismatch\n", i); goto fail; }
    }
    thrift_protocol_read_list_end(proto);

    /* Read set */
    if (thrift_protocol_read_set_begin(proto, &elem_type, &elem_count) <= 0) goto fail;
    if (elem_type != T_I32 || elem_count != set_len) goto fail;
    for (int i = 0; i < set_len; i++) {
        int32_t v = 0;
        if (thrift_protocol_read_i32(proto, &v) <= 0) goto fail;
        (void)v;
    }
    thrift_protocol_read_set_end(proto);

    /* Read map<string,string> */
    t_type_t key_type, val_type;
    if (thrift_protocol_read_map_begin(proto, &key_type, &val_type, &elem_count) <= 0) goto fail;
    if (key_type != T_STRING || val_type != T_STRING || elem_count != map_len) goto fail;
    for (int i = 0; i < map_len; i++) {
        const char *k = NULL, *v = NULL;
        if (thrift_protocol_read_string(proto, &k) <= 0) goto fail;
        if (thrift_protocol_read_string(proto, &v) <= 0) goto fail;
        if (strcmp(k, keys[i]) != 0 || strcmp(v, vals[i]) != 0) {
            fprintf(stderr, "FAIL: map[%d] mismatch\n", i);
            goto fail;
        }
        free((void *)k);
        free((void *)v);
    }
    thrift_protocol_read_map_end(proto);

    /* Read map<i32,i32> */
    if (thrift_protocol_read_map_begin(proto, &key_type, &val_type, &elem_count) <= 0) goto fail;
    if (key_type != T_I32 || val_type != T_I32 || elem_count != mmap_len) goto fail;
    for (int i = 0; i < mmap_len; i++) {
        int32_t k = 0, v = 0;
        if (thrift_protocol_read_i32(proto, &k) <= 0) goto fail;
        if (thrift_protocol_read_i32(proto, &v) <= 0) goto fail;
        if (k != mkeys[i] || v != mvals[i]) {
            fprintf(stderr, "FAIL: imap[%d] mismatch\n", i);
            goto fail;
        }
    }
    thrift_protocol_read_map_end(proto);

    fprintf(stdout, "PASS: test_collections\n");
    thrift_protocol_free(proto);
    thrift_memory_transport_free(raw);
    return 0;

fail:
    fprintf(stderr, "FAIL: collection read error\n");
    thrift_protocol_free(proto);
    thrift_memory_transport_free(raw);
    return 1;
}

/* --- test_nested_collections --- */
static int test_nested_collections(void)
{
    thrift_transport_t *raw = NULL;
    if (thrift_memory_transport_new(&raw) != THRIFT_STATUS_OK)
        return 1;

    int32_t outer_keys[] = {1, 2};
    int32_t inner_keys[] = {10, 20, 30};
    int32_t inner_vals[] = {100, 200, 300};
    int outer_len = 2, inner_len = 3;

    thrift_protocol_t *proto = NULL;
    if (thrift_binary_protocol_new(raw, &proto) != THRIFT_STATUS_OK) {
        thrift_memory_transport_free(raw);
        return 1;
    }

    thrift_protocol_write_map_begin(proto, T_I32, T_MAP, outer_len);
    for (int i = 0; i < outer_len; i++) {
        thrift_protocol_write_i32(proto, outer_keys[i]);
        thrift_protocol_write_map_begin(proto, T_I32, T_I32, inner_len);
        for (int j = 0; j < inner_len; j++) {
            thrift_protocol_write_i32(proto, inner_keys[j]);
            thrift_protocol_write_i32(proto, inner_vals[j] * (i + 1));
        }
        thrift_protocol_write_map_end(proto);
    }
    thrift_protocol_write_map_end(proto);

    int32_t inner_set1[] = {1, 2, 3};
    int32_t inner_set2[] = {4, 5, 6};
    int set1_len = 3, set2_len = 3;
    int outer_list_len = 2;

    thrift_protocol_write_list_begin(proto, T_SET, outer_list_len);
    thrift_protocol_write_set_begin(proto, T_I32, set1_len);
    for (int j = 0; j < set1_len; j++)
        thrift_protocol_write_i32(proto, inner_set1[j]);
    thrift_protocol_write_set_end(proto);
    thrift_protocol_write_set_begin(proto, T_I32, set2_len);
    for (int j = 0; j < set2_len; j++)
        thrift_protocol_write_i32(proto, inner_set2[j]);
    thrift_protocol_write_set_end(proto);
    thrift_protocol_write_list_end(proto);

    thrift_protocol_free(proto);

    /* Read back */
    thrift_memory_transport_reset(raw);
    if (thrift_binary_protocol_new(raw, &proto) != THRIFT_STATUS_OK) {
        thrift_memory_transport_free(raw);
        return 1;
    }

    t_type_t kt, vt; size_t ocount;
    if (thrift_protocol_read_map_begin(proto, &kt, &vt, &ocount) <= 0) goto fail;
    if (kt != T_I32 || vt != T_MAP || ocount != outer_len) goto fail;
    for (int i = 0; i < outer_len; i++) {
        int32_t ok = 0;
        if (thrift_protocol_read_i32(proto, &ok) <= 0) goto fail;
        if (ok != outer_keys[i]) goto fail;
        if (thrift_protocol_read_map_begin(proto, &kt, &vt, &ocount) <= 0) goto fail;
        if (kt != T_I32 || vt != T_I32 || ocount != inner_len) goto fail;
        for (int j = 0; j < inner_len; j++) {
            int32_t ik = 0, iv = 0;
            if (thrift_protocol_read_i32(proto, &ik) <= 0) goto fail;
            if (thrift_protocol_read_i32(proto, &iv) <= 0) goto fail;
            if (ik != inner_keys[j] || iv != inner_vals[j] * (i + 1)) goto fail;
        }
        thrift_protocol_read_map_end(proto);
    }
    thrift_protocol_read_map_end(proto);

    if (thrift_protocol_read_list_begin(proto, &kt, &ocount) <= 0) goto fail;
    if (kt != T_SET || ocount != outer_list_len) goto fail;
    if (thrift_protocol_read_set_begin(proto, &kt, &ocount) <= 0) goto fail;
    if (kt != T_I32 || ocount != set1_len) goto fail;
    for (int j = 0; j < set1_len; j++) {
        int32_t v = 0;
        if (thrift_protocol_read_i32(proto, &v) <= 0) goto fail;
        (void)v;
    }
    thrift_protocol_read_set_end(proto);
    if (thrift_protocol_read_set_begin(proto, &kt, &ocount) <= 0) goto fail;
    if (kt != T_I32 || ocount != set2_len) goto fail;
    for (int j = 0; j < set2_len; j++) {
        int32_t v = 0;
        if (thrift_protocol_read_i32(proto, &v) <= 0) goto fail;
        (void)v;
    }
    thrift_protocol_read_set_end(proto);
    thrift_protocol_read_list_end(proto);

    fprintf(stdout, "PASS: test_nested_collections\n");
    thrift_protocol_free(proto);
    thrift_memory_transport_free(raw);
    return 0;

fail:
    fprintf(stderr, "FAIL: nested collection read error\n");
    thrift_protocol_free(proto);
    thrift_memory_transport_free(raw);
    return 1;
}

/* --- test_binary_data --- */
static int test_binary_data(void)
{
    thrift_transport_t *raw = NULL;
    if (thrift_memory_transport_new(&raw) != THRIFT_STATUS_OK)
        return 1;

    uint8_t data[128];
    for (int i = 0; i < 128; i++)
        data[i] = (uint8_t)(i - 128);
    int datalen = 128;

    thrift_protocol_t *proto = NULL;
    if (thrift_binary_protocol_new(raw, &proto) != THRIFT_STATUS_OK) {
        thrift_memory_transport_free(raw);
        return 1;
    }

    int w = thrift_protocol_write_binary(proto, data, datalen);
    if (w <= 0) { fprintf(stderr, "FAIL: write_binary\n"); return 1; }
    thrift_protocol_free(proto);

    thrift_memory_transport_reset(raw);
    if (thrift_binary_protocol_new(raw, &proto) != THRIFT_STATUS_OK) {
        thrift_memory_transport_free(raw);
        return 1;
    }
    const uint8_t *buf = NULL;
    int nbytes = thrift_protocol_read_binary(proto, &buf);
    if (nbytes <= 0) goto fail;
    int actual_len = nbytes - 4;  // 4 bytes = length prefix
    if (actual_len != datalen) { fprintf(stderr, "FAIL: len %d != %d\n", actual_len, datalen); goto fail; }
    for (int i = 0; i < datalen; i++) {
        if (buf[i] != data[i]) {
            fprintf(stderr, "FAIL: binary[%d] %d != %d\n", i, buf[i], data[i]);
            goto fail;
        }
    }

    fprintf(stdout, "PASS: test_binary_data\n");
    thrift_protocol_free(proto);
    thrift_memory_transport_free(raw);
    return 0;

fail:
    fprintf(stderr, "FAIL: binary read error\n");
    thrift_protocol_free(proto);
    thrift_memory_transport_free(raw);
    return 1;
}

/* --- test_enum --- */
static int test_enum(void)
{
    thrift_transport_t *raw = NULL;
    if (thrift_memory_transport_new(&raw) != THRIFT_STATUS_OK)
        return 1;

    int32_t enum_vals[] = {1, 2, 3, 5, 8};
    int len = 5;

    thrift_protocol_t *proto = NULL;
    if (thrift_binary_protocol_new(raw, &proto) != THRIFT_STATUS_OK) {
        thrift_memory_transport_free(raw);
        return 1;
    }
    for (int i = 0; i < len; i++)
        thrift_protocol_write_i32(proto, enum_vals[i]);
    thrift_protocol_free(proto);

    thrift_memory_transport_reset(raw);
    if (thrift_binary_protocol_new(raw, &proto) != THRIFT_STATUS_OK) {
        thrift_memory_transport_free(raw);
        return 1;
    }
    for (int i = 0; i < len; i++) {
        int32_t v = 0;
        if (thrift_protocol_read_i32(proto, &v) <= 0) goto fail;
        if (v != enum_vals[i]) { fprintf(stderr, "FAIL: enum[%d] mismatch\n", i); goto fail; }
    }

    fprintf(stdout, "PASS: test_enum\n");
    thrift_protocol_free(proto);
    thrift_memory_transport_free(raw);
    return 0;

fail:
    fprintf(stderr, "FAIL: enum read error\n");
    thrift_protocol_free(proto);
    thrift_memory_transport_free(raw);
    return 1;
}

/* --- test_struct --- */
static int test_struct(void)
{
    thrift_transport_t *raw = NULL;
    if (thrift_memory_transport_new(&raw) != THRIFT_STATUS_OK)
        return 1;

    const char *string_thing = "test string";
    int8_t  byte_thing = 42;
    int32_t i32_thing = -12345;
    int64_t i64_thing = 0xDEADBEEFC0FFEE;

    thrift_protocol_t *proto = NULL;
    if (thrift_binary_protocol_new(raw, &proto) != THRIFT_STATUS_OK) {
        thrift_memory_transport_free(raw);
        return 1;
    }

    thrift_protocol_write_struct_begin(proto, "Xtruct");
    thrift_protocol_write_field_begin(proto, "string_thing", T_STRING, 1);
    thrift_protocol_write_string(proto, string_thing);
    thrift_protocol_write_field_end(proto);
    thrift_protocol_write_field_begin(proto, "byte_thing", T_BYTE, 4);
    thrift_protocol_write_byte(proto, byte_thing);
    thrift_protocol_write_field_end(proto);
    thrift_protocol_write_field_begin(proto, "i32_thing", T_I32, 9);
    thrift_protocol_write_i32(proto, i32_thing);
    thrift_protocol_write_field_end(proto);
    thrift_protocol_write_field_begin(proto, "i64_thing", T_I64, 11);
    thrift_protocol_write_i64(proto, i64_thing);
    thrift_protocol_write_field_end(proto);
    thrift_protocol_write_field_stop(proto);
    thrift_protocol_write_struct_end(proto);
    thrift_protocol_free(proto);

    /* Read back */
    thrift_memory_transport_reset(raw);
    if (thrift_binary_protocol_new(raw, &proto) != THRIFT_STATUS_OK) {
        thrift_memory_transport_free(raw);
        return 1;
    }
    const char *rs = NULL;
    int8_t  rb = 0; int32_t ri32 = 0; int64_t ri64 = 0;

    thrift_protocol_read_struct_begin(proto, NULL);

    t_type_t ft; int16_t fid;
    while (1) {
        int r = thrift_protocol_read_field_begin(proto, NULL, &ft, &fid);
        if (r <= 0 || ft == T_STOP) break;
        if (fid == 1 && ft == T_STRING) {
            if (thrift_protocol_read_string(proto, &rs) <= 0) goto fail;
        } else if (fid == 4 && ft == T_BYTE) {
            if (thrift_protocol_read_byte(proto, &rb) <= 0) goto fail;
        } else if (fid == 9 && ft == T_I32) {
            if (thrift_protocol_read_i32(proto, &ri32) <= 0) goto fail;
        } else if (fid == 11 && ft == T_I64) {
            if (thrift_protocol_read_i64(proto, &ri64) <= 0) goto fail;
        } else {
            thrift_protocol_skip(proto, ft);
        }
        thrift_protocol_read_field_end(proto);
    }
    thrift_protocol_read_struct_end(proto);

    if (rs == NULL || strcmp(rs, string_thing) != 0 || rb != byte_thing ||
        ri32 != i32_thing || ri64 != i64_thing) {
        fprintf(stderr, "FAIL: struct read mismatch\n");
        goto fail;
    }

    fprintf(stdout, "PASS: test_struct\n");
    thrift_protocol_free(proto);
    thrift_memory_transport_free(raw);
    return 0;

fail:
    fprintf(stderr, "FAIL: struct read error\n");
    thrift_protocol_free(proto);
    thrift_memory_transport_free(raw);
    return 1;
}

/* --- test_struct_nest --- */
static int test_struct_nest(void)
{
    thrift_transport_t *raw = NULL;
    if (thrift_memory_transport_new(&raw) != THRIFT_STATUS_OK)
        return 1;

    const char *inner_str = "nested";
    int8_t  inner_byte = 10;
    int32_t inner_i32 = 500;
    int64_t inner_i64 = 0x123456789ABCDEF;

    thrift_protocol_t *proto = NULL;
    if (thrift_binary_protocol_new(raw, &proto) != THRIFT_STATUS_OK) {
        thrift_memory_transport_free(raw);
        return 1;
    }

    thrift_protocol_write_struct_begin(proto, "Xtruct2");
    thrift_protocol_write_field_begin(proto, "byte_thing", T_BYTE, 1);
    thrift_protocol_write_byte(proto, (int8_t)7);
    thrift_protocol_write_field_end(proto);

    thrift_protocol_write_field_begin(proto, "struct_thing", T_STRUCT, 2);
    thrift_protocol_write_struct_begin(proto, "Xtruct");
    thrift_protocol_write_field_begin(proto, NULL, T_STRING, 1);
    thrift_protocol_write_string(proto, inner_str);
    thrift_protocol_write_field_end(proto);
    thrift_protocol_write_field_begin(proto, NULL, T_BYTE, 4);
    thrift_protocol_write_byte(proto, inner_byte);
    thrift_protocol_write_field_end(proto);
    thrift_protocol_write_field_begin(proto, NULL, T_I32, 9);
    thrift_protocol_write_i32(proto, inner_i32);
    thrift_protocol_write_field_end(proto);
    thrift_protocol_write_field_begin(proto, NULL, T_I64, 11);
    thrift_protocol_write_i64(proto, inner_i64);
    thrift_protocol_write_field_end(proto);
    thrift_protocol_write_field_stop(proto);
    thrift_protocol_write_struct_end(proto);
    thrift_protocol_write_field_end(proto);

    thrift_protocol_write_field_begin(proto, "i32_thing", T_I32, 3);
    thrift_protocol_write_i32(proto, 999);
    thrift_protocol_write_field_end(proto);

    thrift_protocol_write_field_stop(proto);
    thrift_protocol_write_struct_end(proto);
    thrift_protocol_free(proto);

    /* Read back */
    thrift_memory_transport_reset(raw);
    if (thrift_binary_protocol_new(raw, &proto) != THRIFT_STATUS_OK) {
        thrift_memory_transport_free(raw);
        return 1;
    }
    int8_t  rb = 0, rib = 0; int32_t ri32_outer = 0, ri32_inner = 0;
    int64_t ri64_inner = 0;
    const char *rs_inner = NULL;

    thrift_protocol_read_struct_begin(proto, NULL);
    t_type_t ft; int16_t fid;
    while (1) {
        int r = thrift_protocol_read_field_begin(proto, NULL, &ft, &fid);
        if (r <= 0 || ft == T_STOP) break;
        if (fid == 1 && ft == T_BYTE) {
            if (thrift_protocol_read_byte(proto, &rb) <= 0) goto fail;
        } else if (fid == 2 && ft == T_STRUCT) {
            thrift_protocol_read_struct_begin(proto, NULL);
            while (1) {
                int r2 = thrift_protocol_read_field_begin(proto, NULL, &ft, &fid);
                if (r2 <= 0 || ft == T_STOP) break;
                if (fid == 1 && ft == T_STRING) {
                    if (thrift_protocol_read_string(proto, &rs_inner) <= 0) goto fail;
                } else if (fid == 4 && ft == T_BYTE) {
                    if (thrift_protocol_read_byte(proto, &rib) <= 0) goto fail;
                } else if (fid == 9 && ft == T_I32) {
                    if (thrift_protocol_read_i32(proto, &ri32_inner) <= 0) goto fail;
                } else if (fid == 11 && ft == T_I64) {
                    if (thrift_protocol_read_i64(proto, &ri64_inner) <= 0) goto fail;
                } else {
                    thrift_protocol_skip(proto, ft);
                }
                thrift_protocol_read_field_end(proto);
            }
            thrift_protocol_read_struct_end(proto);
        } else if (fid == 3 && ft == T_I32) {
            if (thrift_protocol_read_i32(proto, &ri32_outer) <= 0) goto fail;
        } else {
            thrift_protocol_skip(proto, ft);
        }
        thrift_protocol_read_field_end(proto);
    }
    thrift_protocol_read_struct_end(proto);

    if (rb != 7 || rib != inner_byte || ri32_outer != 999 || ri32_inner != inner_i32 ||
        ri64_inner != inner_i64 || rs_inner == NULL || strcmp(rs_inner, inner_str) != 0) {
        fprintf(stderr, "FAIL: nested struct mismatch\n");
        goto fail;
    }

    fprintf(stdout, "PASS: test_struct_nest\n");
    thrift_protocol_free(proto);
    thrift_memory_transport_free(raw);
    return 0;

fail:
    fprintf(stderr, "FAIL: nested struct read error\n");
    thrift_protocol_free(proto);
    thrift_memory_transport_free(raw);
    return 1;
}

/* --- test_framed --- */
static int test_framed(void)
{
    thrift_transport_t *raw = NULL;
    if (thrift_memory_transport_new(&raw) != THRIFT_STATUS_OK) return 1;

    thrift_transport_t *framed = NULL;
    if (thrift_framed_transport_new(raw, &framed) != THRIFT_STATUS_OK) {
        thrift_transport_free(raw);
        return 1;
    }

    const char *msg1 = "frame test one";
    const char *msg2 = "frame test two";

    thrift_protocol_t *proto = NULL;
    if (thrift_binary_protocol_new(framed, &proto) != THRIFT_STATUS_OK) {
        thrift_framed_transport_free(framed);
        return 1;
    }
    thrift_protocol_write_string(proto, msg1);
    thrift_transport_flush(framed);
    thrift_protocol_write_string(proto, msg2);
    thrift_transport_flush(framed);
    thrift_protocol_free(proto);

    /* Read back via fresh transports */
    size_t sz = 0;
    const uint8_t *buf_data = thrift_memory_transport_get_buffer(raw, &sz);
    if (sz == 0) { fprintf(stderr, "FAIL: framed empty\n"); return 1; }

    thrift_transport_t *raw2 = NULL;
    if (thrift_memory_transport_new(&raw2) != THRIFT_STATUS_OK) {
        thrift_framed_transport_free(framed);
        return 1;
    }

    size_t bw = 0;
    if (thrift_transport_write(raw2, buf_data, sz, &bw) != THRIFT_STATUS_OK || bw != sz) {
        thrift_memory_transport_free(raw2);
        thrift_framed_transport_free(framed);
        return 1;
    }
    thrift_memory_transport_reset(raw2);

    thrift_transport_t *framed2 = NULL;
    if (thrift_framed_transport_new(raw2, &framed2) != THRIFT_STATUS_OK) {
        thrift_memory_transport_free(raw2);
        thrift_framed_transport_free(framed);
        return 1;
    }

    {
        thrift_protocol_t *proto = NULL;
        if (thrift_binary_protocol_new(framed2, &proto) != THRIFT_STATUS_OK) {
            thrift_framed_transport_free(framed2);
            return 1;
        }
        const char *r1 = NULL, *r2 = NULL;
        if (thrift_protocol_read_string(proto, &r1) <= 0) goto fail;
        if (strcmp(r1, msg1) != 0) goto fail;
        if (thrift_protocol_read_string(proto, &r2) <= 0) goto fail;
        if (strcmp(r2, msg2) != 0) goto fail;
        thrift_protocol_free(proto);
    }

    fprintf(stdout, "PASS: test_framed\n");
    thrift_framed_transport_free(framed2);
    thrift_framed_transport_free(framed);
    return 0;

fail:
    fprintf(stderr, "FAIL: framed read error\n");
    thrift_framed_transport_free(framed);
    return 1;
}

/* --- test_dispatch_roundtrip --- */

/* Simple echo handler — reads i32 field 1, writes it back as success */
static int echo_handler(thrift_protocol_t *in, thrift_protocol_t *out)
{
    const char *aname = NULL;
    thrift_protocol_read_struct_begin(in, &aname);
    if (aname) free((void *)aname);

    while (1) {
        t_type_t ft = T_STOP;
        int16_t fid = 0;
        int r = thrift_protocol_read_field_begin(in, NULL, &ft, &fid);
        if (r <= 0 || ft == T_STOP) break;
        if (fid == 1 && ft == T_I32) {
            int32_t val = 0;
            thrift_protocol_read_i32(in, &val);
            /* Write result field 0 = success */
            thrift_protocol_write_field_begin(out, NULL, T_I32, 0);
            thrift_protocol_write_i32(out, val);
            thrift_protocol_write_field_end(out);
        } else {
            thrift_protocol_skip(in, ft);
        }
        thrift_protocol_read_field_end(in);
    }
    thrift_protocol_read_struct_end(in);
    return 0;
}

static int test_dispatch_roundtrip(void)
{
    thrift_dispatch_method_t methods[] = {
        { "Echo", echo_handler },
        { "EchoMulti", NULL },
        { NULL, NULL },
    };

    thrift_processor_t *processor = NULL;
    if (thrift_dispatch_processor_new(methods, 2, &processor) != THRIFT_STATUS_OK) {
        fprintf(stderr, "FAIL: create dispatch processor\n");
        return 1;
    }

    thrift_transport_t *raw = NULL;
    if (thrift_memory_transport_new(&raw) != THRIFT_STATUS_OK) {
        fprintf(stderr, "FAIL: create memory transport\n");
        thrift_dispatch_processor_free(processor);
        return 1;
    }

    {
        thrift_protocol_t *wp = NULL;
        if (thrift_binary_protocol_new(raw, &wp) != THRIFT_STATUS_OK) {
            thrift_memory_transport_free(raw);
            thrift_dispatch_processor_free(processor);
            return 1;
        }

        int w = thrift_protocol_write_message_begin(wp, "Echo", T_CALL, 1);
        if (w < 0) goto fail;

        thrift_protocol_write_struct_begin(wp, "Echo_args");
        thrift_protocol_write_field_begin(wp, NULL, T_I32, 1);
        thrift_protocol_write_i32(wp, 42);
        thrift_protocol_write_field_end(wp);
        thrift_protocol_write_field_stop(wp);
        thrift_protocol_write_struct_end(wp);

        thrift_protocol_write_message_end(wp);
        thrift_protocol_free(wp);
    }

    thrift_memory_transport_reset(raw);
    thrift_protocol_t *pi = NULL;
    if (thrift_binary_protocol_new(raw, &pi) != THRIFT_STATUS_OK) {
        thrift_memory_transport_free(raw);
        thrift_dispatch_processor_free(processor);
        return 1;
    }

    thrift_protocol_t *po = NULL;
    if (thrift_binary_protocol_new(raw, &po) != THRIFT_STATUS_OK) {
        thrift_binary_protocol_free(pi);
        thrift_memory_transport_free(raw);
        thrift_dispatch_processor_free(processor);
        return 1;
    }

    int r = thrift_processor_process(processor, pi, po, NULL);
    if (r < 0) {
        fprintf(stderr, "FAIL: processor returned %d\n", r);
        goto fail;
    }

    {
        const char *name = NULL;
        t_message_type_t mtype = (t_message_type_t)0;
        int32_t seq = 0;
        if (thrift_protocol_read_message_begin(po, &name, &mtype, &seq) <= 0) goto fail;
        if (strcmp(name, "Echo") != 0) goto fail;
        if (mtype != T_REPLY) goto fail;
        if (seq != 1) goto fail;

        const char *rname = NULL;
        thrift_protocol_read_struct_begin(po, &rname);
        if (rname) free((void *)rname);

        t_type_t ft; int16_t fid;
        int32_t result = 0;
        while (1) {
            int r2 = thrift_protocol_read_field_begin(po, NULL, &ft, &fid);
            if (r2 <= 0 || ft == T_STOP) break;
            if (fid == 0 && ft == T_I32) {
                if (thrift_protocol_read_i32(po, &result) <= 0) goto fail;
            } else {
                thrift_protocol_skip(po, ft);
            }
            thrift_protocol_read_field_end(po);
        }
        thrift_protocol_read_struct_end(po);

        if (result != 42) {
            fprintf(stderr, "FAIL: expected 42, got %d\n", result);
            goto fail;
        }

        thrift_protocol_read_message_end(po);
    }

    fprintf(stdout, "PASS: test_dispatch_roundtrip\n");
    thrift_binary_protocol_free(po);
    thrift_binary_protocol_free(pi);
    thrift_memory_transport_free(raw);
    thrift_dispatch_processor_free(processor);
    return 0;

fail:
    fprintf(stderr, "FAIL: dispatch roundtrip error\n");
    thrift_binary_protocol_free(po);
    thrift_binary_protocol_free(pi);
    thrift_memory_transport_free(raw);
    thrift_dispatch_processor_free(processor);
    return 1;
}

/* --- main --- */
int main(void)
{
    int failures = 0;

    failures += test_types_binary();
    failures += test_types_compact();
    failures += test_collections();
    failures += test_nested_collections();
    failures += test_binary_data();
    failures += test_enum();
    failures += test_struct();
    failures += test_struct_nest();
    failures += test_framed();
    failures += test_dispatch_roundtrip();

    int total = 10;
    if (failures == 0) {
        fprintf(stdout, "\nAll tests passed (%d/%d)\n", total, total);
    } else {
        fprintf(stderr, "\n%d/%d tests failed\n", failures, total);
    }

    return failures > 0 ? 1 : 0;
}
