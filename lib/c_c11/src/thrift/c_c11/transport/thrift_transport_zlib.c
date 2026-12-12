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

#include "thrift/c_c11/transport/thrift_transport_zlib.h"

#include <zlib.h>

#include <stdlib.h>
#include <string.h>
#include <stdio.h>

/* ------------------------------------------------------------------ */
/* Forward declarations                                                */
/* ------------------------------------------------------------------ */

static int zlib_open(void *self);
static int zlib_close(void *self);
static int zlib_read(void *self, uint8_t *buf, size_t len, size_t *nread);
static int zlib_write(void *self, const uint8_t *buf, size_t len,
                      size_t *written);
static int zlib_flush(void *self);
static void zlib_free(void *self);

static const struct thrift_transport_vtable zlib_vtable = {
    .open    = zlib_open,
    .close   = zlib_close,
    .read    = zlib_read,
    .write   = zlib_write,
    .flush   = zlib_flush,
    .free    = zlib_free,
};

/* ------------------------------------------------------------------ */
/* Internal helpers                                                    */
/* ------------------------------------------------------------------ */

/* Read compressed data from underlying and inflate it into urbuf.
 * Returns: bytes added to urbuf, 0 if stream ended, -1 on error */
static int zlib_read_from_zlib(thrift_transport_zlib_t *t)
{
    thrift_status_t st;
    size_t n;

    /* If we already got Z_STREAM_END, don't try again */
    if (t->input_ended)
        return 0;

    /* Read one byte from underlying to get compressed data */
    st = thrift_transport_read(t->underlying, t->crbuf, 1, &n);
    if (st != THRIFT_STATUS_OK || n == 0) {
        /* No data available — could be EOF or blocking */
        return 0;
    }

    t->rstream->next_in = t->crbuf;
    t->rstream->avail_in = (uLong)n;

    /* Reset output to start of urbuf */
    t->rstream->next_out = t->urbuf;
    t->rstream->avail_out = t->urbuf_size;
    t->urpos = 0;

    int zlib_ret = inflate(t->rstream, Z_SYNC_FLUSH);
    if (zlib_ret == Z_STREAM_END) {
        t->input_ended = 1;
        inflateEnd(t->rstream);
        return 0;
    }
    if (zlib_ret != Z_OK) {
        return -1;
    }

    return (int)(t->urbuf_size - t->rstream->avail_out);
}

/* Flush data through zlib compression to underlying transport.
 * flush_mode: Z_NO_FLUSH, Z_SYNC_FLUSH, Z_FULL_FLUSH, Z_FINISH */
static int zlib_flush_to_transport(thrift_transport_zlib_t *t, int flush_mode,
                                    int *finished)
{
    thrift_status_t st;
    size_t n;

    /* Send any pending uncompressed data to zlib first */
    if (t->uwpos > 0) {
        t->wstream->next_in = t->uwbuf;
        t->wstream->avail_in = (uLong)t->uwpos;
        t->uwpos = 0;
    }

    do {
        /* If compressed buffer is full, flush to underlying transport */
        if (t->wstream->avail_out == 0) {
            n = 0;
            st = thrift_transport_write(t->underlying,
                                        t->cwbuf,
                                        t->cwbuf_size - t->wstream->avail_out,
                                        &n);
            if (st != THRIFT_STATUS_OK)
                return -1;
            t->wstream->next_out = t->cwbuf;
            t->wstream->avail_out = t->cwbuf_size;
        }

        int zlib_ret = deflate(t->wstream, flush_mode);
        if (zlib_ret != Z_OK) {
            if (flush_mode == Z_FINISH && zlib_ret == Z_STREAM_END) {
                t->output_finished = 1;
                deflateEnd(t->wstream);
                if (finished)
                    *finished = 1;
                break;
            }
            return -1;
        }
    } while (flush_mode != Z_NO_FLUSH &&
             (flush_mode != Z_BLOCK || t->wstream->avail_in > 0));

    return 0;
}

