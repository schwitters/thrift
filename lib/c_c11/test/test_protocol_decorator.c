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
#include "thrift/c_c11/transport/thrift_transport_memory.h"
#include "thrift/c_c11/protocol/thrift_protocol_binary.h"
#include "thrift/c_c11/protocol/thrift_protocol_decorator.h"
#include "thrift/c_c11/protocol/thrift_protocol_multiplexed.h"
#include "thrift/c_c11/protocol/thrift_protocol_stored_message.h"

#include <stdlib.h>
#include <string.h>
#include <stdio.h>

/* ------------------------------------------------------------------ */
/* Test: basic decorator wraps a binary protocol and delegates         */
/* ------------------------------------------------------------------ */

static int test_decorator_basic(void)
{
    thrift_transport_t *raw = NULL;
    if (thrift_memory_transport_new(&raw) != THRIFT_STATUS_OK)
        return 1;

    thrift_protocol_t *binary = NULL;
    if (thrift_binary_protocol_new(raw, &binary) != THRIFT_STATUS_OK) {
        thrift_transport_free(raw);
        return 1;
    }

    thrift_protocol_t *dec = NULL;
    if (thrift_protocol_decorator_new(binary, &dec) != THRIFT_STATUS_OK) {
        thrift_binary_protocol_free(binary);
        thrift_transport_free(raw);
        return 1;
    }

    /* Write a value through the decorator */
    int32_t val = 99;
    int w = thrift_protocol_write_i32(dec, val);
    if (w < 0) {
        fprintf(stderr, "FAIL: decorator write_i32\n");
        thrift_protocol_free(dec);
        thrift_binary_protocol_free(binary);
        thrift_transport_free(raw);
        return 1;
    }

    /* Read it back through a fresh protocol on the same transport */
    thrift_memory_transport_reset(raw);
    thrift_protocol_t *reader = NULL;
    if (thrift_binary_protocol_new(raw, &reader) != THRIFT_STATUS_OK) {
        thrift_protocol_free(dec);
        thrift_binary_protocol_free(binary);
        thrift_transport_free(raw);
        return 1;
    }

    int32_t read_val = 0;
    int r = thrift_protocol_read_i32(reader, &read_val);
    thrift_protocol_free(reader);

    thrift_protocol_free(dec);
    thrift_binary_protocol_free(binary);
    thrift_transport_free(raw);

    if (r < 0 || read_val != 99) {
        fprintf(stderr, "FAIL: decorator read back got %d, expected 99\n",
                read_val);
        return 1;
    }

    fprintf(stdout, "PASS: test_decorator_basic\n");
    return 0;
}

/* ------------------------------------------------------------------ */
/* Test: multiplexed protocol prefixes service:name                    */
/* ------------------------------------------------------------------ */

static int test_multiplexed_write_name(void)
{
    thrift_transport_t *raw = NULL;
    if (thrift_memory_transport_new(&raw) != THRIFT_STATUS_OK)
        return 1;

    thrift_protocol_t *binary = NULL;
    if (thrift_binary_protocol_new(raw, &binary) != THRIFT_STATUS_OK) {
        thrift_transport_free(raw);
        return 1;
    }

    thrift_protocol_t *mux = NULL;
    if (thrift_protocol_multiplexed_new(binary, "MyService", &mux)
        != THRIFT_STATUS_OK) {
        thrift_binary_protocol_free(binary);
        thrift_transport_free(raw);
        return 1;
    }

    /* Write a message through the multiplexed protocol */
    int w = thrift_protocol_write_message_begin(mux, "Echo", T_CALL, 1);
    if (w < 0) {
        fprintf(stderr, "FAIL: multiplexed write_message_begin\n");
        thrift_protocol_multiplexed_free(mux);
        thrift_binary_protocol_free(binary);
        thrift_transport_free(raw);
        return 1;
    }

    /*
     * The data on the wire should have "MyService:Echo" as the name,
     * not "Echo". Read it back with a raw binary protocol.
     */
    thrift_memory_transport_reset(raw);
    thrift_protocol_t *reader = NULL;
    if (thrift_binary_protocol_new(raw, &reader) != THRIFT_STATUS_OK) {
        thrift_protocol_multiplexed_free(mux);
        thrift_binary_protocol_free(binary);
        thrift_transport_free(raw);
        return 1;
    }

    const char *name = NULL;
    t_message_type_t type = (t_message_type_t)-1;
    int32_t seqid = 0;
    int r = thrift_protocol_read_message_begin(reader, &name, &type, &seqid);

    int ok = (r >= 0 && type == T_CALL && seqid == 1);
    if (ok && strcmp(name, "MyService:Echo") != 0) {
        fprintf(stderr, "FAIL: expected 'MyService:Echo', got '%s'\n", name);
        ok = 0;
    }

    free((void *)name);
    thrift_protocol_free(reader);
    thrift_protocol_multiplexed_free(mux);
    thrift_binary_protocol_free(binary);
    thrift_transport_free(raw);

    if (!ok)
        return 1;

    fprintf(stdout, "PASS: test_multiplexed_write_name\n");
    return 0;
}

