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

#ifndef THRIFT_CONSTANTS_H
#define THRIFT_CONSTANTS_H

/* ------------------------------------------------------------------ */
/* Wire-format field sizes (binary protocol)                           */
/* ------------------------------------------------------------------ */

#define BINARY_FIELD_HEADER_SIZE    3   /* 1 byte type + 2 bytes id */
#define BINARY_STRING_LEN_SIZE      4   /* 4-byte length prefix */
#define BINARY_MESSAGE_HEADER_SIZE  4   /* 4-byte version */
#define BINARY_I16_SIZE             2
#define BINARY_I32_SIZE             4
#define BINARY_I64_SIZE             8
#define BINARY_DOUBLE_SIZE          8

/* ------------------------------------------------------------------ */
/* Varint encoding / decoding                                          */
/* ------------------------------------------------------------------ */

#define VARINT_DATA_MASK            0x7f
#define VARINT_CONTINUATION_MASK    0x80
#define VARINT_BITS_PER_BYTE        7
#define VARINT_7                    7

#define VARINT32_MAX_BYTES          5
#define VARINT64_MAX_BYTES          10
#define VARINT32_SHIFT_LIMIT        35  /* 5 * 7 */
#define VARINT64_SHIFT_LIMIT        70  /* 10 * 7 */

/* ------------------------------------------------------------------ */
/* C++ TCompactProtocol wire-format type codes (not deltas)              */
/* ------------------------------------------------------------------ */
/* These match C++ detail::compact::TTypeToCType exactly.              */
/* Compact protocol uses absolute type codes, NOT type-deltas.          */

#define COMPACT_CT_STOP          0x00
#define COMPACT_CT_BOOL_TRUE     0x01
#define COMPACT_CT_BOOL_FALSE    0x02
#define COMPACT_CT_BYTE          0x03
#define COMPACT_CT_I16           0x04
#define COMPACT_CT_I32           0x05
#define COMPACT_CT_I64           0x06
#define COMPACT_CT_DOUBLE        0x07
#define COMPACT_CT_STRING        0x08
#define COMPACT_CT_STRUCT        0x09
#define COMPACT_CT_SET           0x0a
#define COMPACT_CT_MAP           0x0b
#define COMPACT_CT_LIST          0x0c
#define COMPACT_CT_UUID          0x0d

/* ------------------------------------------------------------------ */
/* Compact protocol field header bits                                  */
/* ------------------------------------------------------------------ */
/* Low 4 bits: type code (C++ compact type value)                      */
/* High 4 bits: field ID delta (1..15), or 0x0 for extended format    */

#define COMPACT_FIELD_ID_DELTA_EXT 15  /* extended when delta > 15 */

/* ------------------------------------------------------------------ */
/* Big-endian byte shift offsets                                       */
/* ------------------------------------------------------------------ */

#define SHIFT_8                    8
#define SHIFT_16                  16
#define SHIFT_24                  24
#define SHIFT_32                  32
#define SHIFT_40                  40
#define SHIFT_48                  48
#define SHIFT_56                  56

/* ------------------------------------------------------------------ */
/* Byte / nibble masks                                                 */
/* ------------------------------------------------------------------ */

#define BYTE_MASK                  0xff
#define NIBBLE_MASK                0x0f

/* ------------------------------------------------------------------ */
/* Skip type sizes (compact protocol varints)                          */
/* ------------------------------------------------------------------ */

#define SKIP_BOOL_SIZE             1
#define SKIP_I16_SIZE              2
#define SKIP_I32_SIZE              4
#define SKIP_I64_SIZE              8
#define SKIP_DOUBLE_SIZE           8
#define SKIP_FIELD_STOP_SIZE       1

/* ------------------------------------------------------------------ */
/* Common masks / limits                                               */
/* ------------------------------------------------------------------ */

#define MASK_16                    0x0000ffff
#define CHUNK_SIZE                 256
#define MAX_STRING_LENGTH_BYTES    67108864  /* 64 MiB */
#define TRUE_BYTE                  0x01
#define FALSE_BYTE                 0x00
#define ZIGZAG_I32_SIGN            31
#define ZIGZAG_I64_SIGN            63

/* ------------------------------------------------------------------ */
/* Skip type sizes                                                   */
/* ------------------------------------------------------------------ */

#define SKIP_BOOL_SIZE             1
#define SKIP_I16_SIZE              2
#define SKIP_I32_SIZE              4
#define SKIP_I64_SIZE              8
#define SKIP_DOUBLE_SIZE           8
#define SKIP_FIELD_STOP_SIZE       1

/* ------------------------------------------------------------------ */
/* Common masks / limits                                               */
/* ------------------------------------------------------------------ */

#define MASK_16                    0x0000ffff
#define CHUNK_SIZE                 256
#define MAX_STRING_LENGTH_BYTES    67108864  /* 64 MiB */
#define TRUE_BYTE                  0x01
#define FALSE_BYTE                 0x00
#define ZIGZAG_I32_SIGN            31
#define ZIGZAG_I64_SIGN            63

#endif /* THRIFT_CONSTANTS_H */
