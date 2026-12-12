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
#include "thrift/c_c11/protocol/thrift_protocol_compact.h"

#include <stdlib.h>
#include <string.h>
#include <stdio.h>

static int test_compact_write_read_i32(void)
{
    thrift_transport_t *raw = NULL;
    if (thrift_memory_transport_new(&raw) != THRIFT_STATUS_OK)
        return 1;

    thrift_protocol_t *proto = NULL;
    if (thrift_compact_protocol_new(raw, &proto) != THRIFT_STATUS_OK) {
        thrift_transport_free(raw);
        return 1;
    }

    int32_t write_val = 42;
    int w = thrift_protocol_write_i32(proto, write_val);
    if (w < 0) {
        thrift_protocol_free(proto);
        thrift_transport_free(raw);
        return 1;
    }

    thrift_memory_transport_reset(raw);

    thrift_protocol_t *proto_in = NULL;
    if (thrift_compact_protocol_new(raw, &proto_in) != THRIFT_STATUS_OK) {
        thrift_protocol_free(proto);
        thrift_transport_free(raw);
        return 1;
    }

    int32_t value = 0;
    int r = thrift_protocol_read_i32(proto_in, &value);
    thrift_protocol_free(proto_in);
    thrift_protocol_free(proto);
    thrift_transport_free(raw);

    if (r < 0 || value != 42) {
        fprintf(stderr, "FAIL: compact read_i32 returned %d, value=%d\n",
                r, (int)value);
        return 1;
    }

    fprintf(stdout, "PASS: test_compact_write_read_i32\n");
    return 0;
}

static int test_compact_write_read_i64(void)
{
    thrift_transport_t *raw = NULL;
    if (thrift_memory_transport_new(&raw) != THRIFT_STATUS_OK)
        return 1;

    thrift_protocol_t *proto = NULL;
    if (thrift_compact_protocol_new(raw, &proto) != THRIFT_STATUS_OK) {
        thrift_transport_free(raw);
        return 1;
    }

    int64_t write_val = -100;
    int w = thrift_protocol_write_i64(proto, write_val);
    if (w < 0) {
        thrift_protocol_free(proto);
        thrift_transport_free(raw);
        return 1;
    }

    thrift_memory_transport_reset(raw);

    thrift_protocol_t *proto_in = NULL;
    if (thrift_compact_protocol_new(raw, &proto_in) != THRIFT_STATUS_OK) {
        thrift_protocol_free(proto);
        thrift_transport_free(raw);
        return 1;
    }

    int64_t value = 0;
    int r = thrift_protocol_read_i64(proto_in, &value);
    thrift_protocol_free(proto_in);
    thrift_protocol_free(proto);
    thrift_transport_free(raw);

    if (r < 0 || value != -100) {
        fprintf(stderr, "FAIL: compact read_i64 returned %d, value=%lld\n",
                r, (long long)value);
        return 1;
    }

    fprintf(stdout, "PASS: test_compact_write_read_i64\n");
    return 0;
}

static int test_compact_write_read_string(void)
{
    thrift_transport_t *raw = NULL;
    if (thrift_memory_transport_new(&raw) != THRIFT_STATUS_OK)
        return 1;

    thrift_protocol_t *proto = NULL;
    if (thrift_compact_protocol_new(raw, &proto) != THRIFT_STATUS_OK) {
        thrift_transport_free(raw);
        return 1;
    }

    const char *test_str = "hello compact";
    int w = thrift_protocol_write_string(proto, test_str);
    if (w < 0) {
        thrift_protocol_free(proto);
        thrift_transport_free(raw);
        return 1;
    }

    thrift_memory_transport_reset(raw);

    thrift_protocol_t *proto_in = NULL;
    if (thrift_compact_protocol_new(raw, &proto_in) != THRIFT_STATUS_OK) {
        thrift_protocol_free(proto);
        thrift_transport_free(raw);
        return 1;
    }

    const char *read_str = NULL;
    int r = thrift_protocol_read_string(proto_in, &read_str);
    thrift_protocol_free(proto_in);
    thrift_protocol_free(proto);
    thrift_transport_free(raw);

    if (r < 0 || read_str == NULL || strcmp(read_str, test_str) != 0) {
        fprintf(stderr, "FAIL: compact read_string returned %d\n", r);
        free((void *)read_str);
        return 1;
    }

    free((void *)read_str);
    fprintf(stdout, "PASS: test_compact_write_read_string\n");
    return 0;
}

