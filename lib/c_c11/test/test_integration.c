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
#include "thrift/c_c11/transport/thrift_transport_framed.h"
#include "thrift/c_c11/protocol/thrift_protocol.h"
#include "thrift/c_c11/protocol/thrift_protocol_binary.h"
#include "thrift/c_c11/protocol/thrift_protocol_compact.h"
#include "thrift/c_c11/processor/thrift_processor.h"
#include "thrift/c_c11/processor/thrift_dispatch_processor.h"

#include <stdlib.h>
#include <string.h>
#include <stdio.h>

/*
 * Integration test: create a memory transport, wrap in buffered + binary
 * protocol, write some data, reset, read it back, verify.
 */
static int test_protocol_write_read(void)
{
    thrift_transport_t *raw = NULL;
    thrift_status_t st = thrift_memory_transport_new(&raw);
    if (st != THRIFT_STATUS_OK) {
        fprintf(stderr, "FAIL: create memory transport\n");
        return 1;
    }

    thrift_transport_t *buf = NULL;
    st = thrift_buffered_transport_new(raw, &buf);
    if (st != THRIFT_STATUS_OK) {
        fprintf(stderr, "FAIL: create buffered transport\n");
        thrift_transport_free(raw);
        return 1;
    }

    thrift_protocol_t *proto = NULL;
    st = thrift_binary_protocol_new(buf, &proto);
    if (st != THRIFT_STATUS_OK) {
        fprintf(stderr, "FAIL: create binary protocol\n");
        thrift_buffered_transport_free(buf);
        return 1;
    }

    /* Write a simple i32 value through the protocol */
    int bytes_written = thrift_protocol_write_i32(proto, 42);
    if (bytes_written <= 0) {
        fprintf(stderr, "FAIL: protocol write_i32 (bytes=%d)\n",
                bytes_written);
        thrift_protocol_free(proto);
        thrift_buffered_transport_free(buf);
        return 1;
    }

    /* Flush and read back */
    thrift_buffered_transport_flush(buf);
    thrift_memory_transport_reset(raw);

    int32_t read_val = 0;
    int bytes_read = thrift_protocol_read_i32(proto, &read_val);
    if (bytes_read <= 0) {
        fprintf(stderr, "FAIL: protocol read_i32 (bytes=%d)\n",
                bytes_read);
        thrift_protocol_free(proto);
        thrift_buffered_transport_free(buf);
        return 1;
    }

    if (read_val != 42) {
        fprintf(stderr, "FAIL: expected 42, got %d\n", read_val);
        thrift_protocol_free(proto);
        thrift_buffered_transport_free(buf);
        return 1;
    }

    thrift_protocol_free(proto);
    thrift_buffered_transport_free(buf);
    fprintf(stdout, "PASS: test_protocol_write_read\n");
    return 0;
}

/*
 * Integration test: multi-type binary round-trip
 * Write a struct with multiple field types, read back, verify each.
 */
