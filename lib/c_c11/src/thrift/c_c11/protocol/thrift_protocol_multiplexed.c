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

#include "thrift/c_c11/protocol/thrift_protocol_multiplexed.h"
#include "thrift/c_c11/protocol/thrift_protocol_decorator.h"

#include <stdlib.h>
#include <string.h>

#define MUX_SELF ((thrift_protocol_multiplexed_t *)self)
#define INNER (MUX_SELF->inner)

#define MUX_FWD2(fn, a) \
    INNER->vtable->fn(INNER, a)
#define MUX_FWD3(fn, a, b) \
    INNER->vtable->fn(INNER, a, b)
#define MUX_FWD4(fn, a, b, c) \
    INNER->vtable->fn(INNER, a, b, c)

/* ------------------------------------------------------------------ */
/* Forward declarations                                                */
/* ------------------------------------------------------------------ */

static int mux_write_message_begin(void *self,
                                   const char *name,
                                   t_message_type_t type,
                                   int32_t seqid);
static int mux_write_message_end(void *self);
static int mux_write_struct_begin(void *self, const char *name);
static int mux_write_struct_end(void *self);
static int mux_write_field_begin(void *self,
                                 const char *name,
                                 t_type_t type, int16_t id);
static int mux_write_field_end(void *self);
static int mux_write_field_stop(void *self);
static int mux_write_map_begin(void *self,
                               t_type_t key_type,
                               t_type_t value_type,
                               size_t size);
static int mux_write_map_end(void *self);
static int mux_write_list_begin(void *self,
                                t_type_t elem_type,
                                size_t size);
static int mux_write_list_end(void *self);
static int mux_write_set_begin(void *self,
                               t_type_t elem_type,
                               size_t size);
static int mux_write_set_end(void *self);
static int mux_write_bool(void *self, int8_t value);
static int mux_write_byte(void *self, int8_t value);
static int mux_write_i16(void *self, int16_t value);
static int mux_write_i32(void *self, int32_t value);
static int mux_write_i64(void *self, int64_t value);
static int mux_write_double(void *self, double value);
static int mux_write_string(void *self, const char *str);
static int mux_write_binary(void *self,
                            const uint8_t *buf, size_t len);
static int mux_skip(void *self, t_type_t type);

static int mux_read_message_begin(void *self,
                                  const char **name,
                                  t_message_type_t *type,
                                  int32_t *seqid);
static int mux_read_message_end(void *self);
static int mux_read_struct_begin(void *self, const char **name);
static int mux_read_struct_end(void *self);
static int mux_read_field_begin(void *self,
                                const char **name,
                                t_type_t *type, int16_t *id);
static int mux_read_field_end(void *self);
static int mux_read_map_begin(void *self,
                              t_type_t *key_type,
                              t_type_t *value_type,
                              size_t *size);
static int mux_read_map_end(void *self);
static int mux_read_list_begin(void *self,
                               t_type_t *elem_type,
                               size_t *size);
static int mux_read_list_end(void *self);
static int mux_read_set_begin(void *self,
                              t_type_t *elem_type,
                              size_t *size);
static int mux_read_set_end(void *self);
static int mux_read_bool(void *self, int8_t *value);
static int mux_read_byte(void *self, int8_t *value);
static int mux_read_i16(void *self, int16_t *value);
static int mux_read_i32(void *self, int32_t *value);
static int mux_read_i64(void *self, int64_t *value);
static int mux_read_double(void *self, double *value);
static int mux_read_string(void *self, const char **str);
static int mux_read_binary(void *self, const uint8_t **buf);
static void mux_free(void *self);

