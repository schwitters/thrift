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

#include "thrift/c_c11/protocol/thrift_protocol_compact.h"
#include "thrift/c_c11/thrift_util.h"
#include "thrift/c_c11/thrift_constants.h"

#include <stdlib.h>
#include <string.h>

#define THRIFT_MAX_STRING_LENGTH MAX_STRING_LENGTH_BYTES

/* ------------------------------------------------------------------ */
/* Forward declarations (correct signatures matching vtable)            */
/* ------------------------------------------------------------------ */

static int compact_write_message_begin(void *self,
                                       const char *name,
                                       t_message_type_t type,
                                       int32_t seqid);
static int compact_write_message_end(void *self);
static int compact_write_struct_begin(void *self,
                                      const char *name);
static int compact_write_struct_end(void *self);
static int compact_write_field_begin(void *self,
                                     const char *name,
                                     t_type_t type, int16_t id);
static int compact_write_field_end(void *self);
static int compact_write_field_stop(void *self);
static int compact_write_map_begin(void *self,
                                   t_type_t key_type,
                                   t_type_t value_type,
                                   size_t size);
static int compact_write_map_end(void *self);
static int compact_write_list_begin(void *self,
                                    t_type_t elem_type,
                                    size_t size);
static int compact_write_list_end(void *self);
static int compact_write_set_begin(void *self,
                                   t_type_t elem_type,
                                   size_t size);
static int compact_write_set_end(void *self);
static int compact_write_bool(void *self, int8_t value);
static int compact_write_byte(void *self, int8_t value);
static int compact_write_i16(void *self, int16_t value);
static int compact_write_i32(void *self, int32_t value);
static int compact_write_i64(void *self, int64_t value);
static int compact_write_double(void *self,
                                double value);
static int compact_write_string(void *self,
                                const char *str);
static int compact_write_binary(void *self,
                                const uint8_t *buf, size_t len);
static int compact_skip(void *self, t_type_t type);
static int compact_skip_i32(void *self, int32_t value);
static int compact_skip_i64(void *self, int64_t value);

static int compact_read_message_begin(void *self,
                                      const char **name,
                                      t_message_type_t *type,
                                      int32_t *seqid);
static int compact_read_message_end(void *self);
static int compact_read_struct_begin(void *self,
                                     const char **name);
static int compact_read_struct_end(void *self);
static int compact_read_field_begin(void *self,
                                    const char **name,
                                    t_type_t *type, int16_t *id);
static int compact_read_field_end(void *self);
static int compact_read_map_begin(void *self,
                                  t_type_t *key_type,
                                  t_type_t *value_type,
                                  size_t *size);
static int compact_read_map_end(void *self);
static int compact_read_list_begin(void *self,
                                   t_type_t *elem_type,
                                   size_t *size);
static int compact_read_list_end(void *self);
static int compact_read_set_begin(void *self,
                                  t_type_t *elem_type,
                                  size_t *size);
static int compact_read_set_end(void *self);
static int compact_read_bool(void *self, int8_t *value);
static int compact_read_byte(void *self, int8_t *value);
static int compact_read_i16(void *self, int16_t *value);
static int compact_read_i32(void *self, int32_t *value);
static int compact_read_i64(void *self, int64_t *value);
static int compact_read_double(void *self,
                               double *value);
static int compact_read_string(void *self,
                               const char **str);
static int compact_read_binary(void *self,
                               const uint8_t **buf);
static void compact_free(void *self);

static const struct thrift_protocol_vtable compact_vtable = {
    .write_message_begin     = compact_write_message_begin,
    .write_message_end       = compact_write_message_end,
    .write_struct_begin      = compact_write_struct_begin,
    .write_struct_end        = compact_write_struct_end,
    .write_field_begin       = compact_write_field_begin,
    .write_field_end         = compact_write_field_end,
    .write_field_stop        = compact_write_field_stop,
    .write_map_begin         = compact_write_map_begin,
    .write_map_end           = compact_write_map_end,
    .write_list_begin        = compact_write_list_begin,
    .write_list_end          = compact_write_list_end,
    .write_set_begin         = compact_write_set_begin,
    .write_set_end           = compact_write_set_end,
    .write_bool              = compact_write_bool,
    .write_byte              = compact_write_byte,
    .write_i16               = compact_write_i16,
    .write_i32               = compact_write_i32,
    .write_i64               = compact_write_i64,
    .write_double            = compact_write_double,
    .write_string            = compact_write_string,
    .write_binary            = compact_write_binary,
    .skip                    = compact_skip,
    .read_message_begin      = compact_read_message_begin,
    .read_message_end        = compact_read_message_end,
    .read_struct_begin       = compact_read_struct_begin,
    .read_struct_end         = compact_read_struct_end,
    .read_field_begin        = compact_read_field_begin,
    .read_field_end          = compact_read_field_end,
    .read_map_begin          = compact_read_map_begin,
    .read_map_end            = compact_read_map_end,
    .read_list_begin         = compact_read_list_begin,
    .read_list_end           = compact_read_list_end,
    .read_set_begin          = compact_read_set_begin,
    .read_set_end            = compact_read_set_end,
    .read_bool               = compact_read_bool,
    .read_byte               = compact_read_byte,
    .read_i16                = compact_read_i16,
    .read_i32                = compact_read_i32,
    .read_i64                = compact_read_i64,
    .read_double             = compact_read_double,
    .read_string             = compact_read_string,
    .read_binary             = compact_read_binary,
    .free                    = compact_free,
};

/* ------------------------------------------------------------------ */
/* Internal helpers                                                    */
/* ------------------------------------------------------------------ */

/* Transport write helper — uses shared utility */
static int write_n(thrift_transport_t *t, const uint8_t *buf, size_t n)
{
    return thrift_transport_write_exact(t, buf, n);
}

/* ------------------------------------------------------------------ */
/* Read helpers — varint decoding                                       */
/* ------------------------------------------------------------------ */

