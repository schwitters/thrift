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
 * Interoperability tests: verify c_c11 binary protocol produces
 * byte-exact output compatible with the C++ TBinaryProtocol.
 */

#include "thrift/c_c11/thrift.h"
#include "thrift/c_c11/transport/thrift_transport_memory.h"
#include "thrift/c_c11/transport/thrift_transport_buffered.h"
#include "thrift/c_c11/protocol/thrift_protocol_binary.h"

#include <stdlib.h>
#include <string.h>
#include <stdio.h>

#define ASSERT(cond, msg) do { \
    if (!(cond)) { \
        fprintf(stderr, "FAIL: %s\n", msg); \
        failures++; \
    } else { \
        fprintf(stdout, "PASS: %s\n", msg); \
    } \
} while(0)

static int failures = 0;

/*
 * Expected wire format for a Xtruct message (C++ TBinaryProtocol compatible):
 *
 * Message: "testStruct" T_CALL seqid=1
 *   [4B version=0x80010001] [4B name_len=8] [8B "testStruct"] [4B seqid=1]
 * Struct: testStruct_args
 *   Field 1: T_STRUCT fid=1
 *     [1B type=0x0C] [2B fid=0x0001]
 *   Xtruct fields:
 *     Field string_thing: T_STRING fid=1
 *       [1B type=0x0B] [2B fid=0x0001] [4B len=12] [12B "hello c++ interop"]
 *     Field byte_thing: T_BYTE fid=4
 *       [1B type=0x03] [2B fid=0x0004] [1B value=42]
 *     Field i32_thing: T_I32 fid=9
 *       [1B type=0x08] [2B fid=0x0009] [4B value=-12345 = 0xFFFFCFC7]
 *     Field i64_thing: T_I64 fid=11
 *       [1B type=0x0A] [2B fid=0x000B] [8B value=0xDEADBEEFC0FFEE]
 *   Field stop: [1B 0x00]
 * Field stop: [1B 0x00]
 *
 * Types: T_STOP=0 T_BOOL=2 T_BYTE=3 T_I16=6 T_I32=8 T_I64=10
 *        T_DOUBLE=4 T_STRING=11 T_STRUCT=12 T_MAP=13 T_SET=14 T_LIST=15
 * Message: T_CALL=1
 * Version: 0x80010000 | type
 */
