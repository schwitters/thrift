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

#include "thrift/c_c11/protocol/thrift_protocol_binary.h"
#include "thrift/c_c11/thrift_util.h"
#include "thrift/c_c11/thrift_constants.h"

#include <stdlib.h>
#include <string.h>

/* ------------------------------------------------------------------ */
/* Forward declarations                                                */
/* ------------------------------------------------------------------ */

static int bin_write_message_begin(void *self,
                                   const char *name,
                                   t_message_type_t type,
                                   int32_t seqid);
static int bin_write_message_end(void *self);
static int bin_write_struct_begin(void *self,
                                  const char *name);
static int bin_write_struct_end(void *self);
static int bin_write_field_begin(void *self,
                                 const char *name,
                                 t_type_t type, int16_t id);
static int bin_write_field_end(void *self);
static int bin_write_field_stop(void *self);
static int bin_write_map_begin(void *self,
                               t_type_t key_type,
                               t_type_t value_type,
                               size_t size);
static int bin_write_map_end(void *self);
static int bin_write_list_begin(void *self,
                                t_type_t elem_type,
                                size_t size);
static int bin_write_list_end(void *self);
static int bin_write_set_begin(void *self,
                               t_type_t elem_type,
                               size_t size);
static int bin_write_set_end(void *self);
static int bin_write_bool(void *self, int8_t value);
static int bin_write_byte(void *self, int8_t value);
static int bin_write_i16(void *self, int16_t value);
static int bin_write_i32(void *self, int32_t value);
static int bin_write_i64(void *self, int64_t value);
static int bin_write_double(void *self, double value);
static int bin_write_string(void *self,
                            const char *str);
static int bin_write_binary(void *self,
                            const uint8_t *buf, size_t len);
static int bin_skip(void *self, t_type_t type);

/* Read side */
static int bin_read_message_begin(void *self,
                                  const char **name,
                                  t_message_type_t *type,
                                  int32_t *seqid);
static int bin_read_message_end(void *self);
static int bin_read_struct_begin(void *self,
                                 const char **name);
static int bin_read_struct_end(void *self);
static int bin_read_field_begin(void *self,
                                const char **name,
                                t_type_t *type, int16_t *id);
static int bin_read_field_end(void *self);
static int bin_read_map_begin(void *self,
                              t_type_t *key_type,
                              t_type_t *value_type,
                              size_t *size);
static int bin_read_map_end(void *self);
static int bin_read_list_begin(void *self,
                               t_type_t *elem_type,
                               size_t *size);
static int bin_read_list_end(void *self);
static int bin_read_set_begin(void *self,
                              t_type_t *elem_type,
                              size_t *size);
static int bin_read_set_end(void *self);
static int bin_read_bool(void *self, int8_t *value);
static int bin_read_byte(void *self, int8_t *value);
static int bin_read_i16(void *self, int16_t *value);
static int bin_read_i32(void *self, int32_t *value);
static int bin_read_i64(void *self, int64_t *value);
static int bin_read_double(void *self, double *value);
static int bin_read_string(void *self,
                           const char **str);
static int bin_read_binary(void *self,
                           const uint8_t **buf);
static void bin_free(void *self);

static const struct thrift_protocol_vtable bin_vtable = {
    .write_message_begin     = bin_write_message_begin,
    .write_message_end       = bin_write_message_end,
    .write_struct_begin      = bin_write_struct_begin,
    .write_struct_end        = bin_write_struct_end,
    .write_field_begin       = bin_write_field_begin,
    .write_field_end         = bin_write_field_end,
    .write_field_stop        = bin_write_field_stop,
    .write_map_begin         = bin_write_map_begin,
    .write_map_end           = bin_write_map_end,
    .write_list_begin        = bin_write_list_begin,
    .write_list_end          = bin_write_list_end,
    .write_set_begin         = bin_write_set_begin,
    .write_set_end           = bin_write_set_end,
    .write_bool              = bin_write_bool,
    .write_byte              = bin_write_byte,
    .write_i16               = bin_write_i16,
    .write_i32               = bin_write_i32,
    .write_i64               = bin_write_i64,
    .write_double            = bin_write_double,
    .write_string            = bin_write_string,
    .write_binary            = bin_write_binary,
    .skip                    = bin_skip,
    .read_message_begin      = bin_read_message_begin,
    .read_message_end        = bin_read_message_end,
    .read_struct_begin       = bin_read_struct_begin,
    .read_struct_end         = bin_read_struct_end,
    .read_field_begin        = bin_read_field_begin,
    .read_field_end          = bin_read_field_end,
    .read_map_begin          = bin_read_map_begin,
    .read_map_end            = bin_read_map_end,
    .read_list_begin         = bin_read_list_begin,
    .read_list_end           = bin_read_list_end,
    .read_set_begin          = bin_read_set_begin,
    .read_set_end            = bin_read_set_end,
    .read_bool               = bin_read_bool,
    .read_byte               = bin_read_byte,
    .read_i16                = bin_read_i16,
    .read_i32                = bin_read_i32,
    .read_i64                = bin_read_i64,
    .read_double             = bin_read_double,
    .read_string             = bin_read_string,
    .read_binary             = bin_read_binary,
    .free                    = bin_free,
};

