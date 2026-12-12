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

#define _POSIX_C_SOURCE 200809L

#include "thrift/c_c11/thrift_application_exception.h"
#include "thrift/c_c11/protocol/thrift_protocol.h"
#include "thrift/c_c11/thrift_util.h"

#include <stdlib.h>
#include <string.h>

/* ------------------------------------------------------------------ */
/* Forward declarations                                                */
/* ------------------------------------------------------------------ */

static void           *alloc_exception(void);
static void            free_exception(void *self);
static thrift_status_t  read_exception(void *self, thrift_protocol_t *proto);
static thrift_status_t  write_exception(const void *self, thrift_protocol_t *proto);

static const thrift_application_exception_vtable_t exception_vtable = {
    .alloc   = alloc_exception,
    .free    = free_exception,
    .read    = read_exception,
    .write   = write_exception,
};

/* ------------------------------------------------------------------ */
/* VTable implementations                                              */
/* ------------------------------------------------------------------ */

static void *alloc_exception(void)
{
    thrift_application_exception_t *e = calloc(1, sizeof(*e));
    if (e != NULL)
        e->vtable = &exception_vtable;
    return e;
}

static void free_exception(void *self)
{
    thrift_application_exception_t *e = (thrift_application_exception_t *)self;
    if (e == NULL)
        return;
    free(e->message);
    free(e);
}

static thrift_status_t read_exception(void *self, thrift_protocol_t *proto)
{
    thrift_application_exception_t *e = (thrift_application_exception_t *)self;
    if (e == NULL || proto == NULL)
        return THRIFT_STATUS_INVAL;

    const char *name = NULL;
    if (thrift_protocol_read_struct_begin(proto, &name) < 0)
        return THRIFT_STATUS_PROTOCOL;

    const char *field_name = NULL;
    t_type_t field_type = T_STOP;
    int16_t field_id = 0;

    while (1) {
        thrift_status_t st = THRIFT_STATUS_PROTOCOL;
        int bytes = thrift_protocol_read_field_begin(
            proto, &field_name, &field_type, &field_id);
        if (bytes < 0)
            return THRIFT_STATUS_PROTOCOL;
        if (field_type == T_STOP) {
            st = thrift_protocol_read_field_end(proto);
            if (st != THRIFT_STATUS_OK)
                return st;
            break;
        }

        switch (field_id) {
        case 1: /* message (T_STRING) */
            if (field_type == T_STRING) {
                const char *str = NULL;
                if (thrift_protocol_read_string(proto, &str) < 0)
                    return THRIFT_STATUS_PROTOCOL;
                free(e->message);
                e->message = NULL;
                thrift_status_t st2 =
                    thrift_strdup_dup(str, strlen(str), &e->message);
                if (st2 != THRIFT_STATUS_OK)
                    return st2;
                if (thrift_protocol_read_field_end(proto) < 0)
                    return THRIFT_STATUS_PROTOCOL;
            }
            else {
                /* skip */
                if (proto->vtable->skip(proto, field_type) < 0)
                    return THRIFT_STATUS_PROTOCOL;
                if (thrift_protocol_read_field_end(proto) < 0)
                    return THRIFT_STATUS_PROTOCOL;
            }
            break;
        case 2: /* type (T_I32) */
            if (field_type == T_I32) {
                int32_t val = 0;
                if (thrift_protocol_read_i32(proto, &val) < 0)
                    return THRIFT_STATUS_PROTOCOL;
                e->type = val;
                if (thrift_protocol_read_field_end(proto) < 0)
                    return THRIFT_STATUS_PROTOCOL;
            }
            else {
                /* skip */
                if (proto->vtable->skip(proto, field_type) < 0)
                    return THRIFT_STATUS_PROTOCOL;
                if (thrift_protocol_read_field_end(proto) < 0)
                    return THRIFT_STATUS_PROTOCOL;
            }
            break;
        default:
            /* skip unknown field */
            if (proto->vtable->skip(proto, field_type) < 0)
                return THRIFT_STATUS_PROTOCOL;
            if (thrift_protocol_read_field_end(proto) < 0)
                return THRIFT_STATUS_PROTOCOL;
            break;
        }
    }

    return thrift_protocol_read_struct_end(proto) < 0
           ? THRIFT_STATUS_PROTOCOL : THRIFT_STATUS_OK;
}

static thrift_status_t write_exception(const void *self, thrift_protocol_t *proto)
{
    const thrift_application_exception_t *e = (const thrift_application_exception_t *)self;
    if (e == NULL || proto == NULL)
        return THRIFT_STATUS_INVAL;

    if (thrift_protocol_write_struct_begin(proto, "TApplicationException") < 0)
        return THRIFT_STATUS_PROTOCOL;

    /* field 1: message */
    if (e->message != NULL) {
        if (thrift_protocol_write_field_begin(
                proto, "message", T_STRING, 1) < 0)
            return THRIFT_STATUS_PROTOCOL;
        if (thrift_protocol_write_string(proto, e->message) < 0)
            return THRIFT_STATUS_PROTOCOL;
        if (thrift_protocol_write_field_end(proto) < 0)
            return THRIFT_STATUS_PROTOCOL;
    }

    /* field 2: type */
    if (thrift_protocol_write_field_begin(
            proto, "type", T_I32, 2) < 0)
        return THRIFT_STATUS_PROTOCOL;
    if (thrift_protocol_write_i32(proto, e->type) < 0)
        return THRIFT_STATUS_PROTOCOL;
    if (thrift_protocol_write_field_end(proto) < 0)
        return THRIFT_STATUS_PROTOCOL;

    /* field stop */
    if (thrift_protocol_write_field_stop(proto) < 0)
        return THRIFT_STATUS_PROTOCOL;

    return thrift_protocol_write_struct_end(proto) < 0
           ? THRIFT_STATUS_PROTOCOL : THRIFT_STATUS_OK;
}

/* ------------------------------------------------------------------ */
/* Public API                                                          */
/* ------------------------------------------------------------------ */

thrift_status_t thrift_application_exception_new(
    int32_t type, const char *message,
    thrift_application_exception_t **out)
{
    if (out == NULL)
        return THRIFT_STATUS_INVAL;

    thrift_application_exception_t *e = calloc(1, sizeof(*e));
    if (e == NULL)
        return THRIFT_STATUS_NOMEM;

    e->vtable = &exception_vtable;
    e->type = type;

    if (message != NULL) {
        e->message = strdup(message);
        if (e->message == NULL) {
            free(e);
            return THRIFT_STATUS_NOMEM;
        }
    }

    *out = e;
    return THRIFT_STATUS_OK;
}

void thrift_application_exception_free(thrift_application_exception_t *e)
{
    if (e == NULL)
        return;
    free(e->message);
    free(e);
}