static int test_xtruct_wire_format(void)
{
    fprintf(stdout, "--- test_xtruct_wire_format ---\n");

    thrift_transport_t *raw = NULL;
    if (thrift_memory_transport_new(&raw) != THRIFT_STATUS_OK) return 1;

    thrift_protocol_t *proto = NULL;
    if (thrift_binary_protocol_new(raw, &proto) != THRIFT_STATUS_OK) {
        thrift_memory_transport_free(raw);
        return 1;
    }

    /* Write message begin: "testStruct", T_CALL, seqid=1 */
    thrift_protocol_write_message_begin(proto, "testStruct", T_CALL, 1);

    /* Write args struct begin (no-op in binary) */
    thrift_protocol_write_struct_begin(proto, "testStruct_args");

    /* Write field 1: T_STRUCT, fid=1 */
    thrift_protocol_write_field_begin(proto, "thing", T_STRUCT, 1);

    /* Write Xtruct struct begin (no-op) */
    thrift_protocol_write_struct_begin(proto, "xtruct");

    /* Field 1: string, fid=1 */
    thrift_protocol_write_field_begin(proto, "string_thing", T_STRING, 1);
    thrift_protocol_write_string(proto, "hello c++ interop");

    /* Field 4: byte, fid=4 — must be 1 byte, not 2 */
    thrift_protocol_write_field_begin(proto, "byte_thing", T_BYTE, 4);
    thrift_protocol_write_byte(proto, (int8_t)42);

    /* Field 9: i32, fid=9 */
    thrift_protocol_write_field_begin(proto, "i32_thing", T_I32, 9);
    thrift_protocol_write_i32(proto, -12345);

    /* Field 11: i64, fid=11 */
    thrift_protocol_write_field_begin(proto, "i64_thing", T_I64, 11);
    thrift_protocol_write_i64(proto, 0xDEADBEEFC0FFEELL);

    /* End of Xtruct fields */
    thrift_protocol_write_field_stop(proto);
    thrift_protocol_write_struct_end(proto);

    /* End of args fields */
    thrift_protocol_write_field_stop(proto);
    thrift_protocol_write_struct_end(proto);

    /* Message end (no-op) */
    thrift_protocol_write_message_end(proto);

    /* Capture raw wire output */
    size_t buf_sz, _d;
    const uint8_t *buf = thrift_memory_transport_get_buffer(raw, &buf_sz);

    /* Expected wire format (C++ TBinaryProtocol):
     *  0-3:   version = 0x80010001 (VERSION_1 | T_CALL)
     *  4-7:   name length = 8
     *  8-15:  "testStruct"
     *  16-19: seqid = 1
     *  20:    struct field type = T_STRUCT (0x0C)
     *  21-22: struct field id = 1 (big-endian)
     *  23:    field type = T_STRING (0x0B)
     *  24-25: field id = 1
     *  26-29: string length = 17
     *  30-46: "hello c++ interop"
     *  47:    field type = T_BYTE (0x03)
     *  48-49: field id = 4
     *  50:    byte value = 42
     *  51:    field type = T_I32 (0x08)
     *  52-53: field id = 9
     *  54-57: i32 value = -12345 (0xFFFFCFC7)
     *  58:    field type = T_I64 (0x0A)
     *  59-60: field id = 11
     *  61-68: i64 value = 0xDEADBEEFC0FFEE
     *  69:    field stop = 0x00
     *  70:    field stop = 0x00
     * Total: 71 bytes
     */
    const uint8_t expected[] = {
        0x80, 0x01, 0x00, 0x01, /* version */
        0x00, 0x00, 0x00, 0x08, /* name len */
        't', 'e', 's', 't', 'S', 't', 'r', 'u', 'c', 't', /* "testStruct" is 10 chars! */
    };

    /* Verify message header */
    ASSERT(buf[0] == 0x80 && buf[1] == 0x01 &&
           buf[2] == 0x00 && buf[3] == 0x01,
           "message version (VERSION_1 | T_CALL)");
    ASSERT(buf[4] == 0x00 && buf[5] == 0x00 &&
           buf[6] == 0x00 && buf[7] == 10, /* "testStruct" = 10 chars */
           "message name length");
    ASSERT(memcmp(buf + 8, "testStruct", 10) == 0,
           "message name");
    ASSERT(buf[18] == 0x00 && buf[19] == 0x00 &&
           buf[20] == 0x00 && buf[21] == 0x01,
           "seqid = 1");
    ASSERT(buf[22] == 0x0C, /* T_STRUCT */
           "args struct field type");
    ASSERT(buf[23] == 0x00 && buf[24] == 0x01, /* fid=1 */
           "args struct field id");

    /* Xtruct fields */
    ASSERT(buf[25] == 0x0B, /* T_STRING */
           "Xtruct string field type");
    ASSERT(buf[26] == 0x00 && buf[27] == 0x01, /* fid=1 */
           "Xtruct string field id");
    ASSERT(buf[28] == 0x00 && buf[29] == 0x00 &&
           buf[30] == 0x00 && buf[31] == 17,
           "string length (17)");
    ASSERT(memcmp(buf + 32, "hello c++ interop", 17) == 0,
           "string content");

    /* CRITICAL: T_BYTE must be exactly 1 byte (0x03), NOT 2 bytes (via i16) */
    ASSERT(buf[49] == 0x03, /* T_BYTE */
           "byte field type (T_BYTE)");
    ASSERT(buf[50] == 0x00 && buf[51] == 0x04, /* fid=4 */
           "byte field id");
    ASSERT(buf[52] == 42, /* value */
           "byte value (42)");
    /* If T_BYTE were written as i16 (2 bytes), byte value would be at offset 53 */
    /* Next field (T_I32) must follow immediately after the 1-byte value */
    ASSERT(buf[53] == 0x08, /* T_I32 */
           "i32 field type (confirms T_BYTE was 1 byte)");

    ASSERT(buf[54] == 0x00 && buf[55] == 0x09, /* fid=9 */
           "i32 field id");
    ASSERT(buf[56] == 0xFF && buf[57] == 0xFF &&
           buf[58] == 0xCF && buf[59] == 0xC7,
           "i32 value (-12345)");

    ASSERT(buf[60] == 0x0A, /* T_I64 */
           "i64 field type");
    ASSERT(buf[61] == 0x00 && buf[62] == 0x0B, /* fid=11 */
           "i64 field id");
    ASSERT(buf[63] == 0x00 && buf[64] == 0xDE &&
           buf[65] == 0xAD && buf[66] == 0xBE &&
           buf[67] == 0xEF && buf[68] == 0xC0 &&
           buf[69] == 0xFF && buf[70] == 0xEE,
           "i64 value (0xDEADBEEFC0FFEE)");

    ASSERT(buf[71] == 0x00, /* field stop */
           "struct field stop");
    ASSERT(buf[72] == 0x00, /* field stop */
           "args field stop");

    ASSERT(buf_sz == 73, "total wire size (73 bytes)");

    /* Now read it back — verify roundtrip works */
    thrift_memory_transport_reset(raw);
    thrift_protocol_free(proto);

    thrift_protocol_t *proto2 = NULL;
    if (thrift_binary_protocol_new(raw, &proto2) != THRIFT_STATUS_OK) {
        thrift_memory_transport_free(raw);
        return 1;
    }

    const char *msg_name = NULL;
    t_message_type_t msg_type;
    int32_t seqid;
    thrift_protocol_read_message_begin(proto2, &msg_name, &msg_type, &seqid);
    ASSERT(msg_type == T_CALL && seqid == 1, "read message back");

    /* Read args struct */
    thrift_protocol_read_struct_begin(proto2, NULL);

    const char *fname = NULL;
    t_type_t ftype;
    int16_t fid;
    thrift_protocol_read_field_begin(proto2, &fname, &ftype, &fid);
    ASSERT(fid == 1 && ftype == T_STRUCT, "read struct field");

    /* Read Xtruct */
    thrift_protocol_read_struct_begin(proto2, NULL);

    thrift_protocol_read_field_begin(proto2, &fname, &ftype, &fid);
    ASSERT(fid == 1 && ftype == T_STRING, "read string field");
    const char *str_val = NULL;
    thrift_protocol_read_string(proto2, &str_val);
    ASSERT(str_val != NULL && strcmp(str_val, "hello c++ interop") == 0,
           "read string value");
    free((void *)str_val);

    thrift_protocol_read_field_begin(proto2, &fname, &ftype, &fid);
    ASSERT(fid == 4 && ftype == T_BYTE, "read byte field type");
    int8_t byte_val = 0;
    thrift_protocol_read_byte(proto2, &byte_val);
    ASSERT(byte_val == 42, "read byte value");

    thrift_protocol_read_field_begin(proto2, &fname, &ftype, &fid);
    ASSERT(fid == 9 && ftype == T_I32, "read i32 field");
    int32_t i32_val = 0;
    thrift_protocol_read_i32(proto2, &i32_val);
    ASSERT(i32_val == -12345, "read i32 value");

    thrift_protocol_read_field_begin(proto2, &fname, &ftype, &fid);
    ASSERT(fid == 11 && ftype == T_I64, "read i64 field");
    int64_t i64_val = 0;
    thrift_protocol_read_i64(proto2, &i64_val);
    ASSERT(i64_val == 0xDEADBEEFC0FFEELL, "read i64 value");

    thrift_protocol_read_field_begin(proto2, &fname, &ftype, &fid);
    ASSERT(fid == 0 && ftype == T_STOP, "read struct field stop");
    thrift_protocol_read_struct_end(proto2);

    thrift_protocol_read_field_begin(proto2, &fname, &ftype, &fid);
    ASSERT(fid == 0 && ftype == T_STOP, "read args field stop");
    thrift_protocol_read_struct_end(proto2);
    thrift_protocol_read_message_end(proto2);
    thrift_protocol_free(proto2);

    thrift_memory_transport_free(raw);
    return 0;
}

