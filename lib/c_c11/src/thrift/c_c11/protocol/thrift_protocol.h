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

#ifndef THRIFT_PROTOCOL_H
#define THRIFT_PROTOCOL_H

#include <stdint.h>
#include <stddef.h>

#include "thrift/c_c11/thrift.h"
#include "thrift/c_c11/transport/thrift_transport.h"

/*
 * Protocol VTable — all concrete protocols must provide these.
 * Each method returns the number of bytes written/read on success,
 * or a negative thrift_status_t on error.
 * Uses void* self to avoid forward-declaration issues in MSVC.
 */
struct thrift_protocol_vtable {
    /* Message */
    int (*write_message_begin)(void *self,
                               const char *name,
                               t_message_type_t type,
                               int32_t seqid);
    int (*write_message_end)(void *self);

    /* Struct */
    int (*write_struct_begin)(void *self,
                              const char *name);
    int (*write_struct_end)(void *self);

    /* Field */
    int (*write_field_begin)(void *self,
                             const char *name,
                             t_type_t type, int16_t id);
    int (*write_field_end)(void *self);
    int (*write_field_stop)(void *self);

    /* Map */
    int (*write_map_begin)(void *self,
                           t_type_t key_type,
                           t_type_t value_type,
                           size_t size);
    int (*write_map_end)(void *self);

    /* List/Set */
    int (*write_list_begin)(void *self,
                            t_type_t elem_type, size_t size);
    int (*write_list_end)(void *self);
    int (*write_set_begin)(void *self,
                           t_type_t elem_type, size_t size);
    int (*write_set_end)(void *self);

    /* Primitives */
    int (*write_bool)(void *self, int8_t value);
    int (*write_byte)(void *self, int8_t value);
    int (*write_i16)(void *self, int16_t value);
    int (*write_i32)(void *self, int32_t value);
    int (*write_i64)(void *self, int64_t value);
    int (*write_double)(void *self, double value);
    int (*write_string)(void *self,
                        const char *str);
    int (*write_binary)(void *self,
                        const uint8_t *buf, size_t len);

    /* Skip — recursively skip unknown fields */
    int (*skip)(void *self, t_type_t type);

    /* Read side — mirrors write with out-parameters */
    int (*read_message_begin)(void *self,
                              const char **name,
                              t_message_type_t *type,
                              int32_t *seqid);
    int (*read_message_end)(void *self);
    int (*read_struct_begin)(void *self,
                             const char **name);
    int (*read_struct_end)(void *self);
    int (*read_field_begin)(void *self,
                            const char **name,
                            t_type_t *type,
                            int16_t *id);
    int (*read_field_end)(void *self);
    int (*read_map_begin)(void *self,
                          t_type_t *key_type,
                          t_type_t *value_type,
                          size_t *size);
    int (*read_map_end)(void *self);
    int (*read_list_begin)(void *self,
                           t_type_t *elem_type,
                           size_t *size);
    int (*read_list_end)(void *self);
    int (*read_set_begin)(void *self,
                          t_type_t *elem_type,
                          size_t *size);
    int (*read_set_end)(void *self);
    int (*read_bool)(void *self, int8_t *value);
    int (*read_byte)(void *self, int8_t *value);
    int (*read_i16)(void *self, int16_t *value);
    int (*read_i32)(void *self, int32_t *value);
    int (*read_i64)(void *self, int64_t *value);
    int (*read_double)(void *self, double *value);
    int (*read_string)(void *self,
                       const char **str);
    int (*read_binary)(void *self,
                       const uint8_t **buf);

    void (*free)(void *self);
};

struct thrift_protocol {
    const struct thrift_protocol_vtable *vtable;
    thrift_transport_t *transport;
};

/*
 * Public API
 */
thrift_status_t thrift_protocol_new(thrift_transport_t *transport,
                                    thrift_protocol_t **out);
thrift_status_t thrift_protocol_new_with_transport(
    thrift_protocol_t *proto, thrift_transport_t *transport);

/* Write helpers */
int thrift_protocol_write_message_begin(thrift_protocol_t *p,
                                        const char *name,
                                        t_message_type_t type,
                                        int32_t seqid);