static int compact_read_varint(thrift_transport_t *t, uint32_t *out)
{
    uint8_t b;
    size_t n;
    uint32_t value = 0;
    int shift = 0;
    int bytes = 0;

    do {
        if (thrift_transport_read(t, &b, 1, &n) != THRIFT_STATUS_OK ||
            n != 1)
            return -1;
        value |= (uint32_t)(b & VARINT_DATA_MASK) << shift;
        shift += VARINT_BITS_PER_BYTE;
        bytes++;
    } while (b & VARINT_CONTINUATION_MASK);

    if (shift > VARINT32_SHIFT_LIMIT)
        return -1;

    *out = value;
    return bytes;
}

static int compact_read_varint64(thrift_transport_t *t, uint64_t *out)
{
    uint8_t b;
    size_t n;
    uint64_t value = 0;
    int shift = 0;
    int bytes = 0;

    do {
        if (thrift_transport_read(t, &b, 1, &n) != THRIFT_STATUS_OK ||
            n != 1)
            return -1;
        value |= (uint64_t)(b & VARINT_DATA_MASK) << shift;
        shift += VARINT_BITS_PER_BYTE;
        bytes++;
    } while (b & VARINT_CONTINUATION_MASK);

    *out = value;
    return bytes;
}

static int compact_write_i32_varint(thrift_transport_t *t, uint32_t value)
{
    uint8_t buf[5];
    int n = thrift_encode_varint(buf, sizeof(buf), value);
    if (n < 0 || (size_t)n > sizeof(buf))
        return -1;
    return write_n(t, buf, (size_t)n);
}

static int compact_write_i64_varint(thrift_transport_t *t, uint64_t value)
{
    uint8_t buf[VARINT64_MAX_BYTES];
    int n = thrift_encode_varint64(buf, sizeof(buf), value);
    if (n < 0 || (size_t)n > sizeof(buf))
        return -1;
    return write_n(t, buf, (size_t)n);
}

/* ------------------------------------------------------------------ */
/* Write implementations                                               */
/* ------------------------------------------------------------------ */

static int compact_write_message_begin(void *self,
                                       const char *name,
                                       t_message_type_t type,
                                       int32_t seqid)
{
    thrift_compact_protocol_t *cp =
        (thrift_compact_protocol_t *)self;
    int bytes = 0;

    /* PROTOCOL_ID: 0x82 */
    bytes += write_n(cp->transport, (const uint8_t[]){0x82}, 1);
    if (bytes < 0)
        return -1;

    /* VERSION | (type << 5) where VERSION=1 */
    uint8_t header = 0x01 | ((uint8_t)type << 5);
    bytes += write_n(cp->transport, &header, 1);
    if (bytes < 0)
        return -1;

    /* SeqID as plain varint (NOT zigzag, per C++ TCompactProtocol) */
    bytes += compact_write_i32_varint(cp->transport,
                                      (uint32_t)seqid);
    if (bytes < 0)
        return -1;

    /* Name: varint length + bytes */
    size_t name_len = strlen(name);
    int n = compact_write_i32_varint(cp->transport, (uint32_t)name_len);
    if (n < 0)
        return -1;
    bytes += n;
    size_t bw = 0;
    thrift_status_t st;
    st = thrift_transport_write(cp->transport, (const uint8_t *)name, name_len, &bw);
    if (st != THRIFT_STATUS_OK || bw != name_len)
        return -1;
    bytes += (int)name_len;
    if (bytes < 0)
        return -1;

    /* Reset field tracking */
    cp->last_field_id    = 0;
    cp->last_field_type  = 0;

    return bytes;
}

static int compact_write_message_end(void *self)
{
    (void)self;
    return 0;
}

static int compact_write_struct_begin(void *self,
                                      const char *name)
{
    (void)self;
    (void)name;
    return 0;
}

static int compact_write_struct_end(void *self)
{
    /* C++ TCompactProtocol writeStructEnd is a no-op (just pops field stack).
     * No wire bytes produced. */
    (void)self;
    return 0;
}

static int compact_write_field_begin(void *self,
                                     const char *name,
                                     t_type_t type, int16_t id)
{
    thrift_compact_protocol_t *cp =
        (thrift_compact_protocol_t *)self;

    (void)name;

    /* Boolean deferred encoding: C++ TCompactProtocol saves the field
     * info on writeFieldBegin(T_BOOL) and emits the header with the
     * boolean value (0x01/0x02) during writeBool. */
    if (type == T_BOOL) {
        cp->has_bool_pending     = 1;
        cp->bool_field_id        = id;
        cp->bool_last_field_id   = cp->last_field_id;
        cp->last_field_id        = id;
        return 0;
    }

    /* C++ compact type codes (not deltas) */
    int8_t ct;
    switch (type) {
    case T_STOP:       ct = COMPACT_CT_STOP;       break;
    case T_BYTE:       ct = COMPACT_CT_BYTE;       break;
    case T_I16:        ct = COMPACT_CT_I16;        break;
    case T_I32:        ct = COMPACT_CT_I32;        break;
    case T_I64:        ct = COMPACT_CT_I64;        break;
    case T_DOUBLE:     ct = COMPACT_CT_DOUBLE;     break;
    case T_STRING:     ct = COMPACT_CT_STRING;     break;
    case T_STRUCT:     ct = COMPACT_CT_STRUCT;     break;
    case T_SET:        ct = COMPACT_CT_SET;        break;
    case T_MAP:        ct = COMPACT_CT_MAP;        break;
    case T_LIST:       ct = COMPACT_CT_LIST;       break;
    default:           ct = 0; break;
    }

    int16_t field_id_delta = id - cp->last_field_id;
    cp->last_field_id = id;
    cp->last_field_type = (int16_t)type;

    if (field_id_delta >= 1 && field_id_delta <= 15) {
        /* Compact: type in low nibble, delta in high nibble */
        uint8_t header = (uint8_t)((field_id_delta << 4) | (ct & 0x0f));
        return write_n(cp->transport, &header, 1);
    }

    /* Extended format: type byte alone, then zigzag varint field ID delta */
    int bytes = write_n(cp->transport, (const uint8_t*)&ct, 1);
    if (bytes < 0)
        return -1;
    /* Write zigzag-encoded field ID delta as a varint */
    uint32_t zigzag = thrift_zigzag_i32(field_id_delta);
    return bytes + compact_write_i32_varint(cp->transport, zigzag);
}