/* ------------------------------------------------------------------ */
/* Test: multiplexed passthrough for non-call messages                 */
/* ------------------------------------------------------------------ */

static int test_multiplexed_passthrough(void)
{
    thrift_transport_t *raw = NULL;
    if (thrift_memory_transport_new(&raw) != THRIFT_STATUS_OK)
        return 1;

    thrift_protocol_t *binary = NULL;
    if (thrift_binary_protocol_new(raw, &binary) != THRIFT_STATUS_OK) {
        thrift_transport_free(raw);
        return 1;
    }

    thrift_protocol_t *mux = NULL;
    if (thrift_protocol_multiplexed_new(binary, "Svc", &mux)
        != THRIFT_STATUS_OK) {
        thrift_binary_protocol_free(binary);
        thrift_transport_free(raw);
        return 1;
    }

    /* T_REPLY should NOT be prefixed */
    int w = thrift_protocol_write_message_begin(mux, "Reply", T_REPLY, 2);
    if (w < 0) {
        fprintf(stderr, "FAIL: multiplexed T_REPLY\n");
        thrift_protocol_multiplexed_free(mux);
        thrift_binary_protocol_free(binary);
        thrift_transport_free(raw);
        return 1;
    }

    thrift_memory_transport_reset(raw);
    thrift_protocol_t *reader = NULL;
    if (thrift_binary_protocol_new(raw, &reader) != THRIFT_STATUS_OK) {
        thrift_protocol_multiplexed_free(mux);
        thrift_binary_protocol_free(binary);
        thrift_transport_free(raw);
        return 1;
    }

    const char *name = NULL;
    t_message_type_t type = (t_message_type_t)-1;
    int32_t seqid = 0;
    int r = thrift_protocol_read_message_begin(reader, &name, &type, &seqid);

    int ok = (r >= 0 && type == T_REPLY);
    if (ok && strcmp(name, "Reply") != 0) {
        fprintf(stderr, "FAIL: expected 'Reply', got '%s'\n", name);
        ok = 0;
    }

    free((void *)name);
    thrift_protocol_free(reader);
    thrift_protocol_multiplexed_free(mux);
    thrift_binary_protocol_free(binary);
    thrift_transport_free(raw);

    if (!ok)
        return 1;

    fprintf(stdout, "PASS: test_multiplexed_passthrough\n");
    return 0;
}

/* ------------------------------------------------------------------ */
/* Test: stored message returns stored header instead of reading wire  */
/* ------------------------------------------------------------------ */

static int test_stored_message(void)
{
    thrift_transport_t *raw = NULL;
    if (thrift_memory_transport_new(&raw) != THRIFT_STATUS_OK)
        return 1;

    thrift_protocol_t *binary = NULL;
    if (thrift_binary_protocol_new(raw, &binary) != THRIFT_STATUS_OK) {
        thrift_transport_free(raw);
        return 1;
    }

    thrift_protocol_t *stored = NULL;
    if (thrift_protocol_stored_message_new(binary, "StoredMethod",
                                           T_ONEWAY, 42, &stored)
        != THRIFT_STATUS_OK) {
        thrift_binary_protocol_free(binary);
        thrift_transport_free(raw);
        return 1;
    }

    /* Read message header — should get stored values, not read from wire */
    const char *name = NULL;
    t_message_type_t type = (t_message_type_t)-1;
    int32_t seqid = -1;
    int r = thrift_protocol_read_message_begin(stored, &name, &type, &seqid);

    int ok = (r >= 0 && type == T_ONEWAY && seqid == 42);
    if (ok && name != NULL && strcmp(name, "StoredMethod") != 0) {
        fprintf(stderr, "FAIL: expected 'StoredMethod', got '%s'\n", name);
        ok = 0;
    }
    if (ok && name == NULL) {
        fprintf(stderr, "FAIL: name is NULL\n");
        ok = 0;
    }

    free((void *)name);
    thrift_protocol_free(stored);
    thrift_binary_protocol_free(binary);
    thrift_transport_free(raw);

    if (!ok)
        return 1;

    fprintf(stdout, "PASS: test_stored_message\n");
    return 0;
}

