/* SPDX-License-Identifier: Apache-2.0 */
#include <thrift/c11/server/thrift_simple_server.h>
#include "../thrift_log_internal.h"

/* Sits directly on the socket transport and reads the first byte of every
 * request on its own, so a peer that closes between requests (end of stream
 * before any byte) can be told apart from one that closes inside a request or
 * frame header, which the layers above also report as THRIFT_EOF. */
struct message_boundary {
    struct thrift_transport inner;
    bool started;
    bool clean_end;
};

static enum thrift_status boundary_read(void *context, void *data, size_t size)
{
    struct message_boundary *boundary = context;
    enum thrift_status status;
    if (!size)
        return THRIFT_OK;
    if (!boundary->started) {
        status = boundary->inner.read(boundary->inner.context, data, 1);
        if (status != THRIFT_OK) {
            boundary->clean_end = status == THRIFT_EOF;
            return status;
        }
        boundary->started = true;
        data = (uint8_t *)data + 1;
        if (!--size)
            return THRIFT_OK;
    }
    return boundary->inner.read(boundary->inner.context, data, size);
}

static enum thrift_status boundary_write(void *context, const void *data, size_t size)
{
    struct message_boundary *boundary = context;
    return boundary->inner.write(boundary->inner.context, data, size);
}

static enum thrift_status boundary_flush(void *context)
{
    struct message_boundary *boundary = context;
    return boundary->inner.flush ? boundary->inner.flush(boundary->inner.context) : THRIFT_OK;
}

static bool valid_arguments(enum thrift_status (*process)(struct thrift_protocol *, void *),
    void *handler, uint32_t timeout_ms, enum thrift_protocol_kind kind, size_t max_frame_size)
{
    return process && handler && timeout_ms && (kind == THRIFT_BINARY || kind == THRIFT_COMPACT) &&
        max_frame_size <= THRIFT_FRAMED_MAX_FRAME_SIZE;
}

static enum thrift_status serve_connection_impl(
    struct thrift_socket *client,
    enum thrift_status (*process)(struct thrift_protocol *, void *),
    void *handler, size_t request_count, uint32_t timeout_ms,
    enum thrift_protocol_kind kind, size_t max_frame_size)
{
    struct message_boundary boundary = {{0}, false, false};
    struct thrift_framed *framed = NULL;
    struct thrift_transport transport = {0};
    struct thrift_protocol protocol;
    enum thrift_status status;
    size_t i;
    if (!client || !valid_arguments(process, handler, timeout_ms, kind, max_frame_size))
        return THRIFT_INVALID;
    status = thrift_socket_timeout(client, timeout_ms);
    if (status == THRIFT_OK)
        status = thrift_socket_transport(client, &transport);
    if (status == THRIFT_OK && !request_count) {
        boundary.inner = transport;
        transport.context = &boundary;
        transport.read = boundary_read;
        transport.write = boundary_write;
        transport.flush = boundary_flush;
    }
    if (status == THRIFT_OK && max_frame_size)
        status = thrift_framed_create(transport, max_frame_size, &framed, &transport);
    if (status == THRIFT_OK)
        status = thrift_protocol_init_kind(&protocol, transport, kind);
    for (i = 0; status == THRIFT_OK && (!request_count || i < request_count); ++i) {
        boundary.started = false;
        status = process(&protocol, handler);
        /* Oneway requests are not followed by a flush that would catch this. */
        if (status == THRIFT_OK && thrift_framed_unread(framed))
            status = THRIFT_PROTOCOL;
        if (!request_count && status == THRIFT_EOF && boundary.clean_end) {
            status = THRIFT_OK; /* Peer closed between requests. */
            break;
        }
    }
    thrift_framed_destroy(framed);
    return status;
}

enum thrift_status thrift_server_serve_connection(
    struct thrift_socket *client,
    enum thrift_status (*process)(struct thrift_protocol *, void *),
    void *handler, size_t request_count, uint32_t timeout_ms,
    enum thrift_protocol_kind kind, size_t max_frame_size)
{
    struct thrift_log_scope scope = thrift_log_begin(THRIFT_LOG_INFO, "server.serve_connection", request_count);
    enum thrift_status status = serve_connection_impl(client, process, handler, request_count,
                                                      timeout_ms, kind, max_frame_size);
    thrift_log_end(scope, status);
    return status;
}

/* max_frame_size zero serves the raw socket stream; otherwise requests and
 * replies use the framed wrapper. */
static enum thrift_status serve_impl(
    struct thrift_socket *listener,
    enum thrift_status (*process)(struct thrift_protocol *, void *),
    void *handler, size_t request_count, uint32_t timeout_ms,
    enum thrift_protocol_kind kind, size_t max_frame_size)
{
    struct thrift_socket *client = NULL;
    enum thrift_status status, close_status;
    if (!listener || !valid_arguments(process, handler, timeout_ms, kind, max_frame_size))
        return THRIFT_INVALID;
    status = thrift_socket_accept(listener, &client);
    if (status != THRIFT_OK)
        return status;
    status = serve_connection_impl(client, process, handler, request_count, timeout_ms, kind, max_frame_size);
    close_status = thrift_socket_close(client);
    return status == THRIFT_OK ? close_status : status;
}

enum thrift_status thrift_server_serve_kind(
    struct thrift_socket *listener,
    enum thrift_status (*process)(struct thrift_protocol *, void *),
    void *handler, size_t request_count, uint32_t timeout_ms,
    enum thrift_protocol_kind kind)
{
    struct thrift_log_scope scope = thrift_log_begin(THRIFT_LOG_INFO, "tcp.server.serve", request_count);
    enum thrift_status status = serve_impl(listener, process, handler, request_count, timeout_ms, kind, 0);
    thrift_log_end(scope, status);
    return status;
}

enum thrift_status thrift_server_serve_framed(
    struct thrift_socket *listener,
    enum thrift_status (*process)(struct thrift_protocol *, void *),
    void *handler, size_t request_count, uint32_t timeout_ms,
    enum thrift_protocol_kind kind, size_t max_frame_size)
{
    struct thrift_log_scope scope = thrift_log_begin(THRIFT_LOG_INFO, "tcp.server.serve_framed", request_count);
    enum thrift_status status = max_frame_size ?
        serve_impl(listener, process, handler, request_count, timeout_ms, kind, max_frame_size) :
        THRIFT_INVALID;
    thrift_log_end(scope, status);
    return status;
}

enum thrift_status thrift_server_serve(
    struct thrift_socket *listener,
    enum thrift_status (*process)(struct thrift_protocol *, void *),
    void *handler, size_t request_count, uint32_t timeout_ms)
{
    return thrift_server_serve_kind(listener, process, handler, request_count, timeout_ms,
                                       THRIFT_BINARY);
}