static int test_bool_vs_byte_wire_format(void)
{
    /* T_BOOL and T_BYTE must use different wire types.
     * T_BOOL = 0x02 (1 byte), T_BYTE = 0x03 (1 byte).
     * Both produce 1 byte of value, but the type markers differ. */
    fprintf(stdout, "--- test_bool_vs_byte_wire_format ---\n");

    thrift_transport_t *raw = NULL;
    if (thrift_memory_transport_new(&raw) != THRIFT_STATUS_OK) return 1;

    thrift_protocol_t *proto = NULL;
    if (thrift_binary_protocol_new(raw, &proto) != THRIFT_STATUS_OK) {
        thrift_memory_transport_free(raw);
        return 1;
    }

    /* Write bool field */
    thrift_protocol_write_field_begin(proto, "flag", T_BOOL, 1);
    thrift_protocol_write_bool(proto, 1);

    /* Write byte field */
    thrift_protocol_write_field_begin(proto, "val", T_BYTE, 2);
    thrift_protocol_write_byte(proto, (int8_t)0x5A);

    /* Write i16 field */
    thrift_protocol_write_field_begin(proto, "w", T_I16, 3);
    thrift_protocol_write_i16(proto, (int16_t)0x5A5B);

    thrift_protocol_write_field_stop(proto);

    size_t buf_sz, _d;
    const uint8_t *buf = thrift_memory_transport_get_buffer(raw, &buf_sz);

    /* T_BOOL field: type=0x02, fid=1, value=0x01 */
    ASSERT(buf[0] == 0x02, "bool field type = T_BOOL");
    ASSERT(buf[1] == 0x00 && buf[2] == 0x01, "bool field id=1");
    ASSERT(buf[3] == 0x01, "bool value");

    /* T_BYTE field: type=0x03, fid=2, value=0x5A */
    ASSERT(buf[4] == 0x03, "byte field type = T_BYTE");
    ASSERT(buf[5] == 0x00 && buf[6] == 0x02, "byte field id=2");
    ASSERT(buf[7] == 0x5A, "byte value");

    /* T_I16 field: type=0x06, fid=3, value=0x5A5B */
    ASSERT(buf[8] == 0x06, "i16 field type = T_I16");
    ASSERT(buf[9] == 0x00 && buf[10] == 0x03, "i16 field id=3");
    ASSERT(buf[11] == 0x5A && buf[12] == 0x5B, "i16 value");

    ASSERT(buf[13] == 0x00, "field stop");
    ASSERT(buf_sz == 14, "total size 14");

    thrift_protocol_free(proto);
    thrift_memory_transport_free(raw);
    return 0;
}

