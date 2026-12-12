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

#include "thrift/c_c11/transport/thrift_transport_buffered.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* ------------------------------------------------------------------ */
/* Forward declarations                                                */
/* ------------------------------------------------------------------ */

static thrift_status_t buf_open(void *self);
static thrift_status_t buf_close(void *self);
static thrift_status_t buf_read(void *self,
                                uint8_t *buf, size_t len,
                                size_t *bytes_read);
static thrift_status_t buf_write(void *self,
                                 const uint8_t *buf, size_t len,
                                 size_t *bytes_written);
static thrift_status_t buf_flush(void *self);
static void            buf_free(void *self);

static const struct thrift_transport_vtable buf_vtable = {
    .open      = buf_open,
    .close     = buf_close,
    .read      = buf_read,
    .write     = buf_write,
    .flush     = buf_flush,
    .free      = buf_free,
};

/* ------------------------------------------------------------------ */
/* Transport VTable implementation                                     */
/* ------------------------------------------------------------------ */

static thrift_status_t buf_open(void *self)
{
    thrift_buffered_transport_t *bt = (thrift_buffered_transport_t *)self;
    return thrift_transport_open(bt->underlying);
}

static thrift_status_t buf_close(void *self)
{
    thrift_buffered_transport_t *bt = (thrift_buffered_transport_t *)self;
    return thrift_transport_close(bt->underlying);
}

static thrift_status_t buf_read(void *self,
                                uint8_t *buf, size_t len,
                                size_t *bytes_read)
{
    thrift_buffered_transport_t *bt = (thrift_buffered_transport_t *)self;

    if (buf == NULL && len > 0)
        return THRIFT_STATUS_INVAL;
    if (len == 0) {
        *bytes_read = 0;
        return THRIFT_STATUS_OK;
    }

    size_t total = 0;

    /* Drain read buffer first */
    while (total < len) {
        size_t available = bt->read_end - bt->read_pos;
        if (available > 0) {
            size_t n = len - total < available ? len - total : available;
            memcpy(buf + total, bt->read_buffer + bt->read_pos, n);
            bt->read_pos += n;
            total += n;
        }

        if (total >= len)
            break;

        /* Read more from underlying */
        size_t n = 0;
        size_t available_space = bt->read_buf_size - bt->read_end;
        if (available_space == 0) {
            /* Buffer full — compact by shifting remaining data to front */
            if (bt->read_pos > 0) {
                size_t remaining = bt->read_end - bt->read_pos;
                memmove(bt->read_buffer, bt->read_buffer + bt->read_pos, remaining);
                bt->read_end = remaining;
                bt->read_pos = 0;
            } else {
                /* Buffer is completely full with no data to drain */
                break;
            }
        }

        size_t to_read = bt->read_buf_size - bt->read_end;
        thrift_status_t st = thrift_transport_read(bt->underlying,
                                                    bt->read_buffer + bt->read_end,
                                                    to_read,
                                                    &n);
        if (st != THRIFT_STATUS_OK) {
            if (total > 0) {
                *bytes_read = total;
                return THRIFT_STATUS_OK;
            }
            return st;
        }
        if (n == 0) {
            if (total > 0) {
                *bytes_read = total;
                return THRIFT_STATUS_OK;
            }
            return THRIFT_STATUS_EOF;
        }
        bt->read_end += n;
    }

    *bytes_read = total;
    return THRIFT_STATUS_OK;
}

static thrift_status_t buf_write(void *self,
                                 const uint8_t *buf, size_t len,
                                 size_t *bytes_written)
{
    thrift_buffered_transport_t *bt = (thrift_buffered_transport_t *)self;

    if (buf == NULL && len > 0)
        return THRIFT_STATUS_INVAL;

    if (len == 0) {
        *bytes_written = 0;
        return THRIFT_STATUS_OK;
    }

    /* Direct write if buffer would be too large */
    if (bt->write_size + len > bt->write_buf_size) {
        /* Flush existing buffer first to avoid stranded data */
        if (bt->write_size > 0) {
            size_t n = 0;
            thrift_status_t st = thrift_transport_write(bt->underlying,
                                                       bt->write_buffer,
                                                       bt->write_size, &n);
            if (st != THRIFT_STATUS_OK)
                return st;
            bt->write_size = 0;
        }
        size_t total_written = 0;
        while (total_written < len) {
            size_t n = 0;
            thrift_status_t st = thrift_transport_write(bt->underlying,
                                                       buf + total_written,
                                                       len - total_written, &n);
            if (st != THRIFT_STATUS_OK || n == 0)
                return st;
            total_written += n;
        }
        *bytes_written = total_written;
        return THRIFT_STATUS_OK;
    }

    memcpy(bt->write_buffer + bt->write_size, buf, len);
    bt->write_size += len;
    *bytes_written = len;

    return THRIFT_STATUS_OK;
}

