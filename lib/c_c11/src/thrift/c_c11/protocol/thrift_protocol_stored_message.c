#define _POSIX_C_SOURCE 200809L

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

#include "thrift/c_c11/protocol/thrift_protocol_stored_message.h"

#include <stdlib.h>
#include <string.h>

#define STOR_SELF ((thrift_protocol_stored_message_t *)self)
#define INNER (STOR_SELF->inner)

#define STOR_FWD2(fn, a) \
    INNER->vtable->fn(INNER, a)
#define STOR_FWD3(fn, a, b) \
    INNER->vtable->fn(INNER, a, b)
#define STOR_FWD4(fn, a, b, c) \
    INNER->vtable->fn(INNER, a, b, c)

/* ------------------------------------------------------------------ */
/* Forward declarations                                                */
/* ------------------------------------------------------------------ */

static int stor_write_message_begin(void *self,
                                    const char *name,
                                    t_message_type_t type,
                                    int32_t seqid);
static int stor_write_message_end(void *self);
static int stor_write_struct_begin(void *self, const char *name);
static int stor_write_struct_end(void *self);
static int stor_write_field_begin(void *self,
                                  const char *name,
                                  t_type_t type, int16_t id);
static int stor_write_field_end(void *self);
static int stor_write_field_stop(void *self);
static int stor_write_map_begin(void *self,
                                t_type_t key_type,
                                t_type_t value_type,
                                size_t size);
static int stor_write_map_end(void *self);
static int stor_write_list_begin(void *self,
                                 t_type_t elem_type,
                                 size_t size);
static int stor_write_list_end(void *self);
static int stor_write_set_begin(void *self,
                                t_type_t elem_type,
                                size_t size);
static int stor_write_set_end(void *self);
static int stor_write_bool(void *self, int8_t value);
static int stor_write_byte(void *self, int8_t value);
static int stor_write_i16(void *self, int16_t value);
static int stor_write_i32(void *self, int32_t value);
static int stor_write_i64(void *self, int64_t value);
static int stor_write_double(void *self, double value);
static int stor_write_string(void *self, const char *str);
static int stor_write_binary(void *self,
                             const uint8_t *buf, size_t len);
static int stor_skip(void *self, t_type_t type);

static int stor_read_message_begin(void *self,
                                   const char **name,
                                   t_message_type_t *type,
                                   int32_t *seqid);
static int stor_read_message_end(void *self);
static int stor_read_struct_begin(void *self, const char **name);
static int stor_read_struct_end(void *self);
static int stor_read_field_begin(void *self,
                                 const char **name,
                                 t_type_t *type, int16_t *id);
static int stor_read_field_end(void *self);
static int stor_read_map_begin(void *self,
                               t_type_t *key_type,
                               t_type_t *value_type,
                               size_t *size);
static int stor_read_map_end(void *self);
static int stor_read_list_begin(void *self,
                                t_type_t *elem_type,
                                size_t *size);
static int stor_read_list_end(void *self);
static int stor_read_set_begin(void *self,
                               t_type_t *elem_type,
                               size_t *size);
static int stor_read_set_end(void *self);
static int stor_read_bool(void *self, int8_t *value);
static int stor_read_byte(void *self, int8_t *value);
static int stor_read_i16(void *self, int16_t *value);
static int stor_read_i32(void *self, int32_t *value);
static int stor_read_i64(void *self, int64_t *value);
static int stor_read_double(void *self, double *value);
static int stor_read_string(void *self, const char **str);
static int stor_read_binary(void *self, const uint8_t **buf);
static void stor_free(void *self);