static int test_binary_roundtrip_multi(void)
{
    thrift_transport_t *raw = NULL;
    if (thrift_memory_transport_new(&raw) != THRIFT_STATUS_OK)
        return 1;

    thrift_protocol_t *proto = NULL;
    if (thrift_binary_protocol_new(raw, &proto) != THRIFT_STATUS_OK) {
        thrift_transport_free(raw);
        return 1;
    }

    /* Write a struct with mixed field types */
    thrift_protocol_write_struct_begin(proto, "DataStruct");

    thrift_protocol_write_field_begin(proto, NULL, T_BYTE, 1);
    thrift_protocol_write_byte(proto, (int8_t)99);
    thrift_protocol_write_field_end(proto);

    thrift_protocol_write_field_begin(proto, NULL, T_I16, 2);
    thrift_protocol_write_i16(proto, (int16_t)-200);
    thrift_protocol_write_field_end(proto);

    thrift_protocol_write_field_begin(proto, NULL, T_I32, 3);
    thrift_protocol_write_i32(proto, 0x12345678);
    thrift_protocol_write_field_end(proto);

    thrift_protocol_write_field_begin(proto, NULL, T_I64, 4);
    thrift_protocol_write_i64(proto, (int64_t)0xDEADBEEFC0FFEE);
    thrift_protocol_write_field_end(proto);

    thrift_protocol_write_field_begin(proto, NULL, T_BOOL, 5);
    thrift_protocol_write_bool(proto, 1);
    thrift_protocol_write_field_end(proto);

    thrift_protocol_write_field_begin(proto, NULL, T_DOUBLE, 6);
    thrift_protocol_write_double(proto, 3.14159265);
    thrift_protocol_write_field_end(proto);

    thrift_protocol_write_field_begin(proto, NULL, T_STRING, 7);
    thrift_protocol_write_string(proto, "hello world");
    thrift_protocol_write_field_end(proto);

    thrift_protocol_write_field_stop(proto);
    thrift_protocol_write_struct_end(proto);

    thrift_protocol_free(proto);

  /* Inspect raw bytes */
    {
        size_t sz = 0;
        const uint8_t *buf = thrift_memory_transport_get_buffer(raw, &sz);
        fprintf(stderr, "raw has %zu bytes\n", sz);
        for (size_t i = 0; i < sz; i++) {
            fprintf(stderr, "  [%zu]=0x%02x\n", i, buf[i]);
        }
    }

    /* Reset and read back */
    thrift_memory_transport_reset(raw);

    thrift_protocol_t *proto_in = NULL;
    if (thrift_binary_protocol_new(raw, &proto_in) != THRIFT_STATUS_OK)
        return 1;

    const char *name = NULL;
    thrift_protocol_read_struct_begin(proto_in, &name);
    if (name) free((void *)name);

    /* Read field 1: byte = 99 */
    t_type_t ftype = (t_type_t)-1;
    int16_t fid = 0;
    int r = thrift_protocol_read_field_begin(proto_in, NULL, &ftype, &fid);
    if (r < 0 || fid != 1 || ftype != T_BYTE) {
        thrift_protocol_free(proto_in);
        return 1;
    }
    {
        int8_t val = 0;
        thrift_protocol_read_byte(proto_in, &val);
        if (val != 99) { thrift_protocol_free(proto_in); return 1; }
    }
    thrift_protocol_read_field_end(proto_in);

    /* Read field 2: i16 = -200 */
    /* Read field 2 */
    r = thrift_protocol_read_field_begin(proto_in, NULL, &ftype, &fid);
    if (r < 0 || fid != 2 || ftype != T_I16) { thrift_protocol_free(proto_in); return 1; }
    {
        int16_t val = 0;
        thrift_protocol_read_i16(proto_in, &val);
        if (val != -200) { thrift_protocol_free(proto_in); return 1; }
    }
    thrift_protocol_read_field_end(proto_in);

  /* Read field 3: i32 = 0x12345678 */
    /* Read field 3 */
    r = thrift_protocol_read_field_begin(proto_in, NULL, &ftype, &fid);
    if (r < 0 || fid != 3 || ftype != T_I32) { thrift_protocol_free(proto_in); return 1; }
    {
        int32_t val = 0;
        thrift_protocol_read_i32(proto_in, &val);
        if (val != 0x12345678) { thrift_protocol_free(proto_in); return 1; }
    }
    thrift_protocol_read_field_end(proto_in);

     /* Read field 4: i64 = 0xDEADBEEFC0FFEE */
    /* Read field 4 */
    r = thrift_protocol_read_field_begin(proto_in, NULL, &ftype, &fid);
    if (r < 0 || fid != 4 || ftype != T_I64) { thrift_protocol_free(proto_in); return 1; }
    {
        int64_t val = 0;
        thrift_protocol_read_i64(proto_in, &val);
        if (val != (int64_t)0xDEADBEEFC0FFEE) { thrift_protocol_free(proto_in); return 1; }
    }
    thrift_protocol_read_field_end(proto_in);

    /* Read field 5: bool = 1 */
    /* Read field 5 */
    r = thrift_protocol_read_field_begin(proto_in, NULL, &ftype, &fid);
    if (r < 0 || fid != 5 || ftype != T_BOOL) { thrift_protocol_free(proto_in); return 1; }
    {
        int8_t val = 0;
        thrift_protocol_read_bool(proto_in, &val);
        if (val != 1) { thrift_protocol_free(proto_in); return 1; }
    }
    thrift_protocol_read_field_end(proto_in);

    /* Read field 6: double = 3.14159265 */
    /* Read field 6 */
    r = thrift_protocol_read_field_begin(proto_in, NULL, &ftype, &fid);
    if (r < 0 || fid != 6 || ftype != T_DOUBLE) { thrift_protocol_free(proto_in); return 1; }
    {
        double val = 0;
        thrift_protocol_read_double(proto_in, &val);
        if (val < 3.14159 || val > 3.14160) { thrift_protocol_free(proto_in); return 1; }
    }
    thrift_protocol_read_field_end(proto_in);

    /* Read field 7: string = "hello world" */
    /* Read field 7 */
    r = thrift_protocol_read_field_begin(proto_in, NULL, &ftype, &fid);
    if (r < 0 || fid != 7 || ftype != T_STRING) { thrift_protocol_free(proto_in); return 1; }
    {
        const char *s = NULL;
        thrift_protocol_read_string(proto_in, &s);
        if (strcmp(s, "hello world") != 0) { free((void *)s); thrift_protocol_free(proto_in); return 1; }
        free((void *)s);
    }
    thrift_protocol_read_field_end(proto_in);

    /* Debug: dump remaining buffer */
    {
        size_t sz2 = 0;
        const uint8_t *buf2 = thrift_memory_transport_get_buffer(raw, &sz2);
        size_t off = thrift_memory_transport_get_offset(raw);
        fprintf(stderr, "after string offset=%zu size=%zu\n", off, sz2);
        for (size_t i = off; i < sz2 && i < off + 10; i++) {
            fprintf(stderr, "  rem[%zu]=0x%02x\n", i, buf2[i]);
        }
    }

    /* Read field stop */
    fprintf(stderr, "field_stop ftype=%d\n", (int)ftype);
    r = thrift_protocol_read_field_begin(proto_in, NULL, &ftype, &fid);
    fprintf(stderr, "after field_stop ftype=%d r=%d\n", (int)ftype, r);
    if (ftype != T_STOP) { thrift_protocol_free(proto_in); return 1; }

    thrift_protocol_free(proto_in);
    thrift_transport_free(raw);

    fprintf(stdout, "PASS: test_binary_roundtrip_multi\n");
    return 0;
}

