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

#ifndef THRIFT_TRANSPORT_ZLIB_H
#define THRIFT_TRANSPORT_ZLIB_H

#include <stddef.h>
#include <stdint.h>

#include "thrift/c_c11/thrift.h"
#include "thrift/c_c11/transport/thrift_transport.h"

/*
 * Zlib Transport — wraps another transport with zlib deflate/inflate.
 *
 * This is a decorator transport. Data written is compressed before
 * being sent to the underlying transport; data read is decompressed
 * from the underlying transport.
 *
 * Requires libz. Link with -lz.
 *
 * Usage:
 *   thrift_transport_t *inner = ...;
 *   thrift_transport_t *zlib;
 *   thrift_transport_zlib_new(inner, Z_DEFAULT_COMPRESSION, &zlib);
 */

#define THRIFT_ZLIB_DEFAULT_URBUF_SIZE  1024  /* uncompressed read buf */
#define THRIFT_ZLIB_DEFAULT_CRBUF_SIZE  1024  /* compressed read buf     */
#define THRIFT_ZLIB_DEFAULT_UWBUF_SIZE  128   /* uncompressed write buf  */
#define THRIFT_ZLIB_DEFAULT_CWBUF_SIZE  1024  /* compressed write buf    */
#define THRIFT_ZLIB_MIN_DEFLATE_SIZE   32     /* direct deflate threshold*/

typedef struct thrift_transport_zlib thrift_transport_zlib_t;

/* Opaque zlib handle — we use void* to avoid requiring zlib.h in the header */
typedef struct z_stream_s zlib_stream_t;

struct thrift_transport_zlib {
    const struct thrift_transport_vtable *vtable;
    thrift_transport_t *underlying;

    /* Read side state */
    uint8_t *urbuf;  /* uncompressed read buffer */
    uint8_t *crbuf;  /* compressed read buffer   */
    size_t urbuf_size;
    size_t crbuf_size;
    size_t urpos;    /* current position in urbuf */
    int input_ended; /* 1 if zlib reported Z_STREAM_END */
    zlib_stream_t *rstream;

    /* Write side state */
    uint8_t *uwbuf;  /* uncompressed write buffer */
    uint8_t *cwbuf;  /* compressed write buffer   */
    size_t uwbuf_size;
    size_t cwbuf_size;
    size_t uwpos;    /* current position in uwbuf */
    int output_finished;
    zlib_stream_t *wstream;

    /* Config */
    int comp_level;  /* zlib compression level */
};

thrift_status_t thrift_transport_zlib_new(
    thrift_transport_t *underlying,
    int comp_level,
    thrift_transport_t **out);

void thrift_transport_zlib_free(thrift_transport_t *t);

#endif /* THRIFT_TRANSPORT_ZLIB_H */