static int compact_write_field_end(void *self)
{
    (void)self;
    return 0;
}

static int compact_write_field_stop(void *self)
{
    thrift_compact_protocol_t *cp = (thrift_compact_protocol_t *)self;
    uint8_t zero = FALSE_BYTE;
    size_t bw = 0;
    thrift_status_t st = thrift_transport_write(cp->transport, &zero, 1, &bw);
    return (st == THRIFT_STATUS_OK && bw == 1) ? 1 : -1;
}

static int compact_write_map_begin(void *self,
                                   t_type_t key_type,
                                   t_type_t value_type,
                                   size_t size)
{
    thrift_compact_protocol_t *cp =
        (thrift_compact_protocol_t *)self;

    if (size == 0) {
        uint8_t zero = FALSE_BYTE;
        return write_n(cp->transport, &zero, 1);
    }

    /* C++ format: varint(size) first, then type byte */
    int bytes = compact_write_i32_varint(cp->transport, (uint32_t)size);
    if (bytes < 0)
        return -1;

    /* C++ compact type codes for key/value */
    uint8_t kct, vct;
    switch (key_type) {
    case T_I16:      kct = COMPACT_CT_I16;       break;
    case T_I32:      kct = COMPACT_CT_I32;       break;
    case T_I64:      kct = COMPACT_CT_I64;       break;
    case T_DOUBLE:   kct = COMPACT_CT_DOUBLE;    break;
    case T_STRING:   kct = COMPACT_CT_STRING;    break;
    case T_STRUCT:   kct = COMPACT_CT_STRUCT;    break;
    case T_MAP:      kct = COMPACT_CT_MAP;       break;
    case T_SET:      kct = COMPACT_CT_SET;       break;
    case T_LIST:     kct = COMPACT_CT_LIST;      break;
    default:         kct = COMPACT_CT_I32;       break;
    }
    switch (value_type) {
    case T_I16:      vct = COMPACT_CT_I16;       break;
    case T_I32:      vct = COMPACT_CT_I32;       break;
    case T_I64:      vct = COMPACT_CT_I64;       break;
    case T_DOUBLE:   vct = COMPACT_CT_DOUBLE;    break;
    case T_STRING:   vct = COMPACT_CT_STRING;    break;
    case T_STRUCT:   vct = COMPACT_CT_STRUCT;    break;
    case T_MAP:      vct = COMPACT_CT_MAP;       break;
    case T_SET:      vct = COMPACT_CT_SET;       break;
    case T_LIST:     vct = COMPACT_CT_LIST;      break;
    default:         vct = COMPACT_CT_I32;       break;
    }

    uint8_t header = (uint8_t)((kct << 4) | vct);
    return bytes + write_n(cp->transport, &header, 1);
}

static int compact_write_map_end(void *self)
{
    (void)self;
    return 0;
}

static int compact_write_list_begin(void *self,
                                    t_type_t elem_type,
                                    size_t size)
{
    thrift_compact_protocol_t *cp = (thrift_compact_protocol_t *)self;

    /* C++ format: size << 4 | elem_type (for 0-14), or 0xf0|type + varint(size) */
    uint8_t ect;
    switch (elem_type) {
    case T_I16:      ect = COMPACT_CT_I16;       break;
    case T_I32:      ect = COMPACT_CT_I32;       break;
    case T_I64:      ect = COMPACT_CT_I64;       break;
    case T_DOUBLE:   ect = COMPACT_CT_DOUBLE;    break;
    case T_STRING:   ect = COMPACT_CT_STRING;    break;
    case T_STRUCT:   ect = COMPACT_CT_STRUCT;    break;
    case T_MAP:      ect = COMPACT_CT_MAP;       break;
    case T_SET:      ect = COMPACT_CT_SET;       break;
    case T_LIST:     ect = COMPACT_CT_LIST;      break;
    default:         ect = COMPACT_CT_I32;       break;
    }

    if (size == 0) {
        return write_n(cp->transport, (const uint8_t[]){0x00}, 1);
    } else if (size <= 14) {
        uint8_t header = (uint8_t)((size << 4) | ect);
        return write_n(cp->transport, &header, 1);
    } else {
        uint8_t header = (uint8_t)(0xf0 | ect);
        int bytes = write_n(cp->transport, &header, 1);
        if (bytes < 0) return -1;
        return bytes + compact_write_i32_varint(cp->transport, (uint32_t)size);
    }
}

static int compact_write_list_end(void *self)
{
    (void)self;
    return 0;
}

static int compact_write_set_begin(void *self,
                                   t_type_t elem_type,
                                   size_t size)
{
    return compact_write_list_begin(self, elem_type, size);
}

static int compact_write_set_end(void *self)
{
    (void)self;
    return 0;
}