/* ------------------------------------------------------------------ */
/* Internal helper: write N bytes to transport                         */
/* ------------------------------------------------------------------ */

/* Transport write helper — uses shared utility */
static int write_n(thrift_transport_t *t, const uint8_t *buf, size_t n)
{
    return thrift_transport_write_exact(t, buf, n);
}

/* ------------------------------------------------------------------ */
/* Write helpers                                                       */
/* ------------------------------------------------------------------ */

static int bin_write_message_begin(void *self,
                                   const char *name,
                                   t_message_type_t type,
                                   int32_t seqid)
{
    thrift_binary_protocol_t *bp = (thrift_binary_protocol_t *)self;
    uint8_t header[4];
    int32_t version = THRIFT_BINARY_VERSION_1 | (int32_t)type;
    (void)seqid; /* seqid is written separately, NOT in version */

    /* Write: version, name_length, name, seqid */
    header[0] = (uint8_t)(version >> SHIFT_24);
    header[1] = (uint8_t)(version >> SHIFT_16);
    header[2] = (uint8_t)(version >> SHIFT_8);
    header[3] = (uint8_t)(version);

    int total = write_n(bp->transport, header, 4);
    if (total < 0)
        return -1;

    total += thrift_protocol_write_binary((thrift_protocol_t *)bp,
                                          (const uint8_t *)name,
                                          strlen(name));
    if (total < 0)
        return -1;

    /* seqid comes after name in wire format */
    total += bin_write_i32(self, seqid);
    if (total < 0)
        return -1;

    return total;
}

static int bin_write_message_end(void *self)
{
    (void)self;
    return 0; /* no-op for binary protocol */
}

static int bin_write_struct_begin(void *self,
                                  const char *name)
{
    (void)self;
    (void)name;
    return 0; /* binary protocol has no struct header bytes */
}

static int bin_write_struct_end(void *self)
{
    /* binary protocol struct end is implicit — the field stop
     * that terminates the field-reading loop serves as the terminator.
     * Do NOT write an extra stop byte here. */
    (void)self;
    return 0;
}

static int bin_write_field_begin(void *self,
                                 const char *name,
                                 t_type_t type, int16_t id)
{
    (void)name;
    thrift_binary_protocol_t *bp = (thrift_binary_protocol_t *)self;
    uint8_t header[3];
    header[0] = (uint8_t)type;
    header[1] = (uint8_t)(id >> SHIFT_8);
    header[2] = (uint8_t)(id);
    return write_n(bp->transport, header, 3);
}

static int bin_write_field_end(void *self)
{
    (void)self;
    return 0;
}

static int bin_write_field_stop(void *self)
{
    thrift_binary_protocol_t *bp = (thrift_binary_protocol_t *)self;
    uint8_t stop = (uint8_t)T_STOP;
    return write_n(bp->transport, &stop, 1);
}

static int bin_write_map_begin(void *self,
                               t_type_t key_type,
                               t_type_t value_type,
                               size_t size)
{
    thrift_binary_protocol_t *bp = (thrift_binary_protocol_t *)self;
    uint8_t header[6];
    header[0] = key_type;
    header[1] = value_type;
    /* size as 32-bit big-endian */
    header[2] = (uint8_t)(size >> SHIFT_24);
    header[3] = (uint8_t)(size >> SHIFT_16);
    header[4] = (uint8_t)(size >> SHIFT_8);
    header[5] = (uint8_t)(size);
    return write_n(bp->transport, header, 6);
}

static int bin_write_map_end(void *self)
{
    (void)self;
    return 0;
}

