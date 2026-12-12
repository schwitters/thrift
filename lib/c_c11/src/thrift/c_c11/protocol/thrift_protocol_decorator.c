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

#include "thrift/c_c11/protocol/thrift_protocol_decorator.h"

#include <stdlib.h>

#define DEC_SELF ((thrift_protocol_decorator_t *)self)
#define INNER (DEC_SELF->inner)

/* Helper macros — C99 requires at least one variadic arg */
#define DEC_FORWARD2(fn, a) \
    INNER->vtable->fn(INNER, a)
#define DEC_FORWARD3(fn, a, b) \
    INNER->vtable->fn(INNER, a, b)
#define DEC_FORWARD4(fn, a, b, c) \
    INNER->vtable->fn(INNER, a, b, c)

/* ------------------------------------------------------------------ */
/* Forward declarations                                                */
/* ------------------------------------------------------------------ */

static int dec_write_message_begin(void *self,
                                   const char *name,
                                   t_message_type_t type,
                                   int32_t seqid);
static int dec_write_message_end(void *self);
static int dec_write_struct_begin(void *self, const char *name);
static int dec_write_struct_end(void *self);
static int dec_write_field_begin(void *self,
                                 const char *name,
                                 t_type_t type, int16_t id);
static int dec_write_field_end(void *self);
static int dec_write_field_stop(void *self);
static int dec_write_map_begin(void *self,
                               t_type_t key_type,
                               t_type_t value_type,
                               size_t size);
static int dec_write_map_end(void *self);
static int dec_write_list_begin(void *self,
                                t_type_t elem_type,
                                size_t size);
static int dec_write_list_end(void *self);
static int dec_write_set_begin(void *self,
                               t_type_t elem_type,
                               size_t size);
static int dec_write_set_end(void *self);
static int dec_write_bool(void *self, int8_t value);
static int dec_write_byte(void *self, int8_t value);
static int dec_write_i16(void *self, int16_t value);
static int dec_write_i32(void *self, int32_t value);
static int dec_write_i64(void *self, int64_t value);
static int dec_write_double(void *self, double value);
static int dec_write_string(void *self, const char *str);
static int dec_write_binary(void *self,
                            const uint8_t *buf, size_t len);
static int dec_skip(void *self, t_type_t type);

static int dec_read_message_begin(void *self,
                                  const char **name,
                                  t_message_type_t *type,
                                  int32_t *seqid);
static int dec_read_message_end(void *self);
static int dec_read_struct_begin(void *self, const char **name);
static int dec_read_struct_end(void *self);
static int dec_read_field_begin(void *self,
                                const char **name,
                                t_type_t *type, int16_t *id);
static int dec_read_field_end(void *self);
static int dec_read_map_begin(void *self,
                              t_type_t *key_type,
                              t_type_t *value_type,
                              size_t *size);
static int dec_read_map_end(void *self);
static int dec_read_list_begin(void *self,
                               t_type_t *elem_type,
                               size_t *size);
static int dec_read_list_end(void *self);
static int dec_read_set_begin(void *self,
                              t_type_t *elem_type,
                              size_t *size);
static int dec_read_set_end(void *self);
static int dec_read_bool(void *self, int8_t *value);
static int dec_read_byte(void *self, int8_t *value);
static int dec_read_i16(void *self, int16_t *value);
static int dec_read_i32(void *self, int32_t *value);
static int dec_read_i64(void *self, int64_t *value);
static int dec_read_double(void *self, double *value);
static int dec_read_string(void *self, const char **str);
static int dec_read_binary(void *self, const uint8_t **buf);
static void dec_free(void *self);

