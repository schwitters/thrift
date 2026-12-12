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

#include "thrift/c_c11/protocol/thrift_protocol.h"

/*
 * Base protocol dispatch layer.
 * This is a thin shim — concrete protocols (binary, compact)
 * implement the VTable and the public API calls through it.
 */

/* Write dispatchers — forward to vtable */
static inline int dispatch_write_message_begin(thrift_protocol_t *p,
                                               const char *name,
                                               t_message_type_t type,
                                               int32_t seqid)
{
    return p->vtable->write_message_begin(p, name, type, seqid);
}
static inline int dispatch_write_message_end(thrift_protocol_t *p)
{
    return p->vtable->write_message_end(p);
}
static inline int dispatch_write_struct_begin(thrift_protocol_t *p,
                                              const char *name)
{
    return p->vtable->write_struct_begin(p, name);
}
static inline int dispatch_write_struct_end(thrift_protocol_t *p)
{
    return p->vtable->write_struct_end(p);
}
static inline int dispatch_write_field_begin(thrift_protocol_t *p,
                                             const char *name,
                                             t_type_t type, int16_t id)
{
    return p->vtable->write_field_begin(p, name, type, id);
}
static inline int dispatch_write_field_end(thrift_protocol_t *p)
{
    return p->vtable->write_field_end(p);
}
static inline int dispatch_write_field_stop(thrift_protocol_t *p)
{
    return p->vtable->write_field_stop(p);
}
static inline int dispatch_write_map_begin(thrift_protocol_t *p,
                                           t_type_t key_type,
                                           t_type_t value_type,
                                           size_t size)
{
    return p->vtable->write_map_begin(p, key_type, value_type, size);
}
static inline int dispatch_write_map_end(thrift_protocol_t *p)
{
    return p->vtable->write_map_end(p);
}
static inline int dispatch_write_list_begin(thrift_protocol_t *p,
                                            t_type_t elem_type,
                                            size_t size)
{
    return p->vtable->write_list_begin(p, elem_type, size);
}
static inline int dispatch_write_list_end(thrift_protocol_t *p)
{
    return p->vtable->write_list_end(p);
}
static inline int dispatch_write_set_begin(thrift_protocol_t *p,
                                           t_type_t elem_type,
                                           size_t size)
{
    return p->vtable->write_set_begin(p, elem_type, size);
}
static inline int dispatch_write_set_end(thrift_protocol_t *p)
{
    return p->vtable->write_set_end(p);
}
static inline int dispatch_write_bool(thrift_protocol_t *p, int8_t value)
{
    return p->vtable->write_bool(p, value);
}
static inline int dispatch_write_byte(thrift_protocol_t *p, int8_t value)
{
    return p->vtable->write_byte(p, value);
}
static inline int dispatch_write_i16(thrift_protocol_t *p, int16_t value)
{
    return p->vtable->write_i16(p, value);
}
static inline int dispatch_write_i32(thrift_protocol_t *p, int32_t value)
{
    return p->vtable->write_i32(p, value);
}
static inline int dispatch_write_i64(thrift_protocol_t *p, int64_t value)
{
    return p->vtable->write_i64(p, value);
}
static inline int dispatch_write_double(thrift_protocol_t *p, double value)
{
    return p->vtable->write_double(p, value);
}
static inline int dispatch_write_string(thrift_protocol_t *p, const char *str)
{
    return p->vtable->write_string(p, str);
}
static inline int dispatch_skip(thrift_protocol_t *p, t_type_t type)
{
    return p->vtable->skip(p, type);
}

