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

#include "thrift/c_c11/transport/thrift_transport_framed.h"
#include "thrift/c_c11/thrift_util.h"
#include "thrift/c_c11/thrift_constants.h"

#include <stdlib.h>
#include <string.h>

/* ------------------------------------------------------------------ */
/* Forward declarations                                                */
/* ------------------------------------------------------------------ */

static thrift_status_t framed_open(void *self);
static thrift_status_t framed_close(void *self);
static thrift_status_t framed_read(void *self,
                                   uint8_t *buf, size_t len,
                                   size_t *bytes_read);
static thrift_status_t framed_write(void *self,
                                    const uint8_t *buf, size_t len,
                                    size_t *bytes_written);
static thrift_status_t framed_flush(void *self);
static void            framed_free(void *self);

static const struct thrift_transport_vtable framed_vtable = {
    .open      = framed_open,
    .close     = framed_close,
    .read      = framed_read,
    .write     = framed_write,
    .flush     = framed_flush,
    .free      = framed_free,
};

/* ------------------------------------------------------------------ */
/* Transport VTable implementation                                     */
/* ------------------------------------------------------------------ */

static thrift_status_t framed_open(void *self)
{
    thrift_framed_transport_t *ft = (thrift_framed_transport_t *)self;
    return thrift_transport_open(ft->underlying);
}

static thrift_status_t framed_close(void *self)
{
    thrift_framed_transport_t *ft = (thrift_framed_transport_t *)self;
    return thrift_transport_close(ft->underlying);
}

static thrift_status_t framed_read(void *self,
                                   uint8_t *buf, size_t len,
                                   size_t *bytes_read)
{
    thrift_framed_transport_t *ft = (thrift_framed_transport_t *)self;

    if (buf == NULL && len > 0)
        return THRIFT_STATUS_INVAL;
    if (len == 0) {
        *bytes_read = 0;
        return THRIFT_STATUS_OK;
    }

    /* Read 4-byte length prefix */
    uint8_t size_buf[4];
    size_t size_read = 0;
    thrift_status_t st = thrift_transport_read_all(ft->underlying,
                                                   size_buf, 4,
                                                   &size_read);
    if (st != THRIFT_STATUS_OK)
        return st;
    if (size_read < 4)
        return THRIFT_STATUS_EOF;

    int32_t frame_size = (int32_t)(
        ((int32_t)size_buf[0] << SHIFT_24) |
        ((int32_t)size_buf[1] << SHIFT_16) |
        ((int32_t)size_buf[2] << SHIFT_8) |
        ((int32_t)size_buf[3]));

    if (frame_size < 0 || (size_t)frame_size > len)
        return THRIFT_STATUS_INVAL;

    /* Read frame data */
    size_t n = 0;
    st = thrift_transport_read_all(ft->underlying, buf,
                                   (size_t)frame_size, &n);
    if (st != THRIFT_STATUS_OK)
        return st;

    *bytes_read = n;
    return THRIFT_STATUS_OK;
}

static thrift_status_t framed_write(void *self,
                                    const uint8_t *buf, size_t len,
                                    size_t *bytes_written)
{
    thrift_framed_transport_t *ft = (thrift_framed_transport_t *)self;

    if (buf == NULL && len > 0)
        return THRIFT_STATUS_INVAL;

    if (len == 0) {
        *bytes_written = 0;
        return THRIFT_STATUS_OK;
    }

    /* Write length prefix as big-endian int32 */
    uint8_t header[4];
    int32_t frame_size = (int32_t)len;
    header[0] = (uint8_t)((frame_size >> SHIFT_24) & BYTE_MASK);
    header[1] = (uint8_t)((frame_size >> SHIFT_16) & BYTE_MASK);
    header[2] = (uint8_t)((frame_size >> SHIFT_8) & BYTE_MASK);
    header[3] = (uint8_t)((frame_size)              & BYTE_MASK);

    size_t header_written = 0;
    thrift_status_t st = thrift_transport_write(ft->underlying,
                                                header, 4,
                                                &header_written);
    if (st != THRIFT_STATUS_OK)
        return st;

    /* Write frame data */
    size_t data_written = 0;
    st = thrift_transport_write(ft->underlying, buf, len,
                                &data_written);
    if (st != THRIFT_STATUS_OK)
        return st;

    *bytes_written = data_written;
    return THRIFT_STATUS_OK;
}

static thrift_status_t framed_flush(void *self)
{
    (void)self;
    return THRIFT_STATUS_OK;
}

static void framed_free(void *self)
{
    thrift_framed_transport_t *ft = (thrift_framed_transport_t *)self;
    free(ft->write_buffer);
    thrift_transport_free(ft->underlying);
    free(ft);
}

/* ------------------------------------------------------------------ */
/* Public API                                                          */
/* ------------------------------------------------------------------ */

thrift_status_t thrift_framed_transport_new(
    thrift_transport_t *inner, thrift_transport_t **out)
{
    if (inner == NULL || out == NULL)
        return THRIFT_STATUS_INVAL;

    thrift_framed_transport_t *ft = calloc(1, sizeof(*ft));
    if (ft == NULL)
        return THRIFT_STATUS_NOMEM;

    ft->vtable       = &framed_vtable;
    ft->underlying   = inner;
    ft->write_buffer = NULL;
    ft->write_size   = 0;
    ft->write_buf_size = 0;

    *out = (thrift_transport_t *)ft;
    return THRIFT_STATUS_OK;
}

void thrift_framed_transport_free(thrift_transport_t *t)
{
    thrift_transport_free(t);
}