static int test_compact_write_read_bool(void)
{
    thrift_transport_t *raw = NULL;
    if (thrift_memory_transport_new(&raw) != THRIFT_STATUS_OK)
        return 1;

    thrift_protocol_t *proto = NULL;
    if (thrift_compact_protocol_new(raw, &proto) != THRIFT_STATUS_OK) {
        thrift_transport_free(raw);
        return 1;
    }

    int8_t vals[] = {0, 1, -1, 42};
    int8_t expected[] = {0, 1, 1, 1};

    int i;
    for (i = 0; i < 4; i++) {
        int w = thrift_protocol_write_bool(proto, vals[i]);
        if (w < 0) {
            thrift_protocol_free(proto);
            thrift_transport_free(raw);
            return 1;
        }
    }

    thrift_memory_transport_reset(raw);

    thrift_protocol_t *proto_in = NULL;
    if (thrift_compact_protocol_new(raw, &proto_in) != THRIFT_STATUS_OK) {
        thrift_protocol_free(proto);
        thrift_transport_free(raw);
        return 1;
    }

    int i2;
    for (i2 = 0; i2 < 4; i2++) {
        int8_t value = 0;
        int r = thrift_protocol_read_bool(proto_in, &value);
        if (r < 0 || value != expected[i2]) {
            fprintf(stderr, "FAIL: compact bool[%d] expected %d, got %d (read=%d)\n",
                    i2, expected[i2], value, r);
            thrift_protocol_free(proto_in);
            thrift_protocol_free(proto);
            thrift_transport_free(raw);
            return 1;
        }
    }

    thrift_protocol_free(proto_in);
    thrift_protocol_free(proto);
    thrift_transport_free(raw);

    fprintf(stdout, "PASS: test_compact_write_read_bool\n");
    return 0;
}

static int test_compact_struct_field_header(void)
{
    thrift_transport_t *raw = NULL;
    if (thrift_memory_transport_new(&raw) != THRIFT_STATUS_OK)
        return 1;

    thrift_protocol_t *proto = NULL;
    if (thrift_compact_protocol_new(raw, &proto) != THRIFT_STATUS_OK) {
        thrift_transport_free(raw);
        return 1;
    }

    thrift_protocol_write_struct_begin(proto, "TestStruct");
    thrift_protocol_write_field_begin(proto, NULL, T_I16, 1);
    thrift_protocol_write_i16(proto, 100);
    thrift_protocol_write_field_end(proto);
    thrift_protocol_write_field_begin(proto, NULL, T_STRING, 2);
    thrift_protocol_write_string(proto, "test");
    thrift_protocol_write_field_end(proto);
    thrift_protocol_write_field_stop(proto);
    thrift_protocol_write_struct_end(proto);

    thrift_memory_transport_reset(raw);

    thrift_protocol_t *proto_in = NULL;
    if (thrift_compact_protocol_new(raw, &proto_in) != THRIFT_STATUS_OK) {
        thrift_protocol_free(proto);
        thrift_transport_free(raw);
        return 1;
    }

    const char *name = NULL;
    thrift_protocol_read_struct_begin(proto_in, &name);
    if (name) free((void *)name);

    t_type_t ftype = (t_type_t)-1;
    int16_t fid = -1;
    int r = thrift_protocol_read_field_begin(proto_in, NULL, &ftype, &fid);
    if (r < 0 || fid != 1 || ftype != T_I16) {
        fprintf(stderr, "FAIL: compact field[0] expected id=1 type=T_I16, got id=%d type=%d\n",
                (int)fid, (int)ftype);
        thrift_protocol_free(proto_in);
        thrift_protocol_free(proto);
        thrift_transport_free(raw);
        return 1;
    }

    int16_t val = 0;
    thrift_protocol_read_i16(proto_in, &val);
    if (val != 100) {
        fprintf(stderr, "FAIL: compact struct field 1 expected 100, got %d\n", (int)val);
        thrift_protocol_free(proto_in);
        thrift_protocol_free(proto);
        thrift_transport_free(raw);
        return 1;
    }

    thrift_protocol_read_field_begin(proto_in, NULL, &ftype, &fid);
    if (fid != 2 || ftype != T_STRING) {
        fprintf(stderr, "FAIL: compact field[1] expected id=2 type=T_STRING, got id=%d type=%d\n",
                (int)fid, (int)ftype);
        thrift_protocol_free(proto_in);
        thrift_protocol_free(proto);
        thrift_transport_free(raw);
        return 1;
    }

    const char *s = NULL;
    thrift_protocol_read_string(proto_in, &s);
    if (strcmp(s, "test") != 0) {
        fprintf(stderr, "FAIL: compact struct field 2 string mismatch\n");
        free((void *)s);
        thrift_protocol_free(proto_in);
        thrift_protocol_free(proto);
        thrift_transport_free(raw);
        return 1;
    }
    free((void *)s);

    thrift_protocol_read_field_begin(proto_in, NULL, &ftype, &fid);
    if (ftype != T_STOP) {
        fprintf(stderr, "FAIL: compact field_stop expected T_STOP, got %d\n", (int)ftype);
        thrift_protocol_free(proto_in);
        thrift_protocol_free(proto);
        thrift_transport_free(raw);
        return 1;
    }

    thrift_protocol_free(proto_in);
    thrift_protocol_free(proto);
    thrift_transport_free(raw);

    fprintf(stdout, "PASS: test_compact_struct_field_header\n");
    return 0;
}

int main(void)
{
    int failures = 0;

    failures += test_compact_write_read_i32();
    failures += test_compact_write_read_i64();
    failures += test_compact_write_read_string();
    failures += test_compact_write_read_bool();
    failures += test_compact_struct_field_header();

    if (failures == 0) {
        fprintf(stdout, "\nAll compact tests passed (5/5)\n");
    } else {
        fprintf(stderr, "\n%d/5 compact tests failed\n", failures);
    }

    return failures > 0 ? 1 : 0;
}