int thrift_protocol_write_message_begin(thrift_protocol_t *p,
                                        const char *name,
                                        t_message_type_t type,
                                        int32_t seqid)
{
    return dispatch_write_message_begin(p, name, type, seqid);
}
int thrift_protocol_write_message_end(thrift_protocol_t *p)
{
    return dispatch_write_message_end(p);
}
int thrift_protocol_write_struct_begin(thrift_protocol_t *p,
                                       const char *name)
{
    return dispatch_write_struct_begin(p, name);
}
int thrift_protocol_write_struct_end(thrift_protocol_t *p)
{
    return dispatch_write_struct_end(p);
}
int thrift_protocol_write_field_begin(thrift_protocol_t *p,
                                      const char *name,
                                      t_type_t type, int16_t id)
{
    return dispatch_write_field_begin(p, name, type, id);
}
int thrift_protocol_write_field_end(thrift_protocol_t *p)
{
    return dispatch_write_field_end(p);
}
int thrift_protocol_write_field_stop(thrift_protocol_t *p)
{
    return dispatch_write_field_stop(p);
}
int thrift_protocol_write_map_begin(thrift_protocol_t *p,
                                    t_type_t key_type,
                                    t_type_t value_type,
                                    size_t size)
{
    return dispatch_write_map_begin(p, key_type, value_type, size);
}
int thrift_protocol_write_map_end(thrift_protocol_t *p)
{
    return dispatch_write_map_end(p);
}
int thrift_protocol_write_list_begin(thrift_protocol_t *p,
                                     t_type_t elem_type,
                                     size_t size)
{
    return dispatch_write_list_begin(p, elem_type, size);
}
int thrift_protocol_write_list_end(thrift_protocol_t *p)
{
    return dispatch_write_list_end(p);
}
int thrift_protocol_write_set_begin(thrift_protocol_t *p,
                                    t_type_t elem_type,
                                    size_t size)
{
    return dispatch_write_set_begin(p, elem_type, size);
}
int thrift_protocol_write_set_end(thrift_protocol_t *p)
{
    return dispatch_write_set_end(p);
}
int thrift_protocol_write_bool(thrift_protocol_t *p, int8_t value)
{
    return dispatch_write_bool(p, value);
}
int thrift_protocol_write_byte(thrift_protocol_t *p, int8_t value)
{
    return dispatch_write_byte(p, value);
}
int thrift_protocol_write_i16(thrift_protocol_t *p, int16_t value)
{
    return dispatch_write_i16(p, value);
}
int thrift_protocol_write_i32(thrift_protocol_t *p, int32_t value)
{
    return dispatch_write_i32(p, value);
}
int thrift_protocol_write_i64(thrift_protocol_t *p, int64_t value)
{
    return dispatch_write_i64(p, value);
}
int thrift_protocol_write_double(thrift_protocol_t *p, double value)
{
    return dispatch_write_double(p, value);
}
int thrift_protocol_write_string(thrift_protocol_t *p, const char *str)
{
    return dispatch_write_string(p, str);
}
int thrift_protocol_skip(thrift_protocol_t *p, t_type_t type)
{
    return dispatch_skip(p, type);
}

/* Read dispatchers — forward to vtable */
static inline int dispatch_read_message_begin(thrift_protocol_t *p,
                                              const char **name,
                                              t_message_type_t *type,
                                              int32_t *seqid)
{
    return p->vtable->read_message_begin(p, name, type, seqid);
}
static inline int dispatch_read_message_end(thrift_protocol_t *p)
{
    return p->vtable->read_message_end(p);
}
static inline int dispatch_read_struct_begin(thrift_protocol_t *p,
                                             const char **name)
{
    return p->vtable->read_struct_begin(p, name);
}
static inline int dispatch_read_struct_end(thrift_protocol_t *p)
{
    return p->vtable->read_struct_end(p);
}
static inline int dispatch_read_field_begin(thrift_protocol_t *p,
                                            const char **name,
                                            t_type_t *type, int16_t *id)
{
    return p->vtable->read_field_begin(p, name, type, id);
}
static inline int dispatch_read_field_end(thrift_protocol_t *p)
{
    return p->vtable->read_field_end(p);
}
static inline int dispatch_read_map_begin(thrift_protocol_t *p,
                                          t_type_t *key_type,
                                          t_type_t *value_type,
                                          size_t *size)
{
    return p->vtable->read_map_begin(p, key_type, value_type, size);
}
static inline int dispatch_read_map_end(thrift_protocol_t *p)
{
    return p->vtable->read_map_end(p);
}
static inline int dispatch_read_list_begin(thrift_protocol_t *p,
                                           t_type_t *elem_type,
                                           size_t *size)
{
    return p->vtable->read_list_begin(p, elem_type, size);
}
static inline int dispatch_read_list_end(thrift_protocol_t *p)
{
    return p->vtable->read_list_end(p);
}
static inline int dispatch_read_set_begin(thrift_protocol_t *p,
                                          t_type_t *elem_type,
                                          size_t *size)
{
    return p->vtable->read_set_begin(p, elem_type, size);
}
static inline int dispatch_read_set_end(thrift_protocol_t *p)
{
    return p->vtable->read_set_end(p);
}
static inline int dispatch_read_bool(thrift_protocol_t *p, int8_t *value)
{
    return p->vtable->read_bool(p, value);
}
static inline int dispatch_read_byte(thrift_protocol_t *p, int8_t *value)
{
    return p->vtable->read_byte(p, value);
}
static inline int dispatch_read_i16(thrift_protocol_t *p, int16_t *value)
{
    return p->vtable->read_i16(p, value);
}
static inline int dispatch_read_i32(thrift_protocol_t *p, int32_t *value)
{
    return p->vtable->read_i32(p, value);
}
static inline int dispatch_read_i64(thrift_protocol_t *p, int64_t *value)
{
    return p->vtable->read_i64(p, value);
}
static inline int dispatch_read_double(thrift_protocol_t *p, double *value)
{
    return p->vtable->read_double(p, value);
}
static inline int dispatch_read_string(thrift_protocol_t *p, const char **str)
{
    return p->vtable->read_string(p, str);
}
static inline int dispatch_read_binary(thrift_protocol_t *p,
                                       const uint8_t **buf)
{
    return p->vtable->read_binary(p, buf);
}