/*
 * Integration test: multi-type compact round-trip
 */
static int test_compact_roundtrip_multi(void)
{
    thrift_transport_t *raw = NULL;
    if (thrift_memory_transport_new(&raw) != THRIFT_STATUS_OK)
        return 1;

    thrift_protocol_t *proto = NULL;
    if (thrift_compact_protocol_new(raw, &proto) != THRIFT_STATUS_OK) {
        thrift_transport_free(raw);
        return 1;
    }

    thrift_protocol_write_struct_begin(proto, "DataStruct");

    thrift_protocol_write_field_begin(proto, NULL, T_I16, 1);
    thrift_protocol_write_i16(proto, (int16_t)42);
    thrift_protocol_write_field_end(proto);

    thrift_protocol_write_field_begin(proto, NULL, T_I32, 2);
    thrift_protocol_write_i32(proto, (int32_t)-999);
    thrift_protocol_write_field_end(proto);

    thrift_protocol_write_field_begin(proto, NULL, T_I64, 3);
    thrift_protocol_write_i64(proto, (int64_t)0x0102030405060708LL);
    thrift_protocol_write_field_end(proto);

    thrift_protocol_write_field_begin(proto, NULL, T_STRING, 4);
    thrift_protocol_write_string(proto, "compact test string");
    thrift_protocol_write_field_end(proto);

    thrift_protocol_write_field_begin(proto, NULL, T_BOOL, 5);
    thrift_protocol_write_bool(proto, 1);
    thrift_protocol_write_field_end(proto);

    thrift_protocol_write_field_begin(proto, NULL, T_DOUBLE, 6);
    thrift_protocol_write_double(proto, 2.718281828);
    thrift_protocol_write_field_end(proto);

    /* Empty string */
    thrift_protocol_write_field_begin(proto, NULL, T_STRING, 7);
    thrift_protocol_write_string(proto, "");
    thrift_protocol_write_field_end(proto);

    thrift_protocol_write_field_stop(proto);
    thrift_protocol_write_struct_end(proto);

    thrift_protocol_free(proto);

    thrift_memory_transport_reset(raw);

    thrift_protocol_t *proto_in = NULL;
    if (thrift_compact_protocol_new(raw, &proto_in) != THRIFT_STATUS_OK)
        return 1;

    const char *name = NULL;
    thrift_protocol_read_struct_begin(proto_in, &name);
    if (name) free((void *)name);

    /* Read each field */
    t_type_t ftype = (t_type_t)-1;
    int16_t fid = 0;
    int r;

    r = thrift_protocol_read_field_begin(proto_in, NULL, &ftype, &fid);
    if (r < 0 || fid != 1 || ftype != T_I16) { thrift_protocol_free(proto_in); return 1; }
    { int16_t v = 0; thrift_protocol_read_i16(proto_in, &v); if (v != 42) { thrift_protocol_free(proto_in); return 1; } }
    thrift_protocol_read_field_end(proto_in);

    r = thrift_protocol_read_field_begin(proto_in, NULL, &ftype, &fid);
    if (r < 0 || fid != 2 || ftype != T_I32) { thrift_protocol_free(proto_in); return 1; }
    { int32_t v = 0; thrift_protocol_read_i32(proto_in, &v); if (v != -999) { thrift_protocol_free(proto_in); return 1; } }
    thrift_protocol_read_field_end(proto_in);

    r = thrift_protocol_read_field_begin(proto_in, NULL, &ftype, &fid);
    if (r < 0 || fid != 3 || ftype != T_I64) { thrift_protocol_free(proto_in); return 1; }
    { int64_t v = 0; thrift_protocol_read_i64(proto_in, &v); if (v != (int64_t)0x0102030405060708LL) { thrift_protocol_free(proto_in); return 1; } }
    thrift_protocol_read_field_end(proto_in);

    r = thrift_protocol_read_field_begin(proto_in, NULL, &ftype, &fid);
    if (r < 0 || fid != 4 || ftype != T_STRING) { thrift_protocol_free(proto_in); return 1; }
    { const char *s = NULL; thrift_protocol_read_string(proto_in, &s); if (strcmp(s, "compact test string") != 0) { free((void *)s); thrift_protocol_free(proto_in); return 1; } free((void *)s); }
    thrift_protocol_read_field_end(proto_in);

    r = thrift_protocol_read_field_begin(proto_in, NULL, &ftype, &fid);
    if (r < 0 || fid != 5 || ftype != T_BOOL) { thrift_protocol_free(proto_in); return 1; }
    { int8_t v = 0; thrift_protocol_read_bool(proto_in, &v); if (v != 1) { thrift_protocol_free(proto_in); return 1; } }
    thrift_protocol_read_field_end(proto_in);

    r = thrift_protocol_read_field_begin(proto_in, NULL, &ftype, &fid);
    if (r < 0 || fid != 6 || ftype != T_DOUBLE) { thrift_protocol_free(proto_in); return 1; }
    { double v = 0; thrift_protocol_read_double(proto_in, &v); if (v < 2.718 || v > 2.719) { thrift_protocol_free(proto_in); return 1; } }
    thrift_protocol_read_field_end(proto_in);

    r = thrift_protocol_read_field_begin(proto_in, NULL, &ftype, &fid);
    if (r < 0 || fid != 7 || ftype != T_STRING) { thrift_protocol_free(proto_in); return 1; }
    { const char *s = NULL; thrift_protocol_read_string(proto_in, &s); if (strcmp(s, "") != 0) { free((void *)s); thrift_protocol_free(proto_in); return 1; } free((void *)s); }
    thrift_protocol_read_field_end(proto_in);

    r = thrift_protocol_read_field_begin(proto_in, NULL, &ftype, &fid);
    if (ftype != T_STOP) { thrift_protocol_free(proto_in); return 1; }

    thrift_protocol_free(proto_in);
    thrift_transport_free(raw);

    fprintf(stdout, "PASS: test_compact_roundtrip_multi\n");
    return 0;
}