static int test_list_wire_format(void)
{
    fprintf(stdout, "--- test_list_wire_format ---\n");

    thrift_transport_t *raw = NULL;
    if (thrift_memory_transport_new(&raw) != THRIFT_STATUS_OK) return 1;

    thrift_protocol_t *proto = NULL;
    if (thrift_binary_protocol_new(raw, &proto) != THRIFT_STATUS_OK) {
        thrift_memory_transport_free(raw);
        return 1;
    }

    /* Write list of i32: [5, 10, 15] */
    thrift_protocol_write_list_begin(proto, T_I32, 3);
    thrift_protocol_write_i32(proto, 5);
    thrift_protocol_write_i32(proto, 10);
    thrift_protocol_write_i32(proto, 15);
    thrift_protocol_write_list_end(proto);

    size_t buf_sz, _d;
    const uint8_t *buf = thrift_memory_transport_get_buffer(raw, &buf_sz);

    /* list header: elem_type=T_I32(0x08), count=3 */
    ASSERT(buf[0] == 0x08, "list element type = T_I32");
    ASSERT(buf[1] == 0x00 && buf[2] == 0x00 &&
           buf[3] == 0x00 && buf[4] == 0x03,
           "list size = 3");
    ASSERT(buf[5] == 0x00 && buf[6] == 0x00 &&
           buf[7] == 0x00 && buf[8] == 0x05,
           "first element = 5");
    ASSERT(buf[9] == 0x00 && buf[10] == 0x00 &&
           buf[11] == 0x00 && buf[12] == 0x0A,
           "second element = 10");
    ASSERT(buf[13] == 0x00 && buf[14] == 0x00 &&
           buf[15] == 0x00 && buf[16] == 0x0F,
           "third element = 15");
    ASSERT(buf_sz == 17, "total size 17");

    thrift_protocol_free(proto);
    thrift_memory_transport_free(raw);
    return 0;
}