static int compact_write_bool(void *self, int8_t value)
{
    thrift_compact_protocol_t *cp =
        (thrift_compact_protocol_t *)self;

    if (cp->has_bool_pending) {
        /* Emit deferred header with boolean type code */
        uint8_t ct = value ? COMPACT_CT_BOOL_TRUE : COMPACT_CT_BOOL_FALSE;
        int16_t delta = cp->bool_field_id - cp->bool_last_field_id;
        cp->has_bool_pending = 0;

        if (delta >= 1 && delta <= 15) {
            uint8_t header = (uint8_t)((delta << 4) | ct);
            return write_n(cp->transport, &header, 1);
        }
        /* Extended format */
        int bytes = write_n(cp->transport, &ct, 1);
        if (bytes < 0)
            return -1;
        return bytes + compact_write_i32_varint(cp->transport,
                                                thrift_zigzag_i32(delta));
    }

    /* Not part of a deferred field — write raw boolean value byte */
    uint8_t b = value ? TRUE_BYTE : FALSE_BYTE;
    size_t bw = 0;
    thrift_status_t st = thrift_transport_write(cp->transport, &b, 1, &bw);
    return (st == THRIFT_STATUS_OK && bw == 1) ? 1 : -1;
}

static int compact_write_byte(void *self, int8_t value)
{
    thrift_compact_protocol_t *cp = (thrift_compact_protocol_t *)self;
    return write_n(cp->transport, (const uint8_t[]){(uint8_t)value}, 1);
}

static int compact_write_i16(void *self, int16_t value)
{
    return compact_write_i32(self, value);
}

static int compact_write_i32(void *self, int32_t value)
{
    thrift_compact_protocol_t *cp =
        (thrift_compact_protocol_t *)self;
    return compact_write_i32_varint(cp->transport,
                                    thrift_zigzag_i32(value));
}

static int compact_write_i64(void *self, int64_t value)
{
    thrift_compact_protocol_t *cp =
        (thrift_compact_protocol_t *)self;
    return compact_write_i64_varint(cp->transport,
                                    thrift_zigzag_i64(value));
}

static int compact_write_double(void *self,
                                double value)
{
    thrift_compact_protocol_t *cp =
        (thrift_compact_protocol_t *)self;

    /* Compact protocol encodes doubles as 8-byte big-endian */
    union { double d; uint64_t u; } conv;
    conv.d = value;

    uint8_t buf[8];
    buf[0] = (uint8_t)(conv.u >> SHIFT_56);
    buf[1] = (uint8_t)(conv.u >> SHIFT_48);
    buf[2] = (uint8_t)(conv.u >> SHIFT_40);
    buf[3] = (uint8_t)(conv.u >> SHIFT_32);
    buf[4] = (uint8_t)(conv.u >> SHIFT_24);
    buf[5] = (uint8_t)(conv.u >> SHIFT_16);
    buf[6] = (uint8_t)(conv.u >> SHIFT_8);
    buf[7] = (uint8_t)(conv.u);

    return write_n(cp->transport, buf, 8);
}

static int compact_write_string(void *self,
                                const char *str)
{
    thrift_compact_protocol_t *cp = (thrift_compact_protocol_t *)self;
    size_t len = strlen(str);
    int bytes = compact_write_i32_varint(cp->transport, (uint32_t)len);
    if (bytes < 0)
        return -1;
    size_t bw = 0;
    thrift_status_t st = thrift_transport_write(cp->transport,
                                                (const uint8_t *)str, len, &bw);
    if (st != THRIFT_STATUS_OK || bw != len)
        return -1;
    return bytes + (int)len;
}

static int compact_write_binary(void *self,
                                const uint8_t *buf, size_t len)
{
    thrift_compact_protocol_t *cp = (thrift_compact_protocol_t *)self;
    int bytes = compact_write_i32_varint(cp->transport, (uint32_t)len);
    if (bytes < 0)
        return -1;
    size_t bw = 0;
    thrift_status_t st = thrift_transport_write(cp->transport, buf, len, &bw);
    if (st != THRIFT_STATUS_OK || bw != len)
        return -1;
    return bytes + (int)len;
}

/* ------------------------------------------------------------------ */
/* Skip (compact field headers use type deltas, not raw types)         */
/* ------------------------------------------------------------------ */