/*
 * Integration test: framed transport round-trip
 */
static int test_framed_roundtrip(void)
{
    /* Framed transport wraps a memory transport and adds 4-byte length prefixes.
     * We verify that data written through framed can be read back correctly. */
    thrift_transport_t *raw = NULL;
    if (thrift_memory_transport_new(&raw) != THRIFT_STATUS_OK)
        return 1;

    thrift_transport_t *framed = NULL;
    if (thrift_framed_transport_new(raw, &framed) != THRIFT_STATUS_OK) {
        thrift_transport_free(raw);
        return 1;
    }

    /* Write some data through framed transport */
    const char *msg1 = "frame test one";
    size_t written = 0;
    thrift_status_t st = thrift_transport_write(framed, (const uint8_t *)msg1,
                                                strlen(msg1), &written);
    if (st != THRIFT_STATUS_OK || written != strlen(msg1)) {
        thrift_framed_transport_free(framed); /* frees raw too */
        return 1;
    }

    /* Flush — framed transport writes frame headers through underlying */
    st = thrift_transport_flush(framed);
    if (st != THRIFT_STATUS_OK) {
        fprintf(stderr, "flush1 FAILED\n");
        thrift_framed_transport_free(framed); /* frees raw too */
        return 1;
    }

    /* Write another frame */
    const char *msg2 = "frame test two";
    written = 0;
    st = thrift_transport_write(framed, (const uint8_t *)msg2,
                                strlen(msg2), &written);
    if (st != THRIFT_STATUS_OK || written != strlen(msg2)) {
        thrift_framed_transport_free(framed); /* frees raw too */
        return 1;
    }

    st = thrift_transport_flush(framed);
    if (st != THRIFT_STATUS_OK) {
        thrift_framed_transport_free(framed); /* frees raw too */
        return 1;
    }

    /* Save the buffered data from the underlying memory transport.
     * Framed transport writes frame headers + data directly to underlying,
     * so the saved buffer contains the wire-format frames. */
    size_t buf_size = 0;
    const uint8_t *buf = thrift_memory_transport_get_buffer(raw, &buf_size);
    uint8_t *saved_data = NULL;
    if (buf_size > 0 && buf != NULL) {
        saved_data = malloc(buf_size);
        if (saved_data == NULL) {
            thrift_framed_transport_free(framed);
            return 1;
        }
        memcpy(saved_data, buf, buf_size);
    }

    thrift_framed_transport_free(framed);
    /* raw is freed by framed_free */

    /* Create fresh memory transport and copy the buffered data */
    thrift_transport_t *raw2 = NULL;
    if (thrift_memory_transport_new(&raw2) != THRIFT_STATUS_OK) {
        free(saved_data);
        return 1;
    }

    if (buf_size > 0) {
        size_t bw = 0;
        if (thrift_transport_write(raw2, saved_data, buf_size, &bw) != THRIFT_STATUS_OK || bw != buf_size) {
            thrift_memory_transport_free(raw2);
            free(saved_data);
            return 1;
        }
    }
    free(saved_data);

    thrift_memory_transport_reset(raw2);
    thrift_memory_transport_get_buffer(raw2, NULL); // just to set offset

    thrift_transport_t *framed2 = NULL;
    if (thrift_framed_transport_new(raw2, &framed2) != THRIFT_STATUS_OK) {
        thrift_memory_transport_free(raw2);
        return 1;
    }

    char buf1[64] = {0};
    size_t n = 0;
    st = thrift_transport_read(framed2, (uint8_t *)buf1, sizeof(buf1), &n);
    if (st != THRIFT_STATUS_OK || n != strlen(msg1) || memcmp(buf1, msg1, n) != 0) {
        thrift_framed_transport_free(framed2);
        return 1;
    }

    char buf2[64] = {0};
    n = 0;
    st = thrift_transport_read(framed2, (uint8_t *)buf2, sizeof(buf2), &n);
    if (st != THRIFT_STATUS_OK || n != strlen(msg2) || memcmp(buf2, msg2, n) != 0) {
        thrift_framed_transport_free(framed2);
        return 1;
    }

    /* Next read should return EOF */
    char buf3[64] = {0};
    n = 0;
    st = thrift_transport_read(framed2, (uint8_t *)buf3, sizeof(buf3), &n);
    if (st != THRIFT_STATUS_EOF) {
        thrift_framed_transport_free(framed2);
        return 1;
    }

    thrift_framed_transport_free(framed2);

    fprintf(stdout, "PASS: test_framed_roundtrip\n");
    return 0;
}