static const struct thrift_protocol_vtable mux_vtable = {
    .write_message_begin     = mux_write_message_begin,
    .write_message_end       = mux_write_message_end,
    .write_struct_begin      = mux_write_struct_begin,
    .write_struct_end        = mux_write_struct_end,
    .write_field_begin       = mux_write_field_begin,
    .write_field_end         = mux_write_field_end,
    .write_field_stop        = mux_write_field_stop,
    .write_map_begin         = mux_write_map_begin,
    .write_map_end           = mux_write_map_end,
    .write_list_begin        = mux_write_list_begin,
    .write_list_end          = mux_write_list_end,
    .write_set_begin         = mux_write_set_begin,
    .write_set_end           = mux_write_set_end,
    .write_bool              = mux_write_bool,
    .write_byte              = mux_write_byte,
    .write_i16               = mux_write_i16,
    .write_i32               = mux_write_i32,
    .write_i64               = mux_write_i64,
    .write_double            = mux_write_double,
    .write_string            = mux_write_string,
    .write_binary            = mux_write_binary,
    .skip                    = mux_skip,
    .read_message_begin      = mux_read_message_begin,
    .read_message_end        = mux_read_message_end,
    .read_struct_begin       = mux_read_struct_begin,
    .read_struct_end         = mux_read_struct_end,
    .read_field_begin        = mux_read_field_begin,
    .read_field_end          = mux_read_field_end,
    .read_map_begin          = mux_read_map_begin,
    .read_map_end            = mux_read_map_end,
    .read_list_begin         = mux_read_list_begin,
    .read_list_end           = mux_read_list_end,
    .read_set_begin          = mux_read_set_begin,
    .read_set_end            = mux_read_set_end,
    .read_bool               = mux_read_bool,
    .read_byte               = mux_read_byte,
    .read_i16                = mux_read_i16,
    .read_i32                = mux_read_i32,
    .read_i64                = mux_read_i64,
    .read_double             = mux_read_double,
    .read_string             = mux_read_string,
    .read_binary             = mux_read_binary,
    .free                    = mux_free,
};

/* ------------------------------------------------------------------ */
/* write_message_begin: prefix method name with service:name           */
/* ------------------------------------------------------------------ */

static int mux_write_message_begin(void *self,
                                   const char *name,
                                   t_message_type_t type,
                                   int32_t seqid)
{
    if ((type == T_CALL || type == T_ONEWAY) &&
        MUX_SELF->service_name != NULL &&
        MUX_SELF->service_name[0] != '\0') {
        size_t svc_len = strlen(MUX_SELF->service_name);
        size_t name_len = strlen(name);
        size_t sep_len = strlen(THRIFT_MULTIPLEXED_SEPARATOR);

        char *full_name = malloc(svc_len + sep_len + name_len + 1);
        if (full_name == NULL)
            return -1;

        memcpy(full_name, MUX_SELF->service_name, svc_len);
        memcpy(full_name + svc_len, THRIFT_MULTIPLEXED_SEPARATOR, sep_len);
        memcpy(full_name + svc_len + sep_len, name, name_len + 1);

        int r = INNER->vtable->write_message_begin(
            INNER, full_name, type, seqid);
        free(full_name);
        return r;
    }

    return INNER->vtable->write_message_begin(INNER, name, type, seqid);
}

/* ------------------------------------------------------------------ */
/* Delegators — forward everything else to inner protocol              */
/* ------------------------------------------------------------------ */

static int mux_write_message_end(void *self)
{
    return INNER->vtable->write_message_end(INNER);
}
static int mux_write_struct_begin(void *self, const char *name)
{
    return MUX_FWD2(write_struct_begin, name);
}
static int mux_write_struct_end(void *self)
{
    return INNER->vtable->write_struct_end(INNER);
}
static int mux_write_field_begin(void *self,
                                 const char *name,
                                 t_type_t type, int16_t id)
{
    return MUX_FWD4(write_field_begin, name, type, id);
}
static int mux_write_field_end(void *self)
{
    return INNER->vtable->write_field_end(INNER);
}
static int mux_write_field_stop(void *self)
{
    return INNER->vtable->write_field_stop(INNER);
}
static int mux_write_map_begin(void *self,
                               t_type_t key_type,
                               t_type_t value_type,
                               size_t size)
{
    return MUX_FWD4(write_map_begin, key_type, value_type, size);
}
static int mux_write_map_end(void *self)
{
    return INNER->vtable->write_map_end(INNER);
}
static int mux_write_list_begin(void *self,
                                t_type_t elem_type,
                                size_t size)
{
    return MUX_FWD3(write_list_begin, elem_type, size);
}
static int mux_write_list_end(void *self)
{
    return INNER->vtable->write_list_end(INNER);
}
static int mux_write_set_begin(void *self,
                               t_type_t elem_type,
                               size_t size)
{
    return MUX_FWD3(write_set_begin, elem_type, size);
}
static int mux_write_set_end(void *self)
{
    return INNER->vtable->write_set_end(INNER);
}
static int mux_write_bool(void *self, int8_t value)
{
    return MUX_FWD2(write_bool, value);
}
static int mux_write_byte(void *self, int8_t value)
{
    return MUX_FWD2(write_byte, value);
}
static int mux_write_i16(void *self, int16_t value)
{
    return MUX_FWD2(write_i16, value);
}
static int mux_write_i32(void *self, int32_t value)
{
    return MUX_FWD2(write_i32, value);
}
static int mux_write_i64(void *self, int64_t value)
{
    return MUX_FWD2(write_i64, value);
}
static int mux_write_double(void *self, double value)
{
    return MUX_FWD2(write_double, value);
}
static int mux_write_string(void *self, const char *str)
{
    return MUX_FWD2(write_string, str);
}
static int mux_write_binary(void *self,
                            const uint8_t *buf, size_t len)
{
    return MUX_FWD3(write_binary, buf, len);
}
static int mux_skip(void *self, t_type_t type)
{
    return MUX_FWD2(skip, type);
}