/* ------------------------------------------------------------------ */
/* VTable implementations                                              */
/* ------------------------------------------------------------------ */

static int zlib_open(void *self)
{
    thrift_transport_zlib_t *t = (thrift_transport_zlib_t *)self;
    return thrift_transport_open(t->underlying);
}

static int zlib_close(void *self)
{
    thrift_transport_zlib_t *t = (thrift_transport_zlib_t *)self;
    return thrift_transport_close(t->underlying);
}

static int zlib_read(void *self, uint8_t *buf, size_t len, size_t *nread)
{
    thrift_transport_zlib_t *t = (thrift_transport_zlib_t *)self;
    size_t total = 0;
    size_t need;
    size_t give;

    while (total < len) {
        need = len - total;

        /* How much uncompressed data do we have available? */
        size_t avail = (t->urbuf_size - t->rstream->avail_out) - t->urpos;
        give = avail < need ? avail : need;

        if (give > 0) {
            memcpy(buf + total, t->urbuf + t->urpos, give);
            total += give;
            t->urpos += give;
        }

        /* If satisfied, we're done */
        if (total >= len)
            break;

        /* If we need more data but underlying has compressed data,
         * return what we have now (can't block) */
        if (need > 0 && t->rstream->avail_in == 0 && t->urpos >=
            (t->urbuf_size - t->rstream->avail_out)) {
            break;
        }

        /* Need more data from underlying — refill urbuf */
        if (t->input_ended)
            break;

        /* Reset urbuf position */
        t->urpos = 0;

        if (zlib_read_from_zlib(t) <= 0) {
            break;
        }
    }

    *nread = total;
    return (int)total;
}

static int zlib_write(void *self, const uint8_t *buf, size_t len,
                      size_t *written)
{
    thrift_transport_zlib_t *t = (thrift_transport_zlib_t *)self;
    size_t total = 0;

    if (t->output_finished)
        return -1;

    while (total < len) {
        size_t remaining = len - total;

        if (remaining > THRIFT_ZLIB_MIN_DEFLATE_SIZE) {
            /* Large write: flush buffer then send directly */
            if (t->uwpos > 0) {
                if (zlib_flush_to_transport(t, Z_NO_FLUSH, NULL) < 0)
                    return -1;
            }
            t->wstream->next_in = (unsigned char *)(buf + total);
            t->wstream->avail_in = (uLong)remaining;
            if (zlib_flush_to_transport(t, Z_NO_FLUSH, NULL) < 0)
                return -1;
            total += remaining;
        } else if (remaining > 0) {
            /* Small write: buffer it */
            if ((t->uwbuf_size - t->uwpos) < remaining) {
                if (zlib_flush_to_transport(t, Z_NO_FLUSH, NULL) < 0)
                    return -1;
            }
            memcpy(t->uwbuf + t->uwpos, buf + total, remaining);
            t->uwpos += remaining;
            total += remaining;
        }
    }

    *written = total;
    return (int)total;
}

static int zlib_flush(void *self)
{
    thrift_transport_zlib_t *t = (thrift_transport_zlib_t *)self;
    size_t n;
    thrift_status_t st;

    if (t->output_finished)
        return -1;

    /* Flush any pending data through zlib */
    if (zlib_flush_to_transport(t, Z_FULL_FLUSH, NULL) < 0)
        return -1;

    /* Flush remaining compressed data to underlying */
    if (t->wstream->avail_out < 6) {
        n = 0;
        st = thrift_transport_write(t->underlying, t->cwbuf,
                                    t->cwbuf_size - t->wstream->avail_out, &n);
        if (st != THRIFT_STATUS_OK)
            return -1;
        t->wstream->next_out = t->cwbuf;
        t->wstream->avail_out = t->cwbuf_size;
    }

    /* Flush the underlying transport */
    return thrift_transport_flush(t->underlying);
}