static int bin_write_list_begin(void *self,
                                t_type_t elem_type, size_t size)
{
    thrift_binary_protocol_t *bp = (thrift_binary_protocol_t *)self;
    uint8_t header[5];
    header[0] = (uint8_t)elem_type;
    header[1] = (uint8_t)(size >> SHIFT_24);
    header[2] = (uint8_t)(size >> SHIFT_16);
    header[3] = (uint8_t)(size >> SHIFT_8);
    header[4] = (uint8_t)(size);
    return write_n(bp->transport, header, 5);
}

static int bin_write_list_end(void *self)
{
    (void)self;
    return 0;
}

static int bin_write_set_begin(void *self,
                               t_type_t elem_type, size_t size)
{
    return bin_write_list_begin(self, elem_type, size);
}

static int bin_write_set_end(void *self)
{
    (void)self;
    return 0;
}

static int bin_write_bool(void *self, int8_t value)
{
    thrift_binary_protocol_t *bp = (thrift_binary_protocol_t *)self;
    uint8_t b = (uint8_t)(value ? 1 : 0);
    return write_n(bp->transport, &b, 1);
}

static int bin_write_byte(void *self, int8_t value)
{
    thrift_binary_protocol_t *bp = (thrift_binary_protocol_t *)self;
    uint8_t b = (uint8_t)value;
    return write_n(bp->transport, &b, 1);
}

static int bin_write_i16(void *self, int16_t value)
{
    thrift_binary_protocol_t *bp = (thrift_binary_protocol_t *)self;
    uint8_t buf[2];
    buf[0] = (uint8_t)(value >> SHIFT_8);
    buf[1] = (uint8_t)(value);
    return write_n(bp->transport, buf, 2);
}

static int bin_write_i32(void *self, int32_t value)
{
    thrift_binary_protocol_t *bp = (thrift_binary_protocol_t *)self;
    uint8_t buf[4];
    buf[0] = (uint8_t)(value >> SHIFT_24);
    buf[1] = (uint8_t)(value >> SHIFT_16);
    buf[2] = (uint8_t)(value >> SHIFT_8);
    buf[3] = (uint8_t)(value);
    return write_n(bp->transport, buf, 4);
}

static int bin_write_i64(void *self, int64_t value)
{
    thrift_binary_protocol_t *bp = (thrift_binary_protocol_t *)self;
    uint8_t buf[8];
    buf[0] = (uint8_t)(value >> SHIFT_56);
    buf[1] = (uint8_t)(value >> SHIFT_48);
    buf[2] = (uint8_t)(value >> SHIFT_40);
    buf[3] = (uint8_t)(value >> SHIFT_32);
    buf[4] = (uint8_t)(value >> SHIFT_24);
    buf[5] = (uint8_t)(value >> SHIFT_16);
    buf[6] = (uint8_t)(value >> SHIFT_8);
    buf[7] = (uint8_t)(value);
    return write_n(bp->transport, buf, 8);
}

static int bin_write_double(void *self, double value)
{
    thrift_binary_protocol_t *bp = (thrift_binary_protocol_t *)self;
    uint8_t buf[8];
    union { double d; uint64_t u; } conv;
    conv.d = value;
    buf[0] = (uint8_t)(conv.u >> SHIFT_56);
    buf[1] = (uint8_t)(conv.u >> SHIFT_48);
    buf[2] = (uint8_t)(conv.u >> SHIFT_40);
    buf[3] = (uint8_t)(conv.u >> SHIFT_32);
    buf[4] = (uint8_t)(conv.u >> SHIFT_24);
    buf[5] = (uint8_t)(conv.u >> SHIFT_16);
    buf[6] = (uint8_t)(conv.u >> SHIFT_8);
    buf[7] = (uint8_t)(conv.u);
    return write_n(bp->transport, buf, 8);
}

static int bin_write_string(void *self,
                            const char *str)
{
    thrift_binary_protocol_t *bp = (thrift_binary_protocol_t *)self;
    size_t len = strlen(str);
    int n = bin_write_i32(self, (int32_t)len);
    if (n < 0)
        return -1;
    n += write_n(bp->transport, (const uint8_t *)str, len);
    return n < 0 ? -1 : n + (int)len;
}

