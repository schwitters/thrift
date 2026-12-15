/* SPDX-License-Identifier: Apache-2.0 */
#include <thrift/c11/transport/thrift_framed_transport.h>
#include <thrift/c11/thrift_alloc.h>
#include "../thrift_log_internal.h"
#include "thrift_buffer_internal.h"
#include <stdlib.h>

enum { FRAMED_HEADER_SIZE = 4, FRAMED_BYTE_BITS = 8, FRAMED_EMPTY_FRAME_LIMIT = 64 };
_Static_assert(THRIFT_FRAMED_DEFAULT_MAX_FRAME_SIZE <= THRIFT_FRAMED_MAX_FRAME_SIZE,
               "default frame bound must be representable on the wire");

/* The output buffer reserves FRAMED_HEADER_SIZE bytes in front of the payload
 * as soon as the first payload byte is written, so a flush emits header and
 * payload with one underlying write. */
struct thrift_framed {
    struct thrift_transport underlying;
    struct thrift_buffer input, output;
    size_t max_frame_size;
    enum thrift_status error;
};

static void encode_length(uint8_t *header, uint32_t length)
{
    size_t index;
    for (index = 0; index < FRAMED_HEADER_SIZE; ++index)
        header[FRAMED_HEADER_SIZE - index - 1] = (uint8_t)(length >> (index * FRAMED_BYTE_BITS));
}

static uint32_t decode_length(const uint8_t *header)
{
    uint32_t length = 0;
    size_t index;
    for (index = 0; index < FRAMED_HEADER_SIZE; ++index)
        length = (length << FRAMED_BYTE_BITS) | header[index];
    return length;
}

/* Read the next frame header and payload; leaves an empty input on empty frames. */
static enum thrift_status frame_read_impl(struct thrift_framed *framed)
{
    uint8_t header[FRAMED_HEADER_SIZE];
    enum thrift_status status;
    uint32_t length;
    framed->input.size = framed->input.position = 0;
    status = framed->underlying.read(framed->underlying.context, header, sizeof(header));
    if (status != THRIFT_OK)
        return status;
    length = decode_length(header);
    if (length > THRIFT_FRAMED_MAX_FRAME_SIZE)
        return THRIFT_PROTOCOL; /* Negative as a signed 32-bit wire length. */
    if (length > framed->max_frame_size)
        return THRIFT_LIMIT;
    if (!length)
        return THRIFT_OK;
    if (length > framed->input.capacity) {
        uint8_t *next = thrift_mem_realloc(framed->input.data, length);
        if (!next)
            return THRIFT_NOMEM;
        framed->input.data = next;
        framed->input.capacity = length;
    }
    status = framed->underlying.read(framed->underlying.context, framed->input.data, length);
    if (status != THRIFT_OK)
        return status;
    framed->input.size = length;
    return THRIFT_OK;
}

static enum thrift_status frame_read(struct thrift_framed *framed)
{
    struct thrift_log_scope scope = thrift_log_begin(THRIFT_LOG_DEBUG, "framed.read_frame", framed->max_frame_size);
    enum thrift_status status = frame_read_impl(framed);
    thrift_log_end(scope, status);
    return status;
}

static enum thrift_status framed_read(void *context, void *data, size_t size)
{
    struct thrift_framed *framed = context;
    uint8_t *next = data;
    unsigned empty_frames = 0;
    if (!framed || (!data && size))
        return THRIFT_INVALID;
    if (framed->error != THRIFT_OK)
        return framed->error;
    while (size) {
        size_t count = framed->input.size - framed->input.position;
        if (!count) {
            framed->error = frame_read(framed);
            if (framed->error != THRIFT_OK)
                return framed->error;
            /* Bound work even when a peer supplies endless empty frames. */
            if (!framed->input.size && ++empty_frames > FRAMED_EMPTY_FRAME_LIMIT)
                return framed->error = THRIFT_LIMIT;
            continue;
        }
        if (count > size)
            count = size;
        framed->error = thrift_buffer_read(&framed->input, next, count);
        if (framed->error != THRIFT_OK)
            return framed->error;
        next += count;
        size -= count;
    }
    return THRIFT_OK;
}

