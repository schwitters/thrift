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

#include <stdlib.h>
#include <string.h>
#include <stdio.h>

/* Smoke test: alloc, write, read, verify, free */
static int test_memory_transport_basic(void)
{
    thrift_transport_t *t = NULL;
    thrift_status_t st = thrift_memory_transport_new(&t);
    if (st != THRIFT_STATUS_OK) {
        fprintf(stderr, "FAIL: thrift_memory_transport_new\n");
        return 1;
    }

    /* Write some data */
    const char *msg = "hello thrift c99";
    size_t written = 0;
    st = thrift_transport_write(t, (const uint8_t *)msg,
                                strlen(msg), &written);
    if (st != THRIFT_STATUS_OK || written != strlen(msg)) {
        fprintf(stderr, "FAIL: write\n");
        thrift_transport_free(t);
        return 1;
    }

    /* Read it back — memory transport reads from offset, so reset first */
    thrift_memory_transport_reset(t);

    char buf[64];
    size_t read_bytes = 0;
    st = thrift_transport_read(t, (uint8_t *)buf, strlen(msg),
                               &read_bytes);
    if (st != THRIFT_STATUS_OK || read_bytes != strlen(msg)) {
        fprintf(stderr, "FAIL: read (st=%d, n=%zu)\n", st, read_bytes);
        thrift_transport_free(t);
        return 1;
    }

    if (memcmp(buf, msg, strlen(msg)) != 0) {
        fprintf(stderr, "FAIL: data mismatch\n");
        thrift_transport_free(t);
        return 1;
    }

    thrift_transport_free(t);
    fprintf(stdout, "PASS: test_memory_transport_basic\n");
    return 0;
}

/* Test: null pointer validation */
static int test_memory_transport_null(void)
{
    thrift_status_t st = thrift_memory_transport_new(NULL);
    if (st != THRIFT_STATUS_INVAL) {
        fprintf(stderr, "FAIL: expected THRIFT_STATUS_INVAL for NULL\n");
        return 1;
    }

    /* Test transport_free with NULL */
    thrift_transport_free(NULL); /* should not crash */

    /* Test transport_read with NULL transport */
    size_t n = 0;
    st = thrift_transport_read(NULL, NULL, 0, &n);
    if (st != THRIFT_STATUS_INVAL) {
        fprintf(stderr, "FAIL: expected THRIFT_STATUS_INVAL for null t\n");
        return 1;
    }

    fprintf(stdout, "PASS: test_memory_transport_null\n");
    return 0;
}

/* Test: buffered transport wrapping memory transport */
static int test_buffered_transport_basic(void)
{
    thrift_transport_t *raw = NULL;
    thrift_status_t st = thrift_memory_transport_new(&raw);
    if (st != THRIFT_STATUS_OK) {
        fprintf(stderr, "FAIL: create raw transport\n");
        return 1;
    }

    thrift_transport_t *buf = NULL;
    st = thrift_buffered_transport_new(raw, &buf);
    if (st != THRIFT_STATUS_OK) {
        fprintf(stderr, "FAIL: create buffered transport\n");
        thrift_transport_free(raw);
        return 1;
    }

    const char *msg = "buffered test data";
    size_t written = 0;
    st = thrift_transport_flush(buf);
    if (st != THRIFT_STATUS_OK) {
        fprintf(stderr, "FAIL: flush buffered\n");
        thrift_buffered_transport_free(buf);
        return 1;
    }

    /* Write should go into buffer */
    st = thrift_transport_write(buf, (const uint8_t *)msg,
                                strlen(msg), &written);
    if (st != THRIFT_STATUS_OK || written != strlen(msg)) {
        fprintf(stderr, "FAIL: write to buffered\n");
        thrift_buffered_transport_free(buf);
        return 1;
    }

    /* Flush to underlying transport */
    st = thrift_buffered_transport_flush(buf);
    if (st != THRIFT_STATUS_OK) {
        fprintf(stderr, "FAIL: flush to underlying\n");
        thrift_buffered_transport_free(buf);
        return 1;
    }

    /* Read back from raw transport */
    thrift_memory_transport_reset(raw);
    char buf2[64];
    size_t n = 0;
    st = thrift_transport_read(raw, (uint8_t *)buf2, strlen(msg), &n);
    if (st != THRIFT_STATUS_OK || n != strlen(msg)) {
        fprintf(stderr, "FAIL: read back from raw\n");
        thrift_buffered_transport_free(buf);
        return 1;
    }

    if (memcmp(buf2, msg, strlen(msg)) != 0) {
        fprintf(stderr, "FAIL: buffered data mismatch\n");
        thrift_buffered_transport_free(buf);
        return 1;
    }

    thrift_buffered_transport_free(buf);
    fprintf(stdout, "PASS: test_buffered_transport_basic\n");
    return 0;
}

int main(void)
{
    int failures = 0;

    failures += test_memory_transport_basic();
    failures += test_memory_transport_null();
    failures += test_buffered_transport_basic();

    if (failures == 0) {
        fprintf(stdout, "\nAll tests passed (%d/3)\n", 3);
    } else {
        fprintf(stderr, "\n%d/%d tests failed\n", failures, 3);
    }

    return failures > 0 ? 1 : 0;
}