static const struct thrift_protocol_vtable stor_vtable = {
    .write_message_begin     = stor_write_message_begin,
    .write_message_end       = stor_write_message_end,
    .write_struct_begin      = stor_write_struct_begin,
    .write_struct_end        = stor_write_struct_end,
    .write_field_begin       = stor_write_field_begin,
    .write_field_end         = stor_write_field_end,
    .write_field_stop        = stor_write_field_stop,
    .write_map_begin         = stor_write_map_begin,
    .write_map_end           = stor_write_map_end,
    .write_list_begin        = stor_write_list_begin,
    .write_list_end          = stor_write_list_end,
    .write_set_begin         = stor_write_set_begin,
    .write_set_end           = stor_write_set_end,
    .write_bool              = stor_write_bool,
    .write_byte              = stor_write_byte,
    .write_i16               = stor_write_i16,
    .write_i32               = stor_write_i32,
    .write_i64               = stor_write_i64,
    .write_double            = stor_write_double,
    .write_string            = stor_write_string,
    .write_binary            = stor_write_binary,
    .skip                    = stor_skip,
    .read_message_begin      = stor_read_message_begin,
    .read_message_end        = stor_read_message_end,
    .read_struct_begin       = stor_read_struct_begin,
    .read_struct_end         = stor_read_struct_end,
    .read_field_begin        = stor_read_field_begin,
    .read_field_end          = stor_read_field_end,
    .read_map_begin          = stor_read_map_begin,
    .read_map_end            = stor_read_map_end,
    .read_list_begin         = stor_read_list_begin,
    .read_list_end           = stor_read_list_end,
    .read_set_begin          = stor_read_set_begin,
    .read_set_end            = stor_read_set_end,
    .read_bool               = stor_read_bool,
    .read_byte               = stor_read_byte,
    .read_i16                = stor_read_i16,
    .read_i32                = stor_read_i32,
    .read_i64                = stor_read_i64,
    .read_double             = stor_read_double,
    .read_string             = stor_read_string,
    .read_binary             = stor_read_binary,
    .free                    = stor_free,
};

/* ------------------------------------------------------------------ */
/* read_message_begin: return stored values instead of reading wire    */
/* ------------------------------------------------------------------ */

static int stor_read_message_begin(void *self,
                                   const char **name,
                                   t_message_type_t *type,
                                   int32_t *seqid)
{
    if (name) {
        *name = STOR_SELF->name ? strdup(STOR_SELF->name) : NULL;
    }
    if (type)
        *type = STOR_SELF->msg_type;
    if (seqid)
        *seqid = STOR_SELF->seqid;
    return 0;
}

/* ------------------------------------------------------------------ */
/* Delegators — forward everything else to inner protocol              */
/* ------------------------------------------------------------------ */

static int stor_write_message_begin(void *self,
                                    const char *name,
                                    t_message_type_t type,
                                    int32_t seqid)
{
    return INNER->vtable->write_message_begin(INNER, name, type, seqid);
}
static int stor_write_message_end(void *self)
{
    return INNER->vtable->write_message_end(INNER);
}
static int stor_write_struct_begin(void *self, const char *name)
{
    return STOR_FWD2(write_struct_begin, name);
}
static int stor_write_struct_end(void *self)
{
    return INNER->vtable->write_struct_end(INNER);
}
static int stor_write_field_begin(void *self,
                                  const char *name,
                                  t_type_t type, int16_t id)
{
    return STOR_FWD4(write_field_begin, name, type, id);
}
static int stor_write_field_end(void *self)
{
    return INNER->vtable->write_field_end(INNER);
}
static int stor_write_field_stop(void *self)
{
    return INNER->vtable->write_field_stop(INNER);
}
static int stor_write_map_begin(void *self,
                                t_type_t key_type,
                                t_type_t value_type,
                                size_t size)
{
    return STOR_FWD4(write_map_begin, key_type, value_type, size);
}
static int stor_write_map_end(void *self)
{
    return INNER->vtable->write_map_end(INNER);
}
static int stor_write_list_begin(void *self,
                                 t_type_t elem_type,
                                 size_t size)
{
    return STOR_FWD3(write_list_begin, elem_type, size);
}
static int stor_write_list_end(void *self)
{
    return INNER->vtable->write_list_end(INNER);
}
static int stor_write_set_begin(void *self,
                                t_type_t elem_type,
                                size_t size)
{
    return STOR_FWD3(write_set_begin, elem_type, size);
}
static int stor_write_set_end(void *self)
{
    return INNER->vtable->write_set_end(INNER);
}
static int stor_write_bool(void *self, int8_t value)
{
    return STOR_FWD2(write_bool, value);
}
static int stor_write_byte(void *self, int8_t value)
{
    return STOR_FWD2(write_byte, value);
}
static int stor_write_i16(void *self, int16_t value)
{
    return STOR_FWD2(write_i16, value);
}
static int stor_write_i32(void *self, int32_t value)
{
    return STOR_FWD2(write_i32, value);
}
static int stor_write_i64(void *self, int64_t value)
{
    return STOR_FWD2(write_i64, value);
}
static int stor_write_double(void *self, double value)
{
    return STOR_FWD2(write_double, value);
}
static int stor_write_string(void *self, const char *str)
{
    return STOR_FWD2(write_string, str);
}
static int stor_write_binary(void *self,
                             const uint8_t *buf, size_t len)
{
    return STOR_FWD3(write_binary, buf, len);
}
static int stor_skip(void *self, t_type_t type)
{
    return STOR_FWD2(skip, type);
}

