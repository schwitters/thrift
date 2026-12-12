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
#include "thrift/c_c11/thrift_constants.h"

#include <stdlib.h>
#include <string.h>
#include <stdarg.h>
#include <stdio.h>

/* ------------------------------------------------------------------ */
/* Variable-length integer encoding (compact protocol)                 */
/* ------------------------------------------------------------------ */

int thrift_encode_varint(uint8_t *buf, size_t buf_len,
                         uint32_t value)
{
    int bytes = 0;

    if (buf == NULL)
        return -1;

    do {
        if ((size_t)bytes >= buf_len)
            return -1;

        if (value <= VARINT_DATA_MASK) {
            buf[bytes] = (uint8_t)value;
            bytes++;
            break;
        }

        buf[bytes] = (uint8_t)((value & VARINT_DATA_MASK) | VARINT_CONTINUATION_MASK);
        bytes++;
        value >>= 7;
    } while (1);

    return bytes;
}

int thrift_encode_varint64(uint8_t *buf, size_t buf_len,
                           uint64_t value)
{
    int bytes = 0;

    if (buf == NULL)
        return -1;

    do {
        if ((size_t)bytes >= buf_len)
            return -1;

        if (value <= VARINT_DATA_MASK) {
            buf[bytes] = (uint8_t)value;
            bytes++;
            break;
        }

        buf[bytes] = (uint8_t)((value & VARINT_DATA_MASK) | VARINT_CONTINUATION_MASK);
        bytes++;
        value >>= 7;
    } while (1);

    return bytes;
}

int thrift_decode_varint(const uint8_t *buf, size_t buf_len,
                         uint32_t *value_out)
{
    uint32_t value = 0;
    int shift = 0;
    int bytes = 0;

    if (buf == NULL || value_out == NULL)
        return -1;

    do {
        if ((size_t)bytes >= buf_len)
            return -1;

        uint8_t b = buf[bytes];
        bytes++;

        if (shift >= VARINT32_SHIFT_LIMIT)
            return -1; /* overflow */

        value |= (uint32_t)(b & VARINT_DATA_MASK) << shift;
        shift += VARINT_BITS_PER_BYTE;

        if ((b & 0x80) == 0)
            break;
    } while (1);

    *value_out = value;
    return bytes;
}

int thrift_decode_varint64(const uint8_t *buf, size_t buf_len,
                           uint64_t *value_out)
{
    uint64_t value = 0;
    int shift = 0;
    int bytes = 0;

    if (buf == NULL || value_out == NULL)
        return -1;

    do {
        if ((size_t)bytes >= buf_len)
            return -1;

        uint8_t b = buf[bytes];
        bytes++;

        if (shift >= VARINT64_SHIFT_LIMIT)
            return -1; /* overflow */

        value |= (uint64_t)(b & VARINT_DATA_MASK) << shift;
        shift += VARINT_BITS_PER_BYTE;

        if ((b & 0x80) == 0)
            break;
    } while (1);

    *value_out = value;
    return bytes;
}

/* ------------------------------------------------------------------ */
/* String utilities                                                    */
/* ------------------------------------------------------------------ */

thrift_status_t thrift_strdup_dup(const char *src, size_t src_len,
                                  char **dest_out)
{
    if (src == NULL || dest_out == NULL)
        return THRIFT_STATUS_INVAL;

    char *dest = malloc(src_len + 1);
    if (dest == NULL)
        return THRIFT_STATUS_NOMEM;

    memcpy(dest, src, src_len);
    dest[src_len] = '\0';

    *dest_out = dest;
    return THRIFT_STATUS_OK;
}

int thrift_snprintf(char *buf, size_t buf_size, const char *fmt, ...)
{
    va_list ap;
    int ret;

    if (buf == NULL || buf_size == 0 || fmt == NULL)
        return -1;

    va_start(ap, fmt);
    ret = vsnprintf(buf, buf_size, fmt, ap);
    va_end(ap);

    if (ret < 0)
        return -1;

    return (size_t)ret >= buf_size ? (int)buf_size : ret;
}

/* ------------------------------------------------------------------ */
/* Internal transport write helper                                     */
/* ------------------------------------------------------------------ */

#include "thrift/c_c11/transport/thrift_transport.h"

int thrift_transport_write_exact(thrift_transport_t *t,
                                 const uint8_t *buf, size_t n)
{
    size_t written = 0;
    thrift_status_t st = thrift_transport_write(t, buf, n, &written);
    if (st != THRIFT_STATUS_OK || written != n)
        return -1;
    return (int)n;
}

/* ------------------------------------------------------------------ */
/* Log abstraction (no-op placeholder)                                 */
/* ------------------------------------------------------------------ */

void thrift_log(thrift_log_level_t level, const char *module,
                const char *fmt, ...)
{
    (void)level;
    (void)module;
    (void)fmt;
    /* TODO: wire up a central logging backend later */
}