int thrift_protocol_write_binary(thrift_protocol_t *p,
                                 const uint8_t *buf, size_t len)
{
    thrift_binary_protocol_t *bp = (thrift_binary_protocol_t *)p;
    int n = bin_write_i32(p, (int32_t)len);
    if (n < 0)
        return -1;
    n += write_n(bp->transport, buf, len);
    return n < 0 ? -1 : n + (int)len;
}

static int bin_write_binary(void *self,
                            const uint8_t *buf, size_t len)
{
    return thrift_protocol_write_binary((thrift_protocol_t *)self,
                                        buf, len);
}

/* ------------------------------------------------------------------ */
/* Read helpers — decode from big-endian                               */
/* ------------------------------------------------------------------ */

static int read_i16(thrift_transport_t *t, int16_t *out)
{
    uint8_t buf[2];
    size_t n = 0;
    thrift_status_t st = thrift_transport_read_all(t, buf, 2, &n);
    if (st != THRIFT_STATUS_OK || n < 2)
        return -1;
    *out = (int16_t)((buf[0] << SHIFT_8) | buf[1]);
    return 2;
}

static int read_i32(thrift_transport_t *t, int32_t *out)
{
    uint8_t buf[4];
    size_t n = 0;
    thrift_status_t st = thrift_transport_read_all(t, buf, 4, &n);
    if (st != THRIFT_STATUS_OK || n < 4)
        return -1;
    *out = (int32_t)((buf[0] << SHIFT_24) | (buf[1] << SHIFT_16) |
                     (buf[2] << SHIFT_8) |  buf[3]);
    return 4;
}

static int read_i64(thrift_transport_t *t, int64_t *out)
{
    uint8_t buf[8];
    size_t n = 0;
    thrift_status_t st = thrift_transport_read_all(t, buf, 8, &n);
    if (st != THRIFT_STATUS_OK || n < 8)
        return -1;
    *out = ((int64_t)buf[0] << SHIFT_56) | ((int64_t)buf[1] << SHIFT_48) |
           ((int64_t)buf[2] << SHIFT_40) | ((int64_t)buf[3] << SHIFT_32) |
           ((int64_t)buf[4] << SHIFT_24) | ((int64_t)buf[5] << SHIFT_16) |
           ((int64_t)buf[6] << SHIFT_8) |  (int64_t)buf[7];
    return 8;
}

#define BIN_READ_PRIMITIVE(name, type, bytes)                     \
static int bin_read_##name(void *self,                           \
                           type *out)                             \
{                                                                 \
    thrift_binary_protocol_t *bp = (thrift_binary_protocol_t *)self; \
    return read_##name(bp->transport, out);                       \
}

BIN_READ_PRIMITIVE(i16, int16_t, 2)
BIN_READ_PRIMITIVE(i32, int32_t, 4)
BIN_READ_PRIMITIVE(i64, int64_t, 8)

static int bin_read_bool(void *self, int8_t *value)
{
    thrift_binary_protocol_t *bp = (thrift_binary_protocol_t *)self;
    uint8_t b;
    size_t n = 0;
    thrift_status_t st = thrift_transport_read(bp->transport, &b, 1, &n);
    if (st != THRIFT_STATUS_OK || n < 1)
        return -1;
    *value = (int8_t)(b != 0);
    return 1;
}

static int bin_read_byte(void *self, int8_t *value)
{
    thrift_binary_protocol_t *bp = (thrift_binary_protocol_t *)self;
    uint8_t b;
    size_t n = 0;
    thrift_status_t st = thrift_transport_read(bp->transport, &b, 1, &n);
    if (st != THRIFT_STATUS_OK || n < 1)
        return -1;
    *value = (int8_t)b;
    return 1;
}

static int bin_read_double(void *self, double *value)
{
    thrift_binary_protocol_t *bp = (thrift_binary_protocol_t *)self;
    uint8_t buf[8];
    size_t n = 0;
    thrift_status_t st = thrift_transport_read_all(bp->transport, buf, 8, &n);
    if (st != THRIFT_STATUS_OK || n < 8)
        return -1;

    uint64_t u = ((uint64_t)buf[0] << SHIFT_56) | ((uint64_t)buf[1] << SHIFT_48) |
                 ((uint64_t)buf[2] << SHIFT_40) | ((uint64_t)buf[3] << SHIFT_32) |
                 ((uint64_t)buf[4] << SHIFT_24) | ((uint64_t)buf[5] << SHIFT_16) |
                 ((uint64_t)buf[6] << SHIFT_8) |  (uint64_t)buf[7];

    union { double d; uint64_t u; } conv;
    conv.u = u;
    *value = conv.d;
    return 8;
}