/* ------------------------------------------------------------------ */
/* Test: chained decorator — multiplexed wraps a stored message        */
/* ------------------------------------------------------------------ */

static int test_chained_protocols(void)
{
    thrift_transport_t *raw = NULL;
    if (thrift_memory_transport_new(&raw) != THRIFT_STATUS_OK)
        return 1;

    thrift_protocol_t *binary = NULL;
    if (thrift_binary_protocol_new(raw, &binary) != THRIFT_STATUS_OK) {
        thrift_transport_free(raw);
        return 1;
    }

    thrift_protocol_t *stored = NULL;
    if (thrift_protocol_stored_message_new(binary, "InnerMethod",
                                           T_CALL, 7, &stored)
        != THRIFT_STATUS_OK) {
        thrift_binary_protocol_free(binary);
        thrift_transport_free(raw);
        return 1;
    }

    thrift_protocol_t *mux = NULL;
    if (thrift_protocol_multiplexed_new(stored, "OuterSvc", &mux)
        != THRIFT_STATUS_OK) {
        thrift_protocol_free(stored);
        thrift_binary_protocol_free(binary);
        thrift_transport_free(raw);
        return 1;
    }

    /* Write through multiplexed — should NOT prefix stored messages */
    int w = thrift_protocol_write_message_begin(mux, "Method", T_CALL, 3);
    if (w < 0) {
        fprintf(stderr, "FAIL: chained write\n");
        thrift_protocol_multiplexed_free(mux);
        thrift_protocol_free(stored);
        thrift_binary_protocol_free(binary);
        thrift_transport_free(raw);
        return 1;
    }

    /* Read back — multiplexed prepended "OuterSvc:" */
    thrift_memory_transport_reset(raw);
    thrift_protocol_t *reader = NULL;
    if (thrift_binary_protocol_new(raw, &reader) != THRIFT_STATUS_OK) {
        thrift_protocol_multiplexed_free(mux);
        thrift_protocol_free(stored);
        thrift_binary_protocol_free(binary);
        thrift_transport_free(raw);
        return 1;
    }

    const char *name = NULL;
    t_message_type_t type = (t_message_type_t)-1;
    int32_t seqid = 0;
    int r = thrift_protocol_read_message_begin(reader, &name, &type, &seqid);

    int ok = (r >= 0 && type == T_CALL && seqid == 3);
    if (ok && strcmp(name, "OuterSvc:Method") != 0) {
        fprintf(stderr, "FAIL: expected 'OuterSvc:Method', got '%s'\n", name);
        ok = 0;
    }

    free((void *)name);
    thrift_protocol_free(reader);
    thrift_protocol_multiplexed_free(mux);
    thrift_protocol_free(stored);
    thrift_binary_protocol_free(binary);
    thrift_transport_free(raw);

    if (!ok)
        return 1;

    fprintf(stdout, "PASS: test_chained_protocols\n");
    return 0;
}

/* ------------------------------------------------------------------ */
/* Test: null pointer validation                                       */
/* ------------------------------------------------------------------ */

static int test_null_validation(void)
{
    int ok = 1;

    if (thrift_protocol_decorator_new(NULL, NULL) != THRIFT_STATUS_INVAL) {
        fprintf(stderr, "FAIL: expected THRIFT_STATUS_INVAL\n");
        ok = 0;
    }

    if (thrift_protocol_multiplexed_new(NULL, "Svc", NULL)
        != THRIFT_STATUS_INVAL) {
        fprintf(stderr, "FAIL: expected THRIFT_STATUS_INVAL for mux\n");
        ok = 0;
    }

    if (thrift_protocol_stored_message_new(NULL, "M", T_CALL, 1, NULL)
        != THRIFT_STATUS_INVAL) {
        fprintf(stderr, "FAIL: expected THRIFT_STATUS_INVAL for stored\n");
        ok = 0;
    }

    thrift_protocol_free(NULL);  /* should not crash */
    thrift_protocol_multiplexed_free(NULL);
    thrift_protocol_stored_message_free(NULL);

    if (!ok)
        return 1;

    fprintf(stdout, "PASS: test_null_validation\n");
    return 0;
}

int main(void)
{
    int failures = 0;

    failures += test_decorator_basic();
    failures += test_multiplexed_write_name();
    failures += test_multiplexed_passthrough();
    failures += test_stored_message();
    failures += test_chained_protocols();
    failures += test_null_validation();

    if (failures == 0) {
        fprintf(stdout, "\nAll protocol decorator tests passed (6/6)\n");
    } else {
        fprintf(stderr, "\n%d/6 protocol decorator tests failed\n", failures);
    }

    return failures > 0 ? 1 : 0;
}