int thrift_protocol_read_message_begin(thrift_protocol_t *p,
                                       const char **name,
                                       t_message_type_t *type,
                                       int32_t *seqid)
{
    return dispatch_read_message_begin(p, name, type, seqid);
}
int thrift_protocol_read_message_end(thrift_protocol_t *p)
{
    return dispatch_read_message_end(p);
}
int thrift_protocol_read_struct_begin(thrift_protocol_t *p,
                                      const char **name)
{
    return dispatch_read_struct_begin(p, name);
}
int thrift_protocol_read_struct_end(thrift_protocol_t *p)
{
    return dispatch_read_struct_end(p);
}
int thrift_protocol_read_field_begin(thrift_protocol_t *p,
                                     const char **name,
                                     t_type_t *type, int16_t *id)
{
    return dispatch_read_field_begin(p, name, type, id);
}
int thrift_protocol_read_field_end(thrift_protocol_t *p)
{
    return dispatch_read_field_end(p);
}
int thrift_protocol_read_map_begin(thrift_protocol_t *p,
                                   t_type_t *key_type,
                                   t_type_t *value_type,
                                   size_t *size)
{
    return dispatch_read_map_begin(p, key_type, value_type, size);
}
int thrift_protocol_read_map_end(thrift_protocol_t *p)
{
    return dispatch_read_map_end(p);
}
int thrift_protocol_read_list_begin(thrift_protocol_t *p,
                                    t_type_t *elem_type,
                                    size_t *size)
{
    return dispatch_read_list_begin(p, elem_type, size);
}
int thrift_protocol_read_list_end(thrift_protocol_t *p)
{
    return dispatch_read_list_end(p);
}
int thrift_protocol_read_set_begin(thrift_protocol_t *p,
                                   t_type_t *elem_type,
                                   size_t *size)
{
    return dispatch_read_set_begin(p, elem_type, size);
}
int thrift_protocol_read_set_end(thrift_protocol_t *p)
{
    return dispatch_read_set_end(p);
}
int thrift_protocol_read_bool(thrift_protocol_t *p, int8_t *value)
{
    return dispatch_read_bool(p, value);
}
int thrift_protocol_read_byte(thrift_protocol_t *p, int8_t *value)
{
    return dispatch_read_byte(p, value);
}
int thrift_protocol_read_i16(thrift_protocol_t *p, int16_t *value)
{
    return dispatch_read_i16(p, value);
}
int thrift_protocol_read_i32(thrift_protocol_t *p, int32_t *value)
{
    return dispatch_read_i32(p, value);
}
int thrift_protocol_read_i64(thrift_protocol_t *p, int64_t *value)
{
    return dispatch_read_i64(p, value);
}
int thrift_protocol_read_double(thrift_protocol_t *p, double *value)
{
    return dispatch_read_double(p, value);
}
int thrift_protocol_read_string(thrift_protocol_t *p, const char **str)
{
    return dispatch_read_string(p, str);
}
int thrift_protocol_read_binary(thrift_protocol_t *p,
                                const uint8_t **buf)
{
    return dispatch_read_binary(p, buf);
}

void thrift_protocol_free(thrift_protocol_t *p)
{
    if (p == NULL)
        return;
    if (p->vtable->free)
        p->vtable->free(p);
}