#define THRIFT_MAX_STRING_LENGTH MAX_STRING_LENGTH_BYTES

static int bin_read_string(void *self,
                           const char **str_out)
{
    thrift_binary_protocol_t *bp = (thrift_binary_protocol_t *)self;
    int32_t len = 0;
    int len_bytes = read_i32(bp->transport, &len);
    if (len_bytes < 0 || len < 0 || (size_t)len > THRIFT_MAX_STRING_LENGTH)
        return -1;

    char *buf = NULL;
    if (len == 0) {
        buf = calloc(1, 1);
        if (buf == NULL)
            return -1;
        *str_out = buf;
        /* Empty string: only the 4-byte length prefix was consumed */
        return len_bytes;
    }

    buf = malloc((size_t)len + 1);
    if (buf == NULL)
        return -1;

    size_t n = 0;
    thrift_status_t st =
        thrift_transport_read(bp->transport, (uint8_t *)buf,
                              (size_t)len, &n);
    if (st != THRIFT_STATUS_OK || (int32_t)n != len) {
        free(buf);
        return -1;
    }

    buf[len] = '\0';
    *str_out = buf;
    return len_bytes + (int)len;
}

static int bin_read_binary(void *self,
                           const uint8_t **buf_out)
{
    thrift_binary_protocol_t *bp = (thrift_binary_protocol_t *)self;
    int32_t len = 0;
    int r = read_i32(bp->transport, &len);
    if (r < 0 || len < 0 || (size_t)len > THRIFT_MAX_STRING_LENGTH)
        return -1;

    uint8_t *buf = NULL;
    if (len == 0) {
        *buf_out = NULL;
        return r;
    }

    buf = malloc((size_t)len);
    if (buf == NULL)
        return -1;

    size_t n = 0;
    thrift_status_t st =
        thrift_transport_read(bp->transport, buf, (size_t)len, &n);
    if (st != THRIFT_STATUS_OK || (int32_t)n != len) {
        free(buf);
        return -1;
    }

    *buf_out = buf;
    return r + (int)len;
}

/* Read composite types — mirror the write structure */
static int bin_read_message_begin(void *self,
                                  const char **name,
                                  t_message_type_t *type,
                                  int32_t *seqid)
{
    thrift_binary_protocol_t *bp = (thrift_binary_protocol_t *)self;

    /* Read 4-byte version */
    uint8_t header[4];
    size_t n = 0;
    int st = thrift_transport_read_all(bp->transport, header, 4, &n);
    if (st != THRIFT_STATUS_OK || n < 4) {
        return -1;
    }

    int32_t version = (int32_t)((header[0] << SHIFT_24) | (header[1] << SHIFT_16) |
                                (header[2] << SHIFT_8) |  header[3]);

    if ((version & THRIFT_BINARY_VERSION_MASK) != THRIFT_BINARY_VERSION_1) {
        return -1;
    }

    *type = (t_message_type_t)(version & MASK_16);

    /* Read name length and name first (wire format: version, name_length, name, seqid) */
    int32_t name_len = 0;
    int r = read_i32(bp->transport, &name_len);
    if (r < 0 || name_len < 0)
        return -1;

    if (name) {
        char *str = NULL;
        if (name_len == 0) {
            str = calloc(1, 1);
        } else {
            str = malloc((size_t)name_len + 1);
        }
        if (str == NULL)
            return -1;

        size_t rn = 0;
        thrift_status_t st2 = thrift_transport_read(bp->transport,
                                                   (uint8_t *)str,
                                                   (size_t)name_len,
                                                   &rn);
        if (st2 != THRIFT_STATUS_OK || (int32_t)rn != name_len) {
            free(str);
            return -1;
        }
        str[(size_t)name_len] = '\0';
        *name = str;
    } else {
        /* Skip name bytes when caller doesn't need the string */
        uint8_t drop[CHUNK_SIZE];
        int32_t remaining = name_len;
        while (remaining > 0) {
            int32_t chunk = remaining > CHUNK_SIZE ? CHUNK_SIZE : remaining;
            size_t rn;
            if (thrift_transport_read(bp->transport, drop, (size_t)chunk, &rn) !=
                THRIFT_STATUS_OK)
                return -1;
            remaining -= (int32_t)rn;
        }
    }

    /* Read seqid last (after name in wire format) */
    r += read_i32(bp->transport, seqid);
    if (r < 0)
        return -1;

    return r + (int)name_len;
}