static int mux_read_message_begin(void *self,
                                  const char **name,
                                  t_message_type_t *type,
                                  int32_t *seqid)
{
    return MUX_FWD4(read_message_begin, name, type, seqid);
}
static int mux_read_message_end(void *self)
{
    return INNER->vtable->read_message_end(INNER);
}
static int mux_read_struct_begin(void *self, const char **name)
{
    return MUX_FWD2(read_struct_begin, name);
}
static int mux_read_struct_end(void *self)
{
    return INNER->vtable->read_struct_end(INNER);
}
static int mux_read_field_begin(void *self,
                                const char **name,
                                t_type_t *type, int16_t *id)
{
    return MUX_FWD4(read_field_begin, name, type, id);
}
static int mux_read_field_end(void *self)
{
    return INNER->vtable->read_field_end(INNER);
}
static int mux_read_map_begin(void *self,
                              t_type_t *key_type,
                              t_type_t *value_type,
                              size_t *size)
{
    return MUX_FWD4(read_map_begin, key_type, value_type, size);
}
static int mux_read_map_end(void *self)
{
    return INNER->vtable->read_map_end(INNER);
}
static int mux_read_list_begin(void *self,
                               t_type_t *elem_type,
                               size_t *size)
{
    return MUX_FWD3(read_list_begin, elem_type, size);
}
static int mux_read_list_end(void *self)
{
    return INNER->vtable->read_list_end(INNER);
}
static int mux_read_set_begin(void *self,
                              t_type_t *elem_type,
                              size_t *size)
{
    return MUX_FWD3(read_set_begin, elem_type, size);
}
static int mux_read_set_end(void *self)
{
    return INNER->vtable->read_set_end(INNER);
}
static int mux_read_bool(void *self, int8_t *value)
{
    return MUX_FWD2(read_bool, value);
}
static int mux_read_byte(void *self, int8_t *value)
{
    return MUX_FWD2(read_byte, value);
}
static int mux_read_i16(void *self, int16_t *value)
{
    return MUX_FWD2(read_i16, value);
}
static int mux_read_i32(void *self, int32_t *value)
{
    return MUX_FWD2(read_i32, value);
}
static int mux_read_i64(void *self, int64_t *value)
{
    return MUX_FWD2(read_i64, value);
}
static int mux_read_double(void *self, double *value)
{
    return MUX_FWD2(read_double, value);
}
static int mux_read_string(void *self, const char **str)
{
    return MUX_FWD2(read_string, str);
}
static int mux_read_binary(void *self, const uint8_t **buf)
{
    return INNER->vtable->read_binary(INNER, buf);
}

static void mux_free(void *self)
{
    thrift_protocol_multiplexed_free((thrift_protocol_t *)self);
}

/* ------------------------------------------------------------------ */
/* Public free — must not recurse through vtable                       */
/* ------------------------------------------------------------------ */

void thrift_protocol_multiplexed_free(thrift_protocol_t *p)
{
    if (p == NULL)
        return;
    thrift_protocol_multiplexed_t *m = (thrift_protocol_multiplexed_t *)p;
    free(m->service_name);
    free(m);
}

/* ------------------------------------------------------------------ */
/* Public API                                                          */
/* ------------------------------------------------------------------ */

thrift_status_t thrift_protocol_multiplexed_new(
    thrift_protocol_t *inner,
    const char *service_name,
    thrift_protocol_t **out)
{
    if (inner == NULL || service_name == NULL || out == NULL)
        return THRIFT_STATUS_INVAL;

    thrift_protocol_multiplexed_t *m = calloc(1, sizeof(*m));
    if (m == NULL)
        return THRIFT_STATUS_NOMEM;

    m->vtable      = &mux_vtable;
    m->transport   = inner->transport;
    m->inner       = inner;
    m->service_name = strdup(service_name);

    if (m->service_name == NULL) {
        free(m);
        return THRIFT_STATUS_NOMEM;
    }

    *out = (thrift_protocol_t *)m;
    return THRIFT_STATUS_OK;
}

