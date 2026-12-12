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

#ifndef THRIFT_UTIL_H
#define THRIFT_UTIL_H

#include <stdint.h>
#include <stddef.h>

#include "thrift/c_c11/thrift.h"
#include "thrift/c_c11/thrift_constants.h"

/*
 * Byte-swap helpers — convert host order to/from network (big-endian).
 *
 * These are inline helpers.  On big-endian platforms they must swap;
 * on little-endian they perform the swap.  The compiler will optimise
 * away no-ops on platforms with native support (bswap, bswap32, etc.).
 */

static inline int32_t thrift_htole32(int32_t host)
{
#ifdef __BYTE_ORDER__
#if __BYTE_ORDER__ == __ORDER_BIG_ENDIAN__
    return host;
#else
    return (int32_t)(
        ((uint32_t)(host) >> SHIFT_24)       |
        ((uint32_t)(host) >> SHIFT_8 & BYTE_MASK) |
        ((uint32_t)(host) << SHIFT_8 & BYTE_MASK) |
        ((uint32_t)(host) << SHIFT_24));
#endif
#endif
    /* Fallback for compilers without __BYTE_ORDER__ */
    return (int32_t)(
        ((uint32_t)(host) >> SHIFT_24)       |
        ((uint32_t)(host) >> SHIFT_8 & BYTE_MASK) |
        ((uint32_t)(host) << SHIFT_8 & BYTE_MASK) |
        ((uint32_t)(host) << SHIFT_24));
}

static inline int16_t thrift_htole16(int16_t host)
{
#ifdef __BYTE_ORDER__
#if __BYTE_ORDER__ == __ORDER_BIG_ENDIAN__
    return host;
#else
    return (int16_t)(
        ((uint16_t)(host) >> SHIFT_8)  |
        ((uint16_t)(host) << SHIFT_8));
#endif
#endif
    return (int16_t)(
        ((uint16_t)(host) >> SHIFT_8)  |
        ((uint16_t)(host) << SHIFT_8));
}

static inline int64_t thrift_htole64(int64_t host)
{
#ifdef __BYTE_ORDER__
#if __BYTE_ORDER__ == __ORDER_BIG_ENDIAN__
    return host;
#else
    return (int64_t)(
        ((uint64_t)(host) >> SHIFT_56)                            |
        ((uint64_t)(host) >> SHIFT_40 & BYTE_MASK)                     |
        ((uint64_t)(host) >> SHIFT_24 & BYTE_MASK)                     |
        ((uint64_t)(host) >> SHIFT_8 & BYTE_MASK)                     |
        ((uint64_t)(host) << SHIFT_8 & BYTE_MASK)                     |
        ((uint64_t)(host) << SHIFT_24 & BYTE_MASK)                     |
        ((uint64_t)(host) << SHIFT_40 & BYTE_MASK)                     |
        ((uint64_t)(host) << SHIFT_56));
#endif
#endif
    return (int64_t)(
        ((uint64_t)(host) >> SHIFT_56)                            |
        ((uint64_t)(host) >> SHIFT_40 & BYTE_MASK)                     |
        ((uint64_t)(host) >> SHIFT_24 & BYTE_MASK)                     |
        ((uint64_t)(host) >> SHIFT_8 & BYTE_MASK)                     |
        ((uint64_t)(host) << SHIFT_8 & BYTE_MASK)                     |
        ((uint64_t)(host) << SHIFT_24 & BYTE_MASK)                     |
        ((uint64_t)(host) << SHIFT_40 & BYTE_MASK)                     |
        ((uint64_t)(host) << SHIFT_56));
}

/* Zigzag encoding for signed integers (used by compact protocol). */
static inline uint32_t thrift_zigzag_i32(int32_t n)
{
    return (uint32_t)(((uint32_t)n << 1) ^ (uint32_t)(n >> ZIGZAG_I32_SIGN));
}

static inline uint64_t thrift_zigzag_i64(int64_t n)
{
    return (uint64_t)(((uint64_t)n << 1) ^ (uint64_t)(n >> ZIGZAG_I64_SIGN));
}

static inline int32_t thrift_unzigzag_i32(uint32_t n)
{
    int32_t sign = (int32_t)(-(int32_t)(n & 1));
    return (int32_t)((n >> 1) ^ (uint32_t)sign);
}

static inline int64_t thrift_unzigzag_i64(uint64_t n)
{
    int64_t sign = (int64_t)(-(int64_t)(n & 1));
    return (int64_t)((n >> 1) ^ (uint64_t)sign);
}

/*
 * Variable-length integer encoding helpers (compact protocol).
 *
 * Writes up to 5 bytes per uint32_t, up to 10 bytes per uint64_t.
 * Returns the number of bytes written.
 */
int thrift_encode_varint(uint8_t *buf, size_t buf_len,
                         uint32_t value);
int thrift_encode_varint64(uint8_t *buf, size_t buf_len,
                           uint64_t value);
int thrift_decode_varint(const uint8_t *buf, size_t buf_len,
                         uint32_t *value_out);
int thrift_decode_varint64(const uint8_t *buf, size_t buf_len,
                           uint64_t *value_out);

/*
 * String utilities — safe, length-aware operations.
 */

/*
 * Duplicate a string into a freshly allocated buffer.
 * Caller must free() the result.
 * Returns THRIFT_STATUS_NOMEM on allocation failure.
 */
thrift_status_t thrift_strdup_dup(const char *src, size_t src_len,
                                  char **dest_out);

/*
 * Safe snprintf wrapper.
 * Returns THRIFT_STATUS_OK on success, THRIFT_STATUS_OVERFLOW if
 * the output was truncated, THRIFT_STATUS_INVAL on bad arguments.
 */
int thrift_snprintf(char *buf, size_t buf_size, const char *fmt, ...);

/*
 * Internal transport write helper — writes exactly N bytes.
 * Public API, but intended for use by protocol/transport modules.
 */
int thrift_transport_write_exact(thrift_transport_t *t,
                                 const uint8_t *buf, size_t n);

/*
 * Log abstraction — currently a no-op, can be wired up later.
 */
typedef enum thrift_log_level {
    THRIFT_LOG_DEBUG,
    THRIFT_LOG_INFO,
    THRIFT_LOG_WARN,
    THRIFT_LOG_ERROR,
} thrift_log_level_t;

void thrift_log(thrift_log_level_t level, const char *module,
                const char *fmt, ...);

#endif /* THRIFT_UTIL_H */