static void zlib_free(void *self)
{
    thrift_transport_zlib_t *t = (thrift_transport_zlib_t *)self;
    inflateEnd(t->rstream);
    deflateEnd(t->wstream);
    free(t->urbuf);
    free(t->crbuf);
    free(t->uwbuf);
    free(t->cwbuf);
    free(t->rstream);
    free(t->wstream);
    free(t);
}

/* ------------------------------------------------------------------ */
/* Public API                                                          */
/* ------------------------------------------------------------------ */

thrift_status_t thrift_transport_zlib_new(
    thrift_transport_t *underlying,
    int comp_level,
    thrift_transport_t **out)
{
    if (underlying == NULL || out == NULL)
        return THRIFT_STATUS_INVAL;

    if (comp_level < Z_NO_COMPRESSION || comp_level > Z_BEST_COMPRESSION)
        comp_level = Z_DEFAULT_COMPRESSION;

    thrift_transport_zlib_t *t = calloc(1, sizeof(*t));
    if (t == NULL)
        return THRIFT_STATUS_NOMEM;

    t->vtable        = &zlib_vtable;
    t->underlying    = underlying;
    t->urbuf_size    = THRIFT_ZLIB_DEFAULT_URBUF_SIZE;
    t->crbuf_size    = THRIFT_ZLIB_DEFAULT_CRBUF_SIZE;
    t->uwbuf_size    = THRIFT_ZLIB_DEFAULT_UWBUF_SIZE;
    t->cwbuf_size    = THRIFT_ZLIB_DEFAULT_CWBUF_SIZE;
    t->comp_level    = comp_level;

    /* Allocate buffers */
    t->urbuf = malloc(t->urbuf_size);
    t->crbuf = malloc(t->crbuf_size);
    t->uwbuf = malloc(t->uwbuf_size);
    t->cwbuf = malloc(t->cwbuf_size);
    t->rstream = malloc(sizeof(zlib_stream_t));
    t->wstream = malloc(sizeof(zlib_stream_t));

    if (!t->urbuf || !t->crbuf || !t->uwbuf || !t->cwbuf ||
        !t->rstream || !t->wstream) {
        free(t->urbuf);
        free(t->crbuf);
        free(t->uwbuf);
        free(t->cwbuf);
        free(t->rstream);
        free(t->wstream);
        free(t);
        return THRIFT_STATUS_NOMEM;
    }

    /* Initialize zlib streams */
    memset(t->rstream, 0, sizeof(zlib_stream_t));
    t->rstream->zalloc = Z_NULL;
    t->rstream->zfree = Z_NULL;
    t->rstream->opaque = Z_NULL;
    t->rstream->next_in = t->crbuf;
    t->rstream->avail_in = 0;
    t->rstream->next_out = t->urbuf;
    t->rstream->avail_out = t->urbuf_size;

    int r = inflateInit(t->rstream);
    if (r != Z_OK) {
        free(t->urbuf);
        free(t->crbuf);
        free(t->uwbuf);
        free(t->cwbuf);
        free(t->rstream);
        free(t->wstream);
        free(t);
        return THRIFT_STATUS_INTERNAL;
    }

    memset(t->wstream, 0, sizeof(zlib_stream_t));
    t->wstream->zalloc = Z_NULL;
    t->wstream->zfree = Z_NULL;
    t->wstream->opaque = Z_NULL;
    t->wstream->next_in = t->uwbuf;
    t->wstream->avail_in = 0;
    t->wstream->next_out = t->cwbuf;
    t->wstream->avail_out = t->cwbuf_size;

    int w = deflateInit(t->wstream, comp_level);
    if (w != Z_OK) {
        inflateEnd(t->rstream);
        free(t->urbuf);
        free(t->crbuf);
        free(t->uwbuf);
        free(t->cwbuf);
        free(t->rstream);
        free(t->wstream);
        free(t);
        return THRIFT_STATUS_INTERNAL;
    }

    *out = (thrift_transport_t *)t;
    return THRIFT_STATUS_OK;
}

void thrift_transport_zlib_free(thrift_transport_t *t)
{
    if (t == NULL)
        return;
    thrift_transport_zlib_free(t);
}