static thrift_status_t buf_flush(void *self)
{
    thrift_buffered_transport_t *bt = (thrift_buffered_transport_t *)self;

    fprintf(stderr, "[DEBUG] buf_flush: write_size=%zu\n", bt->write_size);
    if (bt->write_size == 0)
        return THRIFT_STATUS_OK;

    size_t n = 0;
    size_t total_written = 0;
    while (total_written < bt->write_size) {
        n = 0;
        thrift_status_t st = thrift_transport_write(bt->underlying,
                                                    bt->write_buffer + total_written,
                                                    bt->write_size - total_written, &n);
        fprintf(stderr, "[DEBUG] buf_flush: write ret=%d n=%zu total=%zu\n",
                (int)st, n, total_written);
        if (st != THRIFT_STATUS_OK || n == 0)
            return st;
        total_written += n;
    }

    bt->write_size = 0;
    {
        thrift_status_t fst = thrift_transport_flush(bt->underlying);
        fprintf(stderr, "[DEBUG] buf_flush: underlying_flush ret=%d\n", (int)fst);
        return fst;
    }
}

static void buf_free(void *self)
{
    thrift_buffered_transport_t *bt = (thrift_buffered_transport_t *)self;
    /* Flush remaining write data before freeing */
    if (bt->write_size > 0) {
        size_t n = 0;
        thrift_transport_write(bt->underlying,
                               bt->write_buffer,
                               bt->write_size, &n);
    }
    free(bt->read_buffer);
    free(bt->write_buffer);
    thrift_transport_free(bt->underlying);
    free(bt);
}

/* ------------------------------------------------------------------ */
/* Public API                                                          */
/* ------------------------------------------------------------------ */

thrift_status_t thrift_buffered_transport_new(
    thrift_transport_t *inner, thrift_transport_t **out)
{
    if (inner == NULL || out == NULL)
        return THRIFT_STATUS_INVAL;

    thrift_buffered_transport_t *bt = calloc(1, sizeof(*bt));
    if (bt == NULL)
        return THRIFT_STATUS_NOMEM;

    bt->vtable        = &buf_vtable;
    bt->underlying    = inner;
    bt->read_buffer   = NULL;
    bt->read_pos      = 0;
    bt->read_end      = 0;
    bt->read_buf_size = 0;
    bt->write_buffer  = NULL;
    bt->write_size    = 0;
    bt->write_buf_size = 0;

    /* Allocate read buffer */
    bt->read_buffer = malloc(THRIFT_BUFFER_DEFAULT_SIZE);
    if (bt->read_buffer == NULL) {
        free(bt);
        return THRIFT_STATUS_NOMEM;
    }
    bt->read_buf_size = THRIFT_BUFFER_DEFAULT_SIZE;

    /* Allocate write buffer */
    bt->write_buffer = malloc(THRIFT_BUFFER_DEFAULT_SIZE);
    if (bt->write_buffer == NULL) {
        free(bt->read_buffer);
        free(bt);
        return THRIFT_STATUS_NOMEM;
    }
    bt->write_buf_size = THRIFT_BUFFER_DEFAULT_SIZE;

    *out = (thrift_transport_t *)bt;
    return THRIFT_STATUS_OK;
}

void thrift_buffered_transport_free(thrift_transport_t *t)
{
    thrift_transport_free(t);
}

thrift_status_t thrift_buffered_transport_flush(thrift_transport_t *t)
{
    fprintf(stderr, "[DEBUG2] thrift_buffered_transport_flush(t=%p)\n", (void *)t);
    if (t == NULL)
        return THRIFT_STATUS_INVAL;
    fprintf(stderr, "[DEBUG2] calling thrift_transport_flush\n");
    return thrift_transport_flush(t);
}