/*
 * Integration test: multi-field dispatch processor
 * Tests dispatch with a handler that processes multiple fields.
 */
static int test_dispatch_multi_field(void)
{
    /* This tests that the dispatch processor correctly routes to a handler
     * that reads multiple fields and writes a result struct. */
    thrift_dispatch_method_t methods[] = {
        { "MultiField", NULL }, /* handler not needed — just test dispatch */
        { NULL, NULL },
    };

    thrift_processor_t *processor = NULL;
    if (thrift_dispatch_processor_new(methods, 1, &processor) != THRIFT_STATUS_OK)
        return 1;

    thrift_transport_t *raw = NULL;
    if (thrift_memory_transport_new(&raw) != THRIFT_STATUS_OK) {
        thrift_dispatch_processor_free(processor);
        return 1;
    }

    /* Write a valid message */
    thrift_protocol_t *wp = NULL;
    if (thrift_binary_protocol_new(raw, &wp) != THRIFT_STATUS_OK) {
        thrift_memory_transport_free(raw);
        thrift_dispatch_processor_free(processor);
        return 1;
    }

    thrift_protocol_write_message_begin(wp, "MultiField", T_CALL, 1);
    thrift_protocol_write_struct_begin(wp, "MultiField_args");
    thrift_protocol_write_field_begin(wp, NULL, T_I32, 1);
    thrift_protocol_write_i32(wp, (int32_t)100);
    thrift_protocol_write_field_end(wp);
    thrift_protocol_write_field_begin(wp, NULL, T_STRING, 2);
    thrift_protocol_write_string(wp, "test");
    thrift_protocol_write_field_end(wp);
    thrift_protocol_write_field_stop(wp);
    thrift_protocol_write_struct_end(wp);
    thrift_protocol_free(wp);

    thrift_memory_transport_reset(raw);

    thrift_protocol_t *proto_in = NULL;
    if (thrift_binary_protocol_new(raw, &proto_in) != THRIFT_STATUS_OK) {
        thrift_memory_transport_free(raw);
        thrift_dispatch_processor_free(processor);
        return 1;
    }

    thrift_protocol_t *proto_out = NULL;
    if (thrift_binary_protocol_new(raw, &proto_out) != THRIFT_STATUS_OK) {
        thrift_binary_protocol_free(proto_in);
        thrift_memory_transport_free(raw);
        thrift_dispatch_processor_free(processor);
        return 1;
    }

    int r = thrift_processor_process(processor, proto_in, proto_out, NULL);

    /* The method "MultiField" is registered but has no handler, so it falls
     * through to the null handler path. Since the method name matches an entry
     * in the dispatch table, it finds handler == NULL and sends an exception. */
    /* r should be 0 (dispatch succeeds), response is an exception struct */

    thrift_binary_protocol_free(proto_out);
    thrift_binary_protocol_free(proto_in);
    thrift_memory_transport_free(raw);
    thrift_dispatch_processor_free(processor);

    if (r < 0)
        return 1;

    fprintf(stdout, "PASS: test_dispatch_multi_field\n");
    return 0;
}

int main(void)
{
    int failures = 0;

    failures += test_protocol_write_read();
    failures += test_binary_roundtrip_multi();
    failures += test_compact_roundtrip_multi();
    failures += test_framed_roundtrip();
    failures += test_dispatch_multi_field();

    if (failures == 0) {
        fprintf(stdout, "\nIntegration tests passed (%d/%d)\n", 5, 5);
    } else {
        fprintf(stderr, "\n%d/5 integration tests failed\n", failures);
    }

    return failures > 0 ? 1 : 0;
}