static int stor_read_message_end(void *self)
{
    return INNER->vtable->read_message_end(INNER);
}
static int stor_read_struct_begin(void *self, const char **name)
{
    return STOR_FWD2(read_struct_begin, name);
}
static int stor_read_struct_end(void *self)
{
    return INNER->vtable->read_struct_end(INNER);
}
static int stor_read_field_begin(void *self,
                                 const char **name,
                                 t_type_t *type, int16_t *id)
{
    return STOR_FWD4(read_field_begin, name, type, id);
}
static int stor_read_field_end(void *self)
{
    return INNER->vtable->read_field_end(INNER);
}
static int stor_read_map_begin(void *self,
                               t_type_t *key_type,
                               t_type_t *value_type,
                               size_t *size)
{
    return STOR_FWD4(read_map_begin, key_type, value_type, size);
}
static int stor_read_map_end(void *self)
{
    return INNER->vtable->read_map_end(INNER);
}
static int stor_read_list_begin(void *self,
                                t_type_t *elem_type,
                                size_t *size)
{
    return STOR_FWD3(read_list_begin, elem_type, size);
}
static int stor_read_list_end(void *self)
{
    return INNER->vtable->read_list_end(INNER);
}
static int stor_read_set_begin(void *self,
                               t_type_t *elem_type,
                               size_t *size)
{
    return STOR_FWD3(read_set_begin, elem_type, size);
}
static int stor_read_set_end(void *self)
{
    return INNER->vtable->read_set_end(INNER);
}
static int stor_read_bool(void *self, int8_t *value)
{
    return STOR_FWD2(read_bool, value);
}
static int stor_read_byte(void *self, int8_t *value)
{
    return STOR_FWD2(read_byte, value);
}
static int stor_read_i16(void *self, int16_t *value)
{
    return STOR_FWD2(read_i16, value);
}
static int stor_read_i32(void *self, int32_t *value)
{
    return STOR_FWD2(read_i32, value);
}
static int stor_read_i64(void *self, int64_t *value)
{
    return STOR_FWD2(read_i64, value);
}
static int stor_read_double(void *self, double *value)
{
    return STOR_FWD2(read_double, value);
}
static int stor_read_string(void *self, const char **str)
{
    return STOR_FWD2(read_string, str);
}
static int stor_read_binary(void *self, const uint8_t **buf)
{
    return INNER->vtable->read_binary(INNER, buf);
}

static void stor_free(void *self)
{
    thrift_protocol_stored_message_free((thrift_protocol_t *)self);
}

/* ------------------------------------------------------------------ */
/* Public API                                                          */
/* ------------------------------------------------------------------ */

thrift_status_t thrift_protocol_stored_message_new(
    thrift_protocol_t *inner,
    const char *name,
    t_message_type_t msg_type,
    int32_t seqid,
    thrift_protocol_t **out)
{
    if (inner == NULL || name == NULL || out == NULL)
        return THRIFT_STATUS_INVAL;

    thrift_protocol_stored_message_t *s = calloc(1, sizeof(*s));
    if (s == NULL)
        return THRIFT_STATUS_NOMEM;

    s->vtable      = &stor_vtable;
    s->transport   = inner->transport;
    s->inner       = inner;
    s->name        = strdup(name);
    s->msg_type    = msg_type;
    s->seqid       = seqid;

    if (s->name == NULL) {
        free(s);
        return THRIFT_STATUS_NOMEM;
    }

    *out = (thrift_protocol_t *)s;
    return THRIFT_STATUS_OK;
}

void thrift_protocol_stored_message_free(thrift_protocol_t *p)
{
    if (p == NULL)
        return;
    thrift_protocol_stored_message_t *s =
        (thrift_protocol_stored_message_t *)p;
    free((void *)s->name);
    free(s);
}