static int compact_skip(void *self, t_type_t type)
{
    thrift_compact_protocol_t *cp = (thrift_compact_protocol_t *)self;
    int bytes = 0;

    switch (type) {
    case T_STOP:
        return 0;
    case T_BOOL:
        bytes += 1;
        {
            uint8_t tmp = 0;
            size_t n = 0;
            if (thrift_transport_read(cp->transport, &tmp, 1, &n) != THRIFT_STATUS_OK || n != 1)
                return -1;
        }
        break;
    case T_BYTE:
        bytes += 1;
        {
            uint8_t tmp = 0;
            size_t n = 0;
            if (thrift_transport_read(cp->transport, &tmp, 1, &n) != THRIFT_STATUS_OK || n != 1)
                return -1;
        }
        break;
    case T_I16:
        bytes += compact_skip_i32(self, (int32_t)0);
        if (bytes < 0) return -1;
        break;
    case T_I32:
        bytes += compact_skip_i32(self, (int32_t)0);
        if (bytes < 0) return -1;
        break;
    case T_I64:
        bytes += compact_skip_i64(self, (int64_t)0);
        if (bytes < 0) return -1;
        break;
    case T_DOUBLE:
        bytes += 8;
        {
            uint8_t tmp[8];
            size_t n = 0;
            if (thrift_transport_read_all(cp->transport, tmp, 8, &n) != THRIFT_STATUS_OK || n < 8)
                return -1;
        }
        break;
    case T_STRING: {
        uint64_t len64;
        int r = compact_read_varint64(cp->transport, &len64);
        if (r < 0 || len64 > MAX_STRING_LENGTH_BYTES)
            return -1;
        bytes += r + (int)len64;
        /* Read and discard the string data */
        {
            size_t total = 0;
            while (total < len64) {
                uint8_t tmp[256];
                size_t to_read = len64 - total < 256 ? len64 - total : 256;
                size_t n = 0;
                if (thrift_transport_read(cp->transport, tmp, to_read, &n) != THRIFT_STATUS_OK || n == 0)
                    return -1;
                total += n;
            }
        }
        break;
    }
    case T_STRUCT: {
        for (;;) {
            uint8_t hdr;
            size_t hn;
            uint8_t ct;
            uint8_t delta;
            t_type_t ftype;

            if (thrift_transport_read(cp->transport, &hdr, 1, &hn) !=
                THRIFT_STATUS_OK || hn != 1)
                return -1;
            bytes++;

            if (hdr == FALSE_BYTE) {
                /* T_STOP — end of struct */
                break;
            }

            /* C++ format: low nibble = type code, high nibble = field ID delta */
            ct = hdr & NIBBLE_MASK;
            delta = hdr >> 4;

            if (delta == 0) {
                /* Extended format: zigzag varint field ID delta follows */
                uint32_t zigzag;
                int r = compact_read_varint(cp->transport, &zigzag);
                if (r < 0) return -1;
                bytes += r;
            }

            /* Map C++ compact type codes to t_type_t */
            switch (ct) {
            case COMPACT_CT_STOP:       ftype = T_STOP;       break;
            case COMPACT_CT_BOOL_TRUE:
            case COMPACT_CT_BOOL_FALSE: ftype = T_BOOL;       break;
            case COMPACT_CT_BYTE:       ftype = T_BYTE;       break;
            case COMPACT_CT_DOUBLE:     ftype = T_DOUBLE;     break;
            case COMPACT_CT_I16:        ftype = T_I16;        break;
            case COMPACT_CT_I32:        ftype = T_I32;        break;
            case COMPACT_CT_I64:        ftype = T_I64;        break;
            case COMPACT_CT_STRING:     ftype = T_STRING;     break;
            case COMPACT_CT_STRUCT:     ftype = T_STRUCT;     break;
            case COMPACT_CT_SET:        ftype = T_SET;        break;
            case COMPACT_CT_MAP:        ftype = T_MAP;        break;
            case COMPACT_CT_LIST:       ftype = T_LIST;       break;
            default:                    return -1;
            }

            int sr = compact_skip(self, ftype);
            if (sr < 0)
                return -1;
            bytes += sr;
        }
        break;
    }
    case T_MAP: {
        /* C++ format: varint(size) first, then type byte */
        uint32_t map_size;
        int r = compact_read_varint(cp->transport, &map_size);
        if (r < 0)
            return -1;
        bytes += r;

        if (map_size == 0)
            break; /* empty map — no type byte */

        uint8_t header;
        size_t n;
        if (thrift_transport_read(cp->transport, &header, 1, &n) !=
            THRIFT_STATUS_OK || n != 1)
            return -1;
        bytes++;

        uint8_t kct = (header >> 4) & NIBBLE_MASK;
        uint8_t vct = header & NIBBLE_MASK;

        t_type_t kt, vt;
        switch (kct) {
        case COMPACT_CT_I16:      kt = T_I16;       break;
        case COMPACT_CT_I32:      kt = T_I32;       break;
        case COMPACT_CT_I64:      kt = T_I64;       break;
        case COMPACT_CT_DOUBLE:   kt = T_DOUBLE;    break;
        case COMPACT_CT_STRING:   kt = T_STRING;    break;
        case COMPACT_CT_STRUCT:   kt = T_STRUCT;    break;
        case COMPACT_CT_MAP:      kt = T_MAP;       break;
        case COMPACT_CT_SET:      kt = T_SET;       break;
        case COMPACT_CT_LIST:     kt = T_LIST;      break;
        default:                  return -1;
        }
        switch (vct) {
        case COMPACT_CT_I16:      vt = T_I16;       break;
        case COMPACT_CT_I32:      vt = T_I32;       break;
        case COMPACT_CT_I64:      vt = T_I64;       break;
        case COMPACT_CT_DOUBLE:   vt = T_DOUBLE;    break;
        case COMPACT_CT_STRING:   vt = T_STRING;    break;
        case COMPACT_CT_STRUCT:   vt = T_STRUCT;    break;
        case COMPACT_CT_MAP:      vt = T_MAP;       break;
        case COMPACT_CT_SET:      vt = T_SET;       break;
        case COMPACT_CT_LIST:     vt = T_LIST;      break;
        default:                  return -1;
        }

        for (uint32_t i = 0; i < map_size; i++) {
            int kr = compact_skip(self, kt);
            if (kr < 0) return -1;
            bytes += kr;
            int vr = compact_skip(self, vt);
            if (vr < 0) return -1;
            bytes += vr;
        }
        break;
    }
    case T_LIST:
    case T_SET: {
        /* C++ format: header = (size << 4) | elem_type (0-14)
         * or 0xf0 | elem_type + varint(size) for larger */
        uint8_t header;
        size_t n;
        if (thrift_transport_read(cp->transport, &header, 1, &n) !=
            THRIFT_STATUS_OK || n != 1)
            return -1;
        bytes++;

        uint8_t elem_ct = header & NIBBLE_MASK;
        uint8_t elem_size_nibble = (header >> 4) & NIBBLE_MASK;

        uint32_t elem_size;
        int r;
        if (elem_size_nibble == 15) {
            /* Extended: varint follows */
            r = compact_read_varint(cp->transport, &elem_size);
            if (r < 0) return -1;
            bytes += r;
        } else {
            elem_size = elem_size_nibble;
        }

        t_type_t elem_type;
        switch (elem_ct) {
        case COMPACT_CT_I16:      elem_type = T_I16;    break;
        case COMPACT_CT_I32:      elem_type = T_I32;    break;
        case COMPACT_CT_I64:      elem_type = T_I64;    break;
        case COMPACT_CT_DOUBLE:   elem_type = T_DOUBLE; break;
        case COMPACT_CT_STRING:   elem_type = T_STRING; break;
        case COMPACT_CT_STRUCT:   elem_type = T_STRUCT; break;
        case COMPACT_CT_MAP:      elem_type = T_MAP;    break;
        case COMPACT_CT_SET:      elem_type = T_SET;    break;
        case COMPACT_CT_LIST:     elem_type = T_LIST;   break;
        default:                  return -1;
        }

        for (uint32_t i = 0; i < elem_size; i++) {
            int er = compact_skip(self, elem_type);
            if (er < 0) return -1;
            bytes += er;
        }
        break;
    }
    default:
        return -1;
    }

    return bytes;
}

