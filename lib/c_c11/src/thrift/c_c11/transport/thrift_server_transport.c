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

#include "thrift/c_c11/transport/thrift_server_transport.h"

#include <stdio.h>
#include <stdlib.h>

/* ------------------------------------------------------------------ */
/* VTable implementations (base class — all delegate to concrete impl) */
/* ------------------------------------------------------------------ */

static thrift_status_t srv_listen(void *self)
{
    thrift_server_transport_t *st = (thrift_server_transport_t *)self;
    if (st == NULL || st->vtable == NULL || st->vtable->listen == NULL)
        return THRIFT_STATUS_INVAL;
    return st->vtable->listen(self);
}

static thrift_status_t srv_accept(void *self, thrift_transport_t **client_out)
{
    thrift_server_transport_t *st = (thrift_server_transport_t *)self;
    if (st == NULL || st->vtable == NULL || st->vtable->accept == NULL)
        return THRIFT_STATUS_INVAL;
    if (client_out == NULL)
        return THRIFT_STATUS_INVAL;
    return st->vtable->accept(self, client_out);
}

static thrift_status_t srv_close(void *self)
{
    thrift_server_transport_t *st = (thrift_server_transport_t *)self;
    if (st == NULL || st->vtable == NULL || st->vtable->close == NULL)
        return THRIFT_STATUS_INVAL;
    return st->vtable->close(self);
}

static void update_known_size(void *self, int64_t size)
{
    thrift_server_transport_t *st = (thrift_server_transport_t *)self;
    if (st == NULL || st->vtable == NULL || st->vtable->update_known_message_size == NULL)
        return;
    st->vtable->update_known_message_size(self, size);
}

static thrift_status_t check_bytes_available(void *self)
{
    thrift_server_transport_t *st = (thrift_server_transport_t *)self;
    if (st == NULL || st->vtable == NULL || st->vtable->check_read_bytes_available == NULL)
        return THRIFT_STATUS_INVAL;
    return st->vtable->check_read_bytes_available(self);
}

static void reset_consumed(void *self)
{
    thrift_server_transport_t *st = (thrift_server_transport_t *)self;
    if (st == NULL || st->vtable == NULL || st->vtable->reset_consumed_message_size == NULL)
        return;
    st->vtable->reset_consumed_message_size(self);
}

static int64_t count_consumed(void *self)
{
    thrift_server_transport_t *st = (thrift_server_transport_t *)self;
    if (st == NULL || st->vtable == NULL || st->vtable->count_consumed_message_bytes == NULL)
        return 0;
    return st->vtable->count_consumed_message_bytes(self);
}

static void do_free(void *self)
{
    thrift_server_transport_t *st = (thrift_server_transport_t *)self;
    if (st == NULL || st->vtable == NULL || st->vtable->free == NULL)
        return;
    st->vtable->free(self);
}

static const struct thrift_server_transport_vtable base_vtable = {
    .listen                   = srv_listen,
    .accept                   = srv_accept,
    .close                    = srv_close,
    .update_known_message_size = update_known_size,
    .check_read_bytes_available = check_bytes_available,
    .reset_consumed_message_size = reset_consumed,
    .count_consumed_message_bytes = count_consumed,
    .free                     = do_free,
};

/* ------------------------------------------------------------------ */
/* Public API — constructors / destructors                           */
/* ------------------------------------------------------------------ */

static void server_transport_init(thrift_server_transport_t *st)
{
    st->vtable          = &base_vtable;
    st->configuration   = NULL;
    st->remaining_message_size = 0;
    st->known_message_size      = 0;
    st->consumed_message_bytes  = 0;
}

thrift_status_t thrift_server_transport_new(
    thrift_server_transport_t **out)
{
    if (out == NULL)
        return THRIFT_STATUS_INVAL;

    thrift_server_transport_t *st = calloc(1, sizeof(*st));
    if (st == NULL)
        return THRIFT_STATUS_NOMEM;

    server_transport_init(st);
    *out = st;
    return THRIFT_STATUS_OK;
}

/* ------------------------------------------------------------------ */
/* Public API — server operations                                     */
/* ------------------------------------------------------------------ */

thrift_status_t thrift_server_transport_open(thrift_server_transport_t *st)
{
    if (st == NULL)
        return THRIFT_STATUS_INVAL;
    return srv_listen(st);
}

thrift_status_t thrift_server_transport_accept(
    thrift_server_transport_t *st,
    thrift_transport_t **client_out)
{
    if (st == NULL || client_out == NULL)
        return THRIFT_STATUS_INVAL;
    return srv_accept(st, client_out);
}

thrift_status_t thrift_server_transport_close(thrift_server_transport_t *st)
{
    if (st == NULL)
        return THRIFT_STATUS_INVAL;
    return srv_close(st);
}

void thrift_server_transport_free(thrift_server_transport_t *st)
{
    if (st == NULL)
        return;
    do_free(st);
}

/* ------------------------------------------------------------------ */
/* Public API — message size tracking                                 */
/* ------------------------------------------------------------------ */

void thrift_server_transport_update_known_message_size(
    thrift_server_transport_t *st, int64_t size)
{
    if (st == NULL)
        return;

    st->known_message_size = size;

    /* Use configured max if no explicit size given */
    if (size <= 0 && st->configuration != NULL)
        st->remaining_message_size = st->configuration->max_message_size;
    else
        st->remaining_message_size = size;
}

thrift_status_t thrift_server_transport_check_read_bytes_available(
    thrift_server_transport_t *st)
{
    if (st == NULL)
        return THRIFT_STATUS_INVAL;

    if (st->known_message_size > 0 &&
        st->consumed_message_bytes > st->known_message_size) {
        fprintf(stderr,
            "TServerTransport: consumed bytes (%lld) exceed message size (%lld)\n",
            (long long)st->consumed_message_bytes,
            (long long)st->known_message_size);
        return THRIFT_STATUS_OVERFLOW;
    }

    if (st->remaining_message_size < 0) {
        fprintf(stderr,
            "TServerTransport: message size limit exceeded\n");
        return THRIFT_STATUS_OVERFLOW;
    }

    return THRIFT_STATUS_OK;
}

void thrift_server_transport_reset_consumed_message_size(
    thrift_server_transport_t *st)
{
    if (st == NULL)
        return;
    st->consumed_message_bytes = 0;
    st->remaining_message_size = st->known_message_size;
    st->known_message_size = 0;
}

int64_t thrift_server_transport_count_consumed_message_bytes(
    thrift_server_transport_t *st)
{
    if (st == NULL)
        return 0;

    int64_t consumed = st->consumed_message_bytes;

    /* Count bytes from underlying transport if available */
    if (st->vtable != NULL && st->vtable->count_consumed_message_bytes != NULL) {
        /* Delegate to concrete impl */
        consumed += st->vtable->count_consumed_message_bytes(st);
    }

    return consumed;
}