static enum thrift_status framed_write(void *context, const void *data, size_t size)
{
    static const uint8_t placeholder[FRAMED_HEADER_SIZE] = {0};
    struct thrift_framed *framed = context;
    if (!framed || (!data && size))
        return THRIFT_INVALID;
    if (framed->error != THRIFT_OK)
        return framed->error;
    if (!size)
        return THRIFT_OK;
    if (!framed->output.size)
        framed->error = thrift_buffer_append(&framed->output, placeholder, sizeof(placeholder));
    if (framed->error == THRIFT_OK)
        framed->error = thrift_buffer_append(&framed->output, data, size);
    return framed->error;
}

static enum thrift_status framed_flush_impl(struct thrift_framed *framed)
{
    if (framed->error != THRIFT_OK)
        return framed->error;
    /* One message per frame: unread input at a message end is trailing data. */
    if (framed->input.position != framed->input.size)
        return framed->error = THRIFT_PROTOCOL;
    if (framed->output.size) {
        /* write() only creates output together with the header and a nonempty
         * payload, and the buffer limit bounds the payload to max_frame_size. */
        size_t payload = framed->output.size - FRAMED_HEADER_SIZE;
        encode_length(framed->output.data, (uint32_t)payload);
        framed->error = framed->underlying.write(framed->underlying.context,
                                                 framed->output.data, framed->output.size);
        if (framed->error != THRIFT_OK)
            return framed->error;
        framed->output.size = 0;
    }
    if (framed->underlying.flush)
        framed->error = framed->underlying.flush(framed->underlying.context);
    return framed->error;
}

static enum thrift_status framed_flush(void *context)
{
    struct thrift_framed *framed = context;
    struct thrift_log_scope scope = thrift_log_begin(THRIFT_LOG_DEBUG, "framed.flush",
        framed && framed->output.size ? framed->output.size - FRAMED_HEADER_SIZE : 0);
    enum thrift_status status = framed ? framed_flush_impl(framed) : THRIFT_INVALID;
    thrift_log_end(scope, status);
    return status;
}

static enum thrift_status thrift_framed_create_impl(struct thrift_transport underlying,
    size_t max_frame_size, struct thrift_framed **result,
    struct thrift_transport *transport)
{
    struct thrift_framed *framed;
    if (!result || !transport)
        return THRIFT_INVALID;
    *result = NULL;
    if (!underlying.read || !underlying.write || !max_frame_size ||
        max_frame_size > THRIFT_FRAMED_MAX_FRAME_SIZE)
        return THRIFT_INVALID;
    framed = thrift_mem_calloc(1, sizeof(*framed));
    if (!framed)
        return THRIFT_NOMEM;
    framed->underlying = underlying;
    framed->max_frame_size = max_frame_size;
    framed->input.limit = max_frame_size;
    framed->output.limit = max_frame_size + FRAMED_HEADER_SIZE;
    transport->context = framed;
    transport->read = framed_read;
    transport->write = framed_write;
    transport->flush = framed_flush;
    *result = framed;
    return THRIFT_OK;
}

enum thrift_status thrift_framed_create(struct thrift_transport underlying,
    size_t max_frame_size, struct thrift_framed **result,
    struct thrift_transport *transport)
{
    struct thrift_log_scope scope = thrift_log_begin(THRIFT_LOG_DEBUG, "framed.create", max_frame_size);
    enum thrift_status status = thrift_framed_create_impl(underlying, max_frame_size, result, transport);
    thrift_log_end(scope, status);
    return status;
}

size_t thrift_framed_unread(const struct thrift_framed *framed)
{
    return framed ? framed->input.size - framed->input.position : 0;
}

void thrift_framed_destroy(struct thrift_framed *framed)
{
    struct thrift_log_scope scope = thrift_log_begin(THRIFT_LOG_DEBUG, "framed.destroy", 0);
    if (framed) {
        thrift_buffer_clear(&framed->input);
        thrift_buffer_clear(&framed->output);
        thrift_mem_free(framed);
    }
    thrift_log_end(scope, THRIFT_OK);
}