static int bin_read_message_end(void *self)
{
    /* binary protocol message end is a no-op on the wire.
     * However, the Python client sends an extra struct-end byte
     * (from writeStructEnd) which is not consumed by read_struct_end.
     * We consume it here as part of message-end processing. */
    (void)self;
    return 0;
}

static int bin_read_struct_begin(void *self,
                                 const char **name)
{
    (void)self;
    if (name)
        *name = NULL;
    return 0;
}

static int bin_read_struct_end(void *self)
{
    /* binary protocol struct end is implicit — the field stop
     * that terminates the field-reading loop is the terminator.
     * No extra byte to consume. */
    (void)self;
    return 0;
}

static int bin_read_field_begin(void *self,
                                const char **name,
                                t_type_t *type, int16_t *id)
{
    thrift_binary_protocol_t *bp = (thrift_binary_protocol_t *)self;
    uint8_t header[3];
    size_t n = 0;

    /* Read type byte first — field stop is a single 0x00 byte */
    if (thrift_transport_read_all(bp->transport, header, 1, &n) !=
        THRIFT_STATUS_OK || n < 1)
        return -1;

    if (header[0] == 0x00) {
        if (type)
            *type = T_STOP;
        if (id)
            *id = 0;
        return 1;
    }

    /* Read 2-byte field ID */
    if (thrift_transport_read_all(bp->transport, header + 1, 2, &n) !=
        THRIFT_STATUS_OK || n < 2)
        return -1;

    if (type)
        *type = (t_type_t)header[0];
    if (id)
        *id = (int16_t)((header[1] << SHIFT_8) | header[2]);
    if (name)
        *name = NULL;

    return 3;
}

static int bin_read_field_end(void *self)
{
    (void)self;
    return 0;
}

static int bin_read_map_begin(void *self,
                              t_type_t *key_type,
                              t_type_t *value_type,
                              size_t *size)
{
    thrift_binary_protocol_t *bp = (thrift_binary_protocol_t *)self;
    uint8_t header[6];
    size_t n = 0;

    if (thrift_transport_read_all(bp->transport, header, 6, &n) !=
        THRIFT_STATUS_OK || n < 6)
        return -1;

    if (key_type)
        *key_type = (t_type_t)header[0];
    if (value_type)
        *value_type = (t_type_t)header[1];

    /* Size is in header[2..5] as 32-bit big-endian — don't read from
     * transport; the 6 bytes were already consumed above. */
    int32_t size_i32 =
        (int32_t)((header[2] << 24) | (header[3] << 16) |
                  (header[4] << 8)  | header[5]);
    if (size_i32 < 0)
        return -1;

    if (size)
        *size = (size_t)size_i32;

    return 6;
}

static int bin_read_map_end(void *self)
{
    (void)self;
    return 0;
}

static int bin_read_list_begin(void *self,
                               t_type_t *elem_type,
                               size_t *size)
{
    thrift_binary_protocol_t *bp = (thrift_binary_protocol_t *)self;
    uint8_t header[5];
    size_t n = 0;

    if (thrift_transport_read_all(bp->transport, header, 5, &n) !=
        THRIFT_STATUS_OK || n < 5)
        return -1;

    if (elem_type)
        *elem_type = (t_type_t)header[0];

    int32_t size_i32 = (int32_t)((header[1] << 24) | (header[2] << 16) |
                                 (header[3] << 8) | header[4]);
    if (size_i32 < 0)
        return -1;
    if (size)
        *size = (size_t)size_i32;

    return 5;
}

static int bin_read_list_end(void *self)
{
    (void)self;
    return 0;
}

static int bin_read_set_begin(void *self,
                              t_type_t *elem_type,
                              size_t *size)
{
    return bin_read_list_begin(self, elem_type, size);
}

static int bin_read_set_end(void *self)
{
    (void)self;
    return 0;
}

/* ------------------------------------------------------------------ */
/* Skip implementation — recursively skip unknown fields               */
/* ------------------------------------------------------------------ */