int thrift_protocol_write_message_end(thrift_protocol_t *p);
int thrift_protocol_write_struct_begin(thrift_protocol_t *p,
                                       const char *name);
int thrift_protocol_write_struct_end(thrift_protocol_t *p);
int thrift_protocol_write_field_begin(thrift_protocol_t *p,
                                      const char *name,
                                      t_type_t type, int16_t id);
int thrift_protocol_write_field_end(thrift_protocol_t *p);
int thrift_protocol_write_field_stop(thrift_protocol_t *p);
int thrift_protocol_write_map_begin(thrift_protocol_t *p,
                                    t_type_t key_type,
                                    t_type_t value_type,
                                    size_t size);
int thrift_protocol_write_map_end(thrift_protocol_t *p);
int thrift_protocol_write_list_begin(thrift_protocol_t *p,
                                     t_type_t elem_type,
                                     size_t size);
int thrift_protocol_write_list_end(thrift_protocol_t *p);
int thrift_protocol_write_set_begin(thrift_protocol_t *p,
                                    t_type_t elem_type,
                                    size_t size);
int thrift_protocol_write_set_end(thrift_protocol_t *p);
int thrift_protocol_write_bool(thrift_protocol_t *p, int8_t value);
int thrift_protocol_write_byte(thrift_protocol_t *p, int8_t value);
int thrift_protocol_write_i16(thrift_protocol_t *p, int16_t value);
int thrift_protocol_write_i32(thrift_protocol_t *p, int32_t value);
int thrift_protocol_write_i64(thrift_protocol_t *p, int64_t value);
int thrift_protocol_write_double(thrift_protocol_t *p, double value);
int thrift_protocol_write_string(thrift_protocol_t *p,
                                 const char *str);
int thrift_protocol_write_binary(thrift_protocol_t *p,
                                 const uint8_t *buf, size_t len);
int thrift_protocol_skip(thrift_protocol_t *p, t_type_t type);

/* Read helpers */
int thrift_protocol_read_message_begin(thrift_protocol_t *p,
                                       const char **name,
                                       t_message_type_t *type,
                                       int32_t *seqid);
int thrift_protocol_read_message_end(thrift_protocol_t *p);
int thrift_protocol_read_struct_begin(thrift_protocol_t *p,
                                      const char **name);
int thrift_protocol_read_struct_end(thrift_protocol_t *p);
int thrift_protocol_read_field_begin(thrift_protocol_t *p,
                                     const char **name,
                                     t_type_t *type, int16_t *id);
int thrift_protocol_read_field_end(thrift_protocol_t *p);
int thrift_protocol_read_map_begin(thrift_protocol_t *p,
                                   t_type_t *key_type,
                                   t_type_t *value_type,
                                   size_t *size);
int thrift_protocol_read_map_end(thrift_protocol_t *p);
int thrift_protocol_read_list_begin(thrift_protocol_t *p,
                                    t_type_t *elem_type,
                                    size_t *size);
int thrift_protocol_read_list_end(thrift_protocol_t *p);
int thrift_protocol_read_set_begin(thrift_protocol_t *p,
                                   t_type_t *elem_type,
                                   size_t *size);
int thrift_protocol_read_set_end(thrift_protocol_t *p);
int thrift_protocol_read_bool(thrift_protocol_t *p, int8_t *value);
int thrift_protocol_read_byte(thrift_protocol_t *p, int8_t *value);
int thrift_protocol_read_i16(thrift_protocol_t *p, int16_t *value);
int thrift_protocol_read_i32(thrift_protocol_t *p, int32_t *value);
int thrift_protocol_read_i64(thrift_protocol_t *p, int64_t *value);
int thrift_protocol_read_double(thrift_protocol_t *p, double *value);
int thrift_protocol_read_string(thrift_protocol_t *p,
                                const char **str);
int thrift_protocol_read_binary(thrift_protocol_t *p,
                                const uint8_t **buf);

void thrift_protocol_free(thrift_protocol_t *p);

#endif /* THRIFT_PROTOCOL_H */