static int compact_skip_i32(void *self, int32_t value)
{
    (void)value;
    /* Read zigzag-encoded varint (1-5 bytes) */
    uint8_t b = 0;
    int count = 0;
    while (1) {
        size_t n = 0;
        if (thrift_transport_read(self, &b, 1, &n) != THRIFT_STATUS_OK || n != 1)
            return -1;
        count++;
        if ((b & 0x80) == 0) break;
    }
    return count;
}

static int compact_skip_i64(void *self, int64_t value)
{
    (void)value;
    /* C++ TCompactProtocol: single zigzag varint (1-10 bytes) */
    uint8_t b = 0;
    int count = 0;
    while (1) {
        size_t n = 0;
        if (thrift_transport_read(self, &b, 1, &n) != THRIFT_STATUS_OK || n != 1)
            return -1;
        count++;
        if ((b & 0x80) == 0) break;
    }
    return count;
}

/* ------------------------------------------------------------------ */
/* Read implementations                                                 */
/* ------------------------------------------------------------------ */

static int compact_read_message_begin(void *self,
                                      const char **name,
                                      t_message_type_t *type,
                                      int32_t *seqid)
{
    thrift_compact_protocol_t *cp = (thrift_compact_protocol_t *)self;
    uint8_t header;
    size_t n;
    int r;
    uint64_t name_len64 = 0;

    /* Read PROTOCOL_ID (0x82) */
    if (thrift_transport_read(cp->transport, &header, 1, &n) !=
        THRIFT_STATUS_OK || n != 1)
        return -1;
    if (header != 0x82)
        return -1;

    /* Read VERSION | (type << 5) */
    if (thrift_transport_read(cp->transport, &header, 1, &n) !=
        THRIFT_STATUS_OK || n != 1)
        return -1;
    if ((header & 0x1f) != 0x01)
        return -1;

    if (type)
        *type = (t_message_type_t)((header >> 5) & 0x07);

    r = compact_read_varint(cp->transport, (uint32_t *)seqid);
    if (r < 0)
        return -1;

    if (name) {
        r += compact_read_varint64(cp->transport, &name_len64);
        if (r < 0 || name_len64 > MAX_STRING_LENGTH_BYTES)
            return -1;

        char *str = NULL;
        if (name_len64 == 0) {
            str = calloc(1, 1);
        } else {
            str = malloc((size_t)name_len64 + 1);
        }
        if (str == NULL)
            return -1;

        size_t rn = 0;
        thrift_status_t st = thrift_transport_read(cp->transport,
                                                   (uint8_t *)str,
                                                   (size_t)name_len64,
                                                   &rn);
        if (st != THRIFT_STATUS_OK || rn != name_len64) {
            free(str);
            return -1;
        }
        str[(size_t)name_len64] = '\0';
        *name = str;
        return r + 1 + (int)name_len64;
    }

    /* Caller doesn't want the name — still need to skip the data */
    r += compact_read_varint64(cp->transport, &name_len64);
    if (r < 0 || name_len64 > MAX_STRING_LENGTH_BYTES)
        return -1;
    size_t skip_n = 0;
    if (thrift_transport_read(cp->transport, NULL, 0, &skip_n) !=
        THRIFT_STATUS_OK)
        return -1;
    /* Skip by reading byte-by-byte */
    {
        uint8_t drop[CHUNK_SIZE];
        uint64_t remaining = name_len64;
        while (remaining > 0) {
            size_t chunk = remaining > CHUNK_SIZE ? CHUNK_SIZE : (size_t)remaining;
            size_t rn2;
            if (thrift_transport_read(cp->transport, drop, chunk, &rn2) !=
                THRIFT_STATUS_OK)
                return -1;
            remaining -= rn2;
        }
    }
    return 1 + r + (int)name_len64;
}

static int compact_read_message_end(void *self)
{
    (void)self;
    return 0;
}

static int compact_read_struct_begin(void *self, const char **name)
{
    (void)self;
    (void)name;
    return 0;
}

static int compact_read_struct_end(void *self)
{
    return compact_read_field_end(self);
}

static int compact_read_field_begin(void *self, const char **name,
                                    t_type_t *type, int16_t *id)
{
    thrift_compact_protocol_t *cp = (thrift_compact_protocol_t *)self;
    uint8_t header;
    size_t n;
    int bytes = 1;

    (void)name;

    if (thrift_transport_read(cp->transport, &header, 1, &n) !=
        THRIFT_STATUS_OK || n != 1)
        return -1;

    if (header == 0x00) {
        if (type) *type = T_STOP;
        if (id) *id = 0;
        cp->has_bool_value = 0;
        return bytes;
    }

    uint8_t ct = header & 0x0f;
    uint8_t delta = header >> 4;

    int16_t field_id_delta;
    if (delta == 0) {
        /* Extended format: zigzag varint field ID delta follows */
        uint32_t zigzag;
        int r = compact_read_varint(cp->transport, &zigzag);
        if (r < 0) return -1;
        field_id_delta = (int16_t)thrift_unzigzag_i32((int32_t)zigzag);
        bytes += r;
    } else {
        field_id_delta = (int16_t)delta;
    }

    /* C++ compact type codes (not deltas) */
    t_type_t t;
    switch (ct) {
    case COMPACT_CT_STOP:       t = T_STOP;       break;
    case COMPACT_CT_BOOL_TRUE:  t = T_BOOL;
        cp->has_bool_value = 1;
        cp->bool_value = 1;
        break;
    case COMPACT_CT_BOOL_FALSE: t = T_BOOL;
        cp->has_bool_value = 1;
        cp->bool_value = 0;
        break;
    case COMPACT_CT_BYTE:       t = T_BYTE;       break;
    case COMPACT_CT_DOUBLE:     t = T_DOUBLE;     break;
    case COMPACT_CT_I16:        t = T_I16;        break;
    case COMPACT_CT_I32:        t = T_I32;        break;
    case COMPACT_CT_I64:        t = T_I64;        break;
    case COMPACT_CT_STRING:     t = T_STRING;     break;
    case COMPACT_CT_STRUCT:     t = T_STRUCT;     break;
    case COMPACT_CT_SET:        t = T_SET;        break;
    case COMPACT_CT_MAP:        t = T_MAP;        break;
    case COMPACT_CT_LIST:       t = T_LIST;       break;
    default:                    t = T_STOP;       break;
    }

    if (type) *type = t;
    if (id) *id = (int16_t)(cp->last_field_id + field_id_delta);

    cp->last_field_type = (int16_t)t;
    cp->last_field_id   = *id;

    return bytes;
}