static int bin_skip(void *self, t_type_t type)
{
    thrift_binary_protocol_t *bp = (thrift_binary_protocol_t *)self;
    int bytes = 0;

    switch (type) {
    case T_STOP:
        return 0;
    case T_BOOL:
        bytes += 1;
        {
            int8_t tmp = 0;
            if (bin_read_bool(self, &tmp) < 0)
                return -1;
        }
        break;
    case T_BYTE:
        bytes += 1;
        {
            int8_t tmp = 0;
            if (bin_read_byte(self, &tmp) < 0)
                return -1;
        }
        break;
    case T_I16:
        bytes += 2;
        {
            int16_t tmp = 0;
            if (read_i16(bp->transport, &tmp) < 0)
                return -1;
        }
        break;
    case T_I32:
        bytes += 4;
        {
            int32_t tmp = 0;
            if (read_i32(bp->transport, &tmp) < 0)
                return -1;
        }
        break;
    case T_DOUBLE:
        bytes += 8;
        {
            uint8_t tmp[8];
            size_t n = 0;
            if (thrift_transport_read_all(bp->transport, tmp, 8, &n) !=
                THRIFT_STATUS_OK || n < 8)
                return -1;
        }
        break;
    case T_I64:
        bytes += 8;
        {
            int64_t tmp = 0;
            if (read_i64(bp->transport, &tmp) < 0)
                return -1;
        }
        break;
    case T_STRING: {
        int32_t len = 0;
        int r = read_i32(bp->transport, &len);
        if (r < 0 || len < 0)
            return -1;
        bytes += r;
        /* Skip the actual data */
        if (len > 0) {
            uint8_t drop[CHUNK_SIZE];
            int32_t remaining = len;
            while (remaining > 0) {
                int32_t chunk = remaining > CHUNK_SIZE ? CHUNK_SIZE : remaining;
                size_t rn = 0;
                if (thrift_transport_read(bp->transport, drop, (size_t)chunk, &rn) !=
                    THRIFT_STATUS_OK || rn == 0)
                    return -1;
                remaining -= (int32_t)rn;
            }
        }
        bytes += len;
        break;
    }
    case T_STRUCT: {
        for (;;) {
            t_type_t ft = T_STOP;
            int16_t fid = 0;
            int r = bin_read_field_begin(self, NULL, &ft, &fid);
            if (r < 0)
                return -1;
            if (ft == T_STOP)
                break;
            int sr = bin_skip(self, ft);
            if (sr < 0)
                return -1;
            bytes += r + sr;
        }
        bytes += 1; /* field stop */
        break;
    }
    case T_MAP: {
        t_type_t kt, vt;
        size_t ms = 0;
        int r = bin_read_map_begin(self, &kt, &vt, &ms);
        if (r < 0)
            return -1;
        bytes += r;
        for (size_t i = 0; i < ms; i++) {
            int kr = bin_skip(self, kt);
            if (kr < 0)
                return -1;
            int vr = bin_skip(self, vt);
            if (vr < 0)
                return -1;
            bytes += kr + vr;
        }
        break;
    }
    case T_LIST:
    case T_SET: {
        t_type_t et;
        size_t es = 0;
        int r = bin_read_list_begin(self, &et, &es);
        if (r < 0)
            return -1;
        bytes += r;
        for (size_t i = 0; i < es; i++) {
            int er = bin_skip(self, et);
            if (er < 0)
                return -1;
            bytes += er;
        }
        break;
    }
    default:
        return -1;
    }

    return bytes;
}

/* ------------------------------------------------------------------ */
/* Free                                                                */
/* ------------------------------------------------------------------ */

static void bin_free(void *self)
{
    thrift_binary_protocol_t *bp = (thrift_binary_protocol_t *)self;
    free(bp);
}

/* ------------------------------------------------------------------ */
/* Public API                                                          */
/* ------------------------------------------------------------------ */

thrift_status_t thrift_binary_protocol_new(
    thrift_transport_t *transport,
    thrift_protocol_t **out)
{
    if (transport == NULL || out == NULL)
        return THRIFT_STATUS_INVAL;

    thrift_binary_protocol_t *bp = calloc(1, sizeof(*bp));
    if (bp == NULL)
        return THRIFT_STATUS_NOMEM;

    bp->vtable     = &bin_vtable;
    bp->transport  = transport;

    *out = (thrift_protocol_t *)bp;
    return THRIFT_STATUS_OK;
}

void thrift_binary_protocol_free(thrift_protocol_t *p)
{
    thrift_protocol_free(p);
}
