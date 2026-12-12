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

#include <stdio.h>

#include "thrift/c_c11/transport/thrift_transport.h"

#include <assert.h>

/* ------------------------------------------------------------------ */
/* Transport dispatch layer                                            */
/* ------------------------------------------------------------------ */

thrift_status_t thrift_transport_open(thrift_transport_t *t)
{
    if (t == NULL || t->vtable == NULL || t->vtable->open == NULL)
        return THRIFT_STATUS_INVAL;
    return t->vtable->open(t);
}

thrift_status_t thrift_transport_close(thrift_transport_t *t)
{
    if (t == NULL || t->vtable == NULL || t->vtable->close == NULL)
        return THRIFT_STATUS_INVAL;
    return t->vtable->close(t);
}

thrift_status_t thrift_transport_read(thrift_transport_t *t,
                                      uint8_t *buf, size_t len,
                                      size_t *bytes_read)
{
    if (t == NULL || t->vtable == NULL || t->vtable->read == NULL)
        return THRIFT_STATUS_INVAL;
    if (buf == NULL && len > 0)
        return THRIFT_STATUS_INVAL;
    if (bytes_read == NULL)
        return THRIFT_STATUS_INVAL;
    return t->vtable->read(t, buf, len, bytes_read);
}

thrift_status_t thrift_transport_read_all(thrift_transport_t *t,
                                          uint8_t *buf, size_t len,
                                          size_t *bytes_read)
{
    size_t total = 0;

    if (t == NULL || (buf == NULL && len > 0) || bytes_read == NULL)
        return THRIFT_STATUS_INVAL;

    while (total < len) {
        size_t n = 0;
        thrift_status_t st = thrift_transport_read(t, buf + total,
                                                   len - total, &n);
        if (st != THRIFT_STATUS_OK)
            return st;
        total += n;
    }

    *bytes_read = total;
    return THRIFT_STATUS_OK;
}

thrift_status_t thrift_transport_write(thrift_transport_t *t,
                                       const uint8_t *buf, size_t len,
                                       size_t *bytes_written)
{
    if (t == NULL || t->vtable == NULL || t->vtable->write == NULL)
        return THRIFT_STATUS_INVAL;
    if (buf == NULL && len > 0)
        return THRIFT_STATUS_INVAL;
    if (bytes_written == NULL)
        return THRIFT_STATUS_INVAL;
    return t->vtable->write(t, buf, len, bytes_written);
}

thrift_status_t thrift_transport_flush(thrift_transport_t *t)
{
    fprintf(stderr, "[DEBUG3] thrift_transport_flush(t=%p vtable=%p)\n", (void *)t, (void *)t->vtable);
    if (t == NULL || t->vtable == NULL)
        return THRIFT_STATUS_INVAL;
    if (t->vtable->flush == NULL) {
        fprintf(stderr, "[DEBUG3] flush is NULL -> OK\n");
        return THRIFT_STATUS_OK;
    }
    fprintf(stderr, "[DEBUG3] calling flush\n");
    return t->vtable->flush(t);
}

void thrift_transport_free(thrift_transport_t *t)
{
    if (t == NULL)
        return;
    if (t->vtable == NULL || t->vtable->free == NULL)
        return;
    t->vtable->free(t);
}