static const struct thrift_protocol_vtable dec_vtable = {
    .write_message_begin     = dec_write_message_begin,
    .write_message_end       = dec_write_message_end,
    .write_struct_begin      = dec_write_struct_begin,
    .write_struct_end        = dec_write_struct_end,
    .write_field_begin       = dec_write_field_begin,
    .write_field_end         = dec_write_field_end,
    .write_field_stop        = dec_write_field_stop,
    .write_map_begin         = dec_write_map_begin,
    .write_map_end           = dec_write_map_end,
    .write_list_begin        = dec_write_list_begin,
    .write_list_end          = dec_write_list_end,
    .write_set_begin         = dec_write_set_begin,
    .write_set_end           = dec_write_set_end,
    .write_bool              = dec_write_bool,
    .write_byte              = dec_write_byte,
    .write_i16               = dec_write_i16,
    .write_i32               = dec_write_i32,
    .write_i64               = dec_write_i64,
    .write_double            = dec_write_double,
    .write_string            = dec_write_string,
    .write_binary            = dec_write_binary,
    .skip                    = dec_skip,
    .read_message_begin      = dec_read_message_begin,
    .read_message_end        = dec_read_message_end,
    .read_struct_begin       = dec_read_struct_begin,
    .read_struct_end         = dec_read_struct_end,
    .read_field_begin        = dec_read_field_begin,
    .read_field_end          = dec_read_field_end,
    .read_map_begin          = dec_read_map_begin,
    .read_map_end            = dec_read_map_end,
    .read_list_begin         = dec_read_list_begin,
    .read_list_end           = dec_read_list_end,
    .read_set_begin          = dec_read_set_begin,
    .read_set_end            = dec_read_set_end,
    .read_bool               = dec_read_bool,
    .read_byte               = dec_read_byte,
    .read_i16                = dec_read_i16,
    .read_i32                = dec_read_i32,
    .read_i64                = dec_read_i64,
    .read_double             = dec_read_double,
    .read_string             = dec_read_string,
    .read_binary             = dec_read_binary,
    .free                    = dec_free,
};

/* ------------------------------------------------------------------ */
/* Write delegates                                                     */
/* ------------------------------------------------------------------ */

static int dec_write_message_begin(void *self,
                                   const char *name,
                                   t_message_type_t type,
                                   int32_t seqid)
{
    return DEC_FORWARD4(write_message_begin, name, type, seqid);
}
static int dec_write_message_end(void *self)
{
    return INNER->vtable->write_message_end(INNER);
}
static int dec_write_struct_begin(void *self, const char *name)
{
    return DEC_FORWARD2(write_struct_begin, name);
}
static int dec_write_struct_end(void *self)
{
    return INNER->vtable->write_struct_end(INNER);
}
static int dec_write_field_begin(void *self,
                                 const char *name,
                                 t_type_t type, int16_t id)
{
    return DEC_FORWARD4(write_field_begin, name, type, id);
}
static int dec_write_field_end(void *self)
{
    return INNER->vtable->write_field_end(INNER);
}
static int dec_write_field_stop(void *self)
{
    return INNER->vtable->write_field_stop(INNER);
}
static int dec_write_map_begin(void *self,
                               t_type_t key_type,
                               t_type_t value_type,
                               size_t size)
{
    return DEC_FORWARD4(write_map_begin, key_type, value_type, size);
}
static int dec_write_map_end(void *self)
{
    return INNER->vtable->write_map_end(INNER);
}
static int dec_write_list_begin(void *self,
                                t_type_t elem_type,
                                size_t size)
{
    return DEC_FORWARD3(write_list_begin, elem_type, size);
}
static int dec_write_list_end(void *self)
{
    return INNER->vtable->write_list_end(INNER);
}
static int dec_write_set_begin(void *self,
                               t_type_t elem_type,
                               size_t size)
{
    return DEC_FORWARD3(write_set_begin, elem_type, size);
}
static int dec_write_set_end(void *self)
{
    return INNER->vtable->write_set_end(INNER);
}
static int dec_write_bool(void *self, int8_t value)
{
    return DEC_FORWARD2(write_bool, value);
}
static int dec_write_byte(void *self, int8_t value)
{
    return DEC_FORWARD2(write_byte, value);
}
static int dec_write_i16(void *self, int16_t value)
{
    return DEC_FORWARD2(write_i16, value);
}
static int dec_write_i32(void *self, int32_t value)
{
    return DEC_FORWARD2(write_i32, value);
}
static int dec_write_i64(void *self, int64_t value)
{
    return DEC_FORWARD2(write_i64, value);
}
static int dec_write_double(void *self, double value)
{
    return DEC_FORWARD2(write_double, value);
}
static int dec_write_string(void *self, const char *str)
{
    return DEC_FORWARD2(write_string, str);
}
static int dec_write_binary(void *self,
                            const uint8_t *buf, size_t len)
{
    return DEC_FORWARD3(write_binary, buf, len);
}
static int dec_skip(void *self, t_type_t type)
{
    return DEC_FORWARD2(skip, type);
}