static int compact_read_field_end(void *self)
{
    (void)self;
    return 0;
}

static int compact_read_map_begin(void *self, t_type_t *key_type,
                                  t_type_t *value_type, size_t *size)
{
    thrift_compact_protocol_t *cp = (thrift_compact_protocol_t *)self;
    uint8_t header;
    size_t n;
    int r;
    uint32_t sz;

    /* C++ format: read varint size first */
    r = compact_read_varint(cp->transport, &sz);
    if (r < 0) return -1;

    if (size) *size = (size_t)sz;

    if (sz == 0) {
        if (key_type) *key_type = T_STOP;
        if (value_type) *value_type = T_STOP;
        return r;
    }

    /* Then read type byte */
    if (thrift_transport_read(cp->transport, &header, 1, &n) !=
        THRIFT_STATUS_OK || n != 1)
        return -1;

    uint8_t kct = (header >> 4) & 0x0f;
    uint8_t vct = header & 0x0f;

    if (key_type) {
        switch (kct) {
        case COMPACT_CT_I16:      *key_type = T_I16;      break;
        case COMPACT_CT_I32:      *key_type = T_I32;      break;
        case COMPACT_CT_I64:      *key_type = T_I64;      break;
        case COMPACT_CT_DOUBLE:   *key_type = T_DOUBLE;   break;
        case COMPACT_CT_STRING:   *key_type = T_STRING;   break;
        case COMPACT_CT_STRUCT:   *key_type = T_STRUCT;   break;
        case COMPACT_CT_MAP:      *key_type = T_MAP;      break;
        case COMPACT_CT_SET:      *key_type = T_SET;      break;
        case COMPACT_CT_LIST:     *key_type = T_LIST;     break;
        default:                  *key_type = T_I32;      break;
        }
    }
    if (value_type) {
        switch (vct) {
        case COMPACT_CT_I16:      *value_type = T_I16;    break;
        case COMPACT_CT_I32:      *value_type = T_I32;    break;
        case COMPACT_CT_I64:      *value_type = T_I64;    break;
        case COMPACT_CT_DOUBLE:   *value_type = T_DOUBLE; break;
        case COMPACT_CT_STRING:   *value_type = T_STRING; break;
        case COMPACT_CT_STRUCT:   *value_type = T_STRUCT; break;
        case COMPACT_CT_MAP:      *value_type = T_MAP;    break;
        case COMPACT_CT_SET:      *value_type = T_SET;    break;
        case COMPACT_CT_LIST:     *value_type = T_LIST;   break;
        default:                  *value_type = T_I32;    break;
        }
    }

    return r + 1;
}

static int compact_read_map_end(void *self)
{
    (void)self;
    return 0;
}

static int compact_read_list_begin(void *self, t_type_t *elem_type,
                                   size_t *size)
{
    thrift_compact_protocol_t *cp = (thrift_compact_protocol_t *)self;
    uint8_t header;
    size_t n;

    if (thrift_transport_read(cp->transport, &header, 1, &n) !=
        THRIFT_STATUS_OK || n != 1)
        return -1;

    uint8_t ect = header & 0x0f;
    uint8_t lsize = (header >> 4) & 0x0f;

    if (lsize == 15) {
        /* Extended: varint follows */
        uint32_t sz;
        int r = compact_read_varint(cp->transport, &sz);
        if (r < 0) return -1;
        if (size) *size = (size_t)sz;
    } else {
        if (size) *size = lsize;
    }

    if (elem_type) {
        switch (ect) {
        case COMPACT_CT_I16:      *elem_type = T_I16;      break;
        case COMPACT_CT_I32:      *elem_type = T_I32;      break;
        case COMPACT_CT_I64:      *elem_type = T_I64;      break;
        case COMPACT_CT_DOUBLE:   *elem_type = T_DOUBLE;   break;
        case COMPACT_CT_STRING:   *elem_type = T_STRING;   break;
        case COMPACT_CT_STRUCT:   *elem_type = T_STRUCT;   break;
        case COMPACT_CT_MAP:      *elem_type = T_MAP;      break;
        case COMPACT_CT_SET:      *elem_type = T_SET;      break;
        case COMPACT_CT_LIST:     *elem_type = T_LIST;     break;
        default:                  *elem_type = T_I32;      break;
        }
    }

    return 1 + (lsize == 15 ? 5 : 0);
}

static int compact_read_list_end(void *self)
{
    (void)self;
    return 0;
}

static int compact_read_set_begin(void *self, t_type_t *elem_type,
                                  size_t *size)
{
    return compact_read_list_begin(self, elem_type, size);
}

static int compact_read_set_end(void *self)
{
    (void)self;
    return 0;
}