static int test_map_wire_format(void)
{
    fprintf(stdout, "--- test_map_wire_format ---\n");

    thrift_transport_t *raw = NULL;
    if (thrift_memory_transport_new(&raw) != THRIFT_STATUS_OK) return 1;

    thrift_protocol_t *proto = NULL;
    if (thrift_binary_protocol_new(raw, &proto) != THRIFT_STATUS_OK) {
        thrift_memory_transport_free(raw);
        return 1;
    }

    /* Write map<i32, string>: {42="hello"} */
    thrift_protocol_write_map_begin(proto, T_I32, T_STRING, 1);
    thrift_protocol_write_i32(proto, 42);
    thrift_protocol_write_string(proto, "hello");
    thrift_protocol_write_map_end(proto);

    size_t buf_sz, _d;
    const uint8_t *buf = thrift_memory_transport_get_buffer(raw, &buf_sz);

    /* map header: key_type=T_I32(0x08), val_type=T_STRING(0x0B), size=1 */
    ASSERT(buf[0] == 0x08, "map key type = T_I32");
    ASSERT(buf[1] == 0x0B, /* T_STRING */
           "map value type = T_STRING");
    ASSERT(buf[2] == 0x00 && buf[3] == 0x00 &&
           buf[4] == 0x00 && buf[5] == 0x01,
           "map size = 1");
    /* key: 42 */
    ASSERT(buf[6] == 0x00 && buf[7] == 0x00 &&
           buf[8] == 0x00 && buf[9] == 0x2A,
           "map key = 42");
    /* value: "hello" (len=5 + data) */
    ASSERT(buf[10] == 0x00 && buf[11] == 0x00 &&
           buf[12] == 0x00 && buf[13] == 0x05,
           "string length = 5");
    ASSERT(memcmp(buf + 14, "hello", 5) == 0,
           "map value string");
    ASSERT(buf_sz == 19, "total size 19");

    thrift_protocol_free(proto);
    thrift_memory_transport_free(raw);
    return 0;
}

static int test_double_wire_format(void)
{
    fprintf(stdout, "--- test_double_wire_format ---\n");

    thrift_transport_t *raw = NULL;
    if (thrift_memory_transport_new(&raw) != THRIFT_STATUS_OK) return 1;

    thrift_protocol_t *proto = NULL;
    if (thrift_binary_protocol_new(raw, &proto) != THRIFT_STATUS_OK) {
        thrift_memory_transport_free(raw);
        return 1;
    }

    /* Write double = -5.2098523 */
    thrift_protocol_write_field_begin(proto, "d", T_DOUBLE, 1);
    thrift_protocol_write_double(proto, -5.2098523);
    thrift_protocol_write_field_stop(proto);

    size_t buf_sz, _d;
    const uint8_t *buf = thrift_memory_transport_get_buffer(raw, &buf_sz);

    /* type=T_DOUBLE(0x04), fid=1 */
    ASSERT(buf[0] == 0x04, "double field type");
    ASSERT(buf[1] == 0x00 && buf[2] == 0x01, "double field id=1");

    /* IEEE 754 big-endian: -5.2098523 as double */
    /* C++ uses the same IEEE 754 format */
    double expected_d = -5.2098523;
    uint64_t expected_bits;
    memcpy(&expected_bits, &expected_d, sizeof(expected_bits));
    /* Verify big-endian */
    ASSERT(buf[3] == (uint8_t)(expected_bits >> 56), "double byte 0");
    ASSERT(buf[4] == (uint8_t)(expected_bits >> 48), "double byte 1");
    ASSERT(buf[5] == (uint8_t)(expected_bits >> 40), "double byte 2");
    ASSERT(buf[6] == (uint8_t)(expected_bits >> 32), "double byte 3");
    ASSERT(buf[7] == (uint8_t)(expected_bits >> 24), "double byte 4");
    ASSERT(buf[8] == (uint8_t)(expected_bits >> 16), "double byte 5");
    ASSERT(buf[9] == (uint8_t)(expected_bits >> 8), "double byte 6");
    ASSERT(buf[10] == (uint8_t)expected_bits, "double byte 7");

    ASSERT(buf[11] == 0x00, "field stop");
    ASSERT(buf_sz == 12, "total size 12");

    thrift_protocol_free(proto);
    thrift_memory_transport_free(raw);
    return 0;
}

int main(void)
{
    fprintf(stdout, "=== c_c11 binary protocol interoperability tests ===\n");

    test_xtruct_wire_format();
    test_bool_vs_byte_wire_format();
    test_list_wire_format();
    test_map_wire_format();
    test_double_wire_format();

    if (failures == 0) {
        fprintf(stdout, "=== all interoperability tests passed ===\n");
    } else {
        fprintf(stderr, "=== %d failures ===\n", failures);
    }
    return failures;
}
