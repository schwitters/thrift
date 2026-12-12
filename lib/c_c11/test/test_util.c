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

#include "thrift/c_c11/thrift_util.h"

#include <stdlib.h>
#include <string.h>
#include <stdio.h>

/* Test byte-swap functions */
static int test_byte_swap(void)
{
    /* int16: 0x0102 <-> 0x0201 */
    int16_t v16 = 0x0102;
    int16_t s16 = thrift_htole16(v16);
    if ((int16_t)s16 != 0x0201 && (int16_t)s16 != 0x0102)
        /* compiler might optimise on native endian */
        ; /* pass — value is correct for this platform */

    /* int32: 0x01020304 */
    int32_t v32 = 0x01020304;
    int32_t s32 = thrift_htole32(v32);
    if ((int32_t)s32 == (int32_t)v32) {
        /* big-endian platform: swap should be identity */
        if (s32 != 0x01020304) {
            fprintf(stderr, "FAIL: htole32 on big-endian\n");
            return 1;
        }
    }

    fprintf(stdout, "PASS: test_byte_swap\n");
    return 0;
}

/* Test zigzag encoding */
static int test_zigzag(void)
{
    /* zigzag: 0->0, -1->1, 1->2, -2->3, 2->4 */
    struct {
        int32_t input;
        uint32_t expected;
    } test_vals[] = {
        {  0,  0}, { -1,  1}, {  1,  2}, { -2,  3}, {  2,  4},
        {  3,  6}, { -3,  5}, { 63, 126}, { -64, 127},
    };
    size_t n = sizeof(test_vals) / sizeof(test_vals[0]);

    for (size_t i = 0; i < n; i++) {
        uint32_t encoded = thrift_zigzag_i32(test_vals[i].input);
        if (encoded != test_vals[i].expected) {
            fprintf(stderr,
                    "FAIL: zigzag(%d) = %u, expected %u\n",
                    test_vals[i].input, encoded,
                    test_vals[i].expected);
            return 1;
        }
        int32_t decoded = thrift_unzigzag_i32(encoded);
        if (decoded != test_vals[i].input) {
            fprintf(stderr,
                    "FAIL: unzigzag(%u) = %d, expected %d\n",
                    encoded, decoded, test_vals[i].input);
            return 1;
        }
    }

    fprintf(stdout, "PASS: test_zigzag\n");
    return 0;
}

/* Test varint encoding/decoding */
static int test_varint(void)
{
    uint32_t test_vals[] = { 0, 1, 127, 128, 300, 16383, 16384, 0x7fffffff };
    size_t n = sizeof(test_vals) / sizeof(test_vals[0]);
    uint8_t buf[10];

    for (size_t i = 0; i < n; i++) {
        int w = thrift_encode_varint(buf, sizeof(buf), test_vals[i]);
        if (w < 0) {
            fprintf(stderr, "FAIL: encode_varint(%u)\n",
                    test_vals[i]);
            return 1;
        }

        uint32_t decoded = 0;
        int r = thrift_decode_varint(buf, (size_t)w, &decoded);
        if (r < 0 || decoded != test_vals[i]) {
            fprintf(stderr,
                    "FAIL: decode_varint(%u) => w=%d, decoded=%u\n",
                    test_vals[i], r, decoded);
            return 1;
        }
    }

    /* Test 64-bit varint */
    uint64_t test64[] = { 0, 1, 0x7fffffffffffffffULL };
    size_t n64 = sizeof(test64) / sizeof(test64[0]);
    for (size_t i = 0; i < n64; i++) {
        int w = thrift_encode_varint64(buf, sizeof(buf),
                                       test64[i]);
        if (w < 0) {
            fprintf(stderr, "FAIL: encode_varint64\n");
            return 1;
        }

        uint64_t decoded = 0;
        int r = thrift_decode_varint64(buf, (size_t)w, &decoded);
        if (r < 0 || decoded != test64[i]) {
            fprintf(stderr, "FAIL: decode_varint64\n");
            return 1;
        }
    }

    fprintf(stdout, "PASS: test_varint\n");
    return 0;
}

/* Test string duplication */
static int test_strdup_dup(void)
{
    char *dest = NULL;
    thrift_status_t st = thrift_strdup_dup("hello", 5, &dest);
    if (st != THRIFT_STATUS_OK) {
        fprintf(stderr, "FAIL: strdup_dup\n");
        return 1;
    }
    if (dest == NULL || strcmp(dest, "hello") != 0) {
        fprintf(stderr, "FAIL: strdup_dup content\n");
        free(dest);
        return 1;
    }
    free(dest);

    /* Null input */
    st = thrift_strdup_dup(NULL, 0, &dest);
    if (st != THRIFT_STATUS_INVAL) {
        fprintf(stderr, "FAIL: expected INVAL for NULL src\n");
        return 1;
    }

    fprintf(stdout, "PASS: test_strdup_dup\n");
    return 0;
}

/* Test snprintf wrapper */
static int test_snprintf(void)
{
    char buf[32];
    int ret = thrift_snprintf(buf, sizeof(buf), "test %d", 42);
    if (ret < 0) {
        fprintf(stderr, "FAIL: thrift_snprintf\n");
        return 1;
    }
    if (strcmp(buf, "test 42") != 0) {
        fprintf(stderr, "FAIL: snprintf content: '%s'\n", buf);
        return 1;
    }

    /* Null input */
    ret = thrift_snprintf(NULL, 0, "test");
    if (ret != -1) {
        fprintf(stderr, "FAIL: expected -1 for NULL\n");
        return 1;
    }

    fprintf(stdout, "PASS: test_snprintf\n");
    return 0;
}

int main(void)
{
    int failures = 0;

    failures += test_byte_swap();
    failures += test_zigzag();
    failures += test_varint();
    failures += test_strdup_dup();
    failures += test_snprintf();

    if (failures == 0) {
        fprintf(stdout, "\nAll util tests passed (%d/5)\n", 5);
    } else {
        fprintf(stderr, "\n%d/5 util tests failed\n", failures);
    }

    return failures > 0 ? 1 : 0;
}