static int compact_read_i16(void *self, int16_t *value)
{
    thrift_compact_protocol_t *cp = (thrift_compact_protocol_t *)self;
    uint32_t zv;
    int r = compact_read_varint(cp->transport, &zv);
    if (r < 0)
        return -1;
    *value = (int16_t)thrift_unzigzag_i32((int32_t)zv);
    return r;
}

static int compact_read_i32(void *self, int32_t *value)
{
    thrift_compact_protocol_t *cp = (thrift_compact_protocol_t *)self;
    uint32_t zv;
    int r = compact_read_varint(cp->transport, &zv);
    if (r < 0)
        return -1;
    *value = (int32_t)thrift_unzigzag_i32((int32_t)zv);
    return r;
}

static int compact_read_i64(void *self, int64_t *value)
{
    thrift_compact_protocol_t *cp = (thrift_compact_protocol_t *)self;
    uint64_t zv;
    int r = compact_read_varint64(cp->transport, &zv);
    if (r < 0)
        return -1;
    *value = (int64_t)thrift_unzigzag_i64((int64_t)zv);
    return r;
}

static int compact_read_byte(void *self, int8_t *value)
{
    thrift_compact_protocol_t *cp = (thrift_compact_protocol_t *)self;
    uint8_t b;
    size_t n;

    /* C++ TCompactProtocol: T_BYTE is a single raw byte, NOT a varint */
    if (thrift_transport_read(cp->transport, &b, 1, &n) !=
        THRIFT_STATUS_OK || n != 1)
        return -1;

    *value = (int8_t)(int8_t)b;
    return 1;
}

static int compact_read_bool(void *self, int8_t *value)
{
    thrift_compact_protocol_t *cp = (thrift_compact_protocol_t *)self;

    /* Boolean value was stored in readFieldBegin (type code 0x01/0x02). */
    if (!cp->has_bool_value) {
        /* Not a deferred boolean — should not happen in valid wire format.
         * Read raw byte as fallback. */
        uint8_t b;
        size_t n;
        if (thrift_transport_read(cp->transport, &b, 1, &n) !=
            THRIFT_STATUS_OK || n != 1)
            return -1;
        *value = (int8_t)(b == TRUE_BYTE ? 1 : 0);
        return 1;
    }

    *value = (int8_t)(cp->bool_value ? 1 : 0);
    cp->has_bool_value = 0;
    return 1;
}

static int compact_read_double(void *self, double *value)
{
    thrift_compact_protocol_t *cp = (thrift_compact_protocol_t *)self;
    uint8_t buf[8];
    size_t n;
    uint64_t u;
    union { double d; uint64_t u; } conv;

    if (thrift_transport_read(cp->transport, buf, 8, &n) !=
        THRIFT_STATUS_OK || n != 8)
        return -1;

    u = ((uint64_t)buf[0] << SHIFT_56) | ((uint64_t)buf[1] << SHIFT_48) |
        ((uint64_t)buf[2] << SHIFT_40) | ((uint64_t)buf[3] << SHIFT_32) |
        ((uint64_t)buf[4] << SHIFT_24) | ((uint64_t)buf[5] << SHIFT_16) |
        ((uint64_t)buf[6] << SHIFT_8) |  (uint64_t)buf[7];

    conv.u = u;
    *value = conv.d;
    return 8;
}

static int compact_read_string(void *self, const char **str_out)
{
    thrift_compact_protocol_t *cp = (thrift_compact_protocol_t *)self;
    uint32_t len;
    int r = compact_read_varint(cp->transport, &len);
    if (r < 0 || (size_t)len > THRIFT_MAX_STRING_LENGTH)
        return -1;

    char *buf = NULL;
    if (len == 0) {
        buf = calloc(1, 1);
        if (buf == NULL)
            return -1;
        *str_out = buf;
        return r;
    }

    buf = malloc((size_t)len + 1);
    if (buf == NULL)
        return -1;

    size_t rn = 0;
    thrift_status_t st =
        thrift_transport_read(cp->transport, (uint8_t *)buf,
                              (size_t)len, &rn);
    if (st != THRIFT_STATUS_OK || (uint32_t)rn != len) {
        free(buf);
        return -1;
    }

    buf[len] = '\0';
    *str_out = buf;
    return r + (int)len;
}

static int compact_read_binary(void *self, const uint8_t **buf_out)
{
    thrift_compact_protocol_t *cp = (thrift_compact_protocol_t *)self;
    uint32_t len;
    int r = compact_read_varint(cp->transport, &len);
    if (r < 0 || (size_t)len > THRIFT_MAX_STRING_LENGTH)
        return -1;

    if (len == 0) {
        *buf_out = NULL;
        return r;
    }

    uint8_t *buf = malloc((size_t)len);
    if (buf == NULL)
        return -1;

    size_t rn = 0;
    thrift_status_t st =
        thrift_transport_read(cp->transport, buf, (size_t)len, &rn);
    if (st != THRIFT_STATUS_OK || (uint32_t)rn != len) {
        free(buf);
        return -1;
    }

    *buf_out = buf;
    return r + (int)len;
}

static void compact_free(void *self)
{
    free(self);
}

/* ------------------------------------------------------------------ */
/* Public API                                                          */
/* ------------------------------------------------------------------ */

thrift_status_t thrift_compact_protocol_new(
    thrift_transport_t *transport,
    thrift_protocol_t **out)
{
    if (transport == NULL || out == NULL)
        return THRIFT_STATUS_INVAL;

    thrift_compact_protocol_t *cp = calloc(1, sizeof(*cp));
    if (cp == NULL)
        return THRIFT_STATUS_NOMEM;

    cp->vtable        = &compact_vtable;
    cp->transport     = transport;
    cp->last_field_id = 0;
    cp->last_field_type = 0;

    *out = (thrift_protocol_t *)cp;
    return THRIFT_STATUS_OK;
}

void thrift_compact_protocol_free(thrift_protocol_t *p)
{
    free(p);
}