/* ------------------------------------------------------------------ */
/* Read delegates                                                      */
/* ------------------------------------------------------------------ */

static int dec_read_message_begin(void *self,
                                  const char **name,
                                  t_message_type_t *type,
                                  int32_t *seqid)
{
    return DEC_FORWARD4(read_message_begin, name, type, seqid);
}
static int dec_read_message_end(void *self)
{
    return INNER->vtable->read_message_end(INNER);
}
static int dec_read_struct_begin(void *self, const char **name)
{
    return DEC_FORWARD2(read_struct_begin, name);
}
static int dec_read_struct_end(void *self)
{
    return INNER->vtable->read_struct_end(INNER);
}
static int dec_read_field_begin(void *self,
                                const char **name,
                                t_type_t *type, int16_t *id)
{
    return DEC_FORWARD4(read_field_begin, name, type, id);
}
static int dec_read_field_end(void *self)
{
    return INNER->vtable->read_field_end(INNER);
}
static int dec_read_map_begin(void *self,
                              t_type_t *key_type,
                              t_type_t *value_type,
                              size_t *size)
{
    return DEC_FORWARD4(read_map_begin, key_type, value_type, size);
}
static int dec_read_map_end(void *self)
{
    return INNER->vtable->read_map_end(INNER);
}
static int dec_read_list_begin(void *self,
                               t_type_t *elem_type,
                               size_t *size)
{
    return DEC_FORWARD3(read_list_begin, elem_type, size);
}
static int dec_read_list_end(void *self)
{
    return INNER->vtable->read_list_end(INNER);
}
static int dec_read_set_begin(void *self,
                              t_type_t *elem_type,
                              size_t *size)
{
    return DEC_FORWARD3(read_set_begin, elem_type, size);
}
static int dec_read_set_end(void *self)
{
    return INNER->vtable->read_set_end(INNER);
}
static int dec_read_bool(void *self, int8_t *value)
{
    return DEC_FORWARD2(read_bool, value);
}
static int dec_read_byte(void *self, int8_t *value)
{
    return DEC_FORWARD2(read_byte, value);
}
static int dec_read_i16(void *self, int16_t *value)
{
    return DEC_FORWARD2(read_i16, value);
}
static int dec_read_i32(void *self, int32_t *value)
{
    return DEC_FORWARD2(read_i32, value);
}
static int dec_read_i64(void *self, int64_t *value)
{
    return DEC_FORWARD2(read_i64, value);
}
static int dec_read_double(void *self, double *value)
{
    return DEC_FORWARD2(read_double, value);
}
static int dec_read_string(void *self, const char **str)
{
    return DEC_FORWARD2(read_string, str);
}
static int dec_read_binary(void *self, const uint8_t **buf)
{
    return INNER->vtable->read_binary(INNER, buf);
}

/* ------------------------------------------------------------------ */
/* Free                                                                */
/* ------------------------------------------------------------------ */

static void dec_free(void *self)
{
    (void)self;
    /* Don't free inner — caller manages it */
}

/* ------------------------------------------------------------------ */
/* Public API                                                          */
/* ------------------------------------------------------------------ */

thrift_status_t thrift_protocol_decorator_new(
    thrift_protocol_t *inner,
    thrift_protocol_t **out)
{
    if (inner == NULL || out == NULL)
        return THRIFT_STATUS_INVAL;

    thrift_protocol_decorator_t *dec = calloc(1, sizeof(*dec));
    if (dec == NULL)
        return THRIFT_STATUS_NOMEM;

    dec->vtable      = &dec_vtable;
    dec->transport   = inner->transport;
    dec->inner       = inner;

    *out = THRIFT_PROTOCOL_FROM_DECORATOR(dec);
    return THRIFT_STATUS_OK;
}
