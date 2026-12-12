/* SPDX-License-Identifier: Apache-2.0 */
/**
 * @file
 * @brief Simple server public API.
 * @details See thrift.h for the shared ownership and synchronization contract.
 */
#ifndef THRIFT_SIMPLE_SERVER_H
#define THRIFT_SIMPLE_SERVER_H
#include <thrift/c11/processor/thrift_processor.h>
#include <thrift/c11/transport/thrift_framed_transport.h>
#include <thrift/c11/transport/thrift_socket.h>

/**
 * @brief Accept one connection, process requests and close it.
 *
 * Uses versioned Binary. Accept itself blocks. Processing stops at the first error.
 * The accepted socket is closed on all paths; listener and handler stay borrowed.
 * The processor must not retain the temporary protocol or accepted connection.
 * @note Thread safety: synchronize access to shared mutable objects; independent objects may be used concurrently.
 *
 * @param[in,out] listener Borrowed live listening socket.
 * @param[in] process Non-NULL synchronous processor callback.
 * @param[in,out] handler Borrowed non-NULL callback context.
 * @param[in] request_count Number of requests to process on one connection; 0 serves until the
 *            client closes between requests (see thrift_server_serve_connection()).
 * @param[in] timeout_ms Positive timeout for each blocking read/write, in milliseconds.
 * @return THRIFT_OK if all requests and close succeed; otherwise the first setup/processing error, or the close error.
 */
enum thrift_status thrift_server_serve(
    struct thrift_socket *listener,
    enum thrift_status (*process)(struct thrift_protocol *, void *),
    void *handler, size_t request_count, uint32_t timeout_ms);

/**
 * @brief Accept one connection, process requests and close it.
 *
 * Uses the specified protocol. Accept itself blocks. Processing stops at the first error.
 * The accepted socket is closed on all paths; listener and handler stay borrowed.
 * The processor must not retain the temporary protocol or accepted connection.
 * @note Thread safety: synchronize access to shared mutable objects; independent objects may be used concurrently.
 *
 * @param[in,out] listener Borrowed live listening socket.
 * @param[in] process Non-NULL synchronous processor callback.
 * @param[in,out] handler Borrowed non-NULL callback context.
 * @param[in] request_count Number of requests to process on one connection; 0 serves until the
 *            client closes between requests (see thrift_server_serve_connection()).
 * @param[in] timeout_ms Positive timeout for each blocking read/write, in milliseconds.
 * @param[in] kind THRIFT_BINARY or THRIFT_COMPACT.
 * @return THRIFT_OK if all requests and close succeed; otherwise the first setup/processing error, or the close error.
 */
enum thrift_status thrift_server_serve_kind(
    struct thrift_socket *listener,
    enum thrift_status (*process)(struct thrift_protocol *, void *),
    void *handler, size_t request_count, uint32_t timeout_ms,
    enum thrift_protocol_kind kind);

/**
 * @brief Accept one connection, process framed requests and close it.
 *
 * Like thrift_server_serve_kind(), but wraps the accepted connection in
 * thrift_framed_create() (TFramedTransport wire format), so clients using framed
 * transports in other Thrift languages can connect. Each reply is sent as one
 * frame. Accept itself blocks. Processing stops at the first error. The accepted
 * socket and frame buffers are released on all paths; listener and handler stay
 * borrowed. The processor must not retain the temporary protocol or connection.
 * @note Thread safety: synchronize access to shared mutable objects; independent objects may be used concurrently.
 *
 * @param[in,out] listener Borrowed live listening socket.
 * @param[in] process Non-NULL synchronous processor callback.
 * @param[in,out] handler Borrowed non-NULL callback context.
 * @param[in] request_count Number of requests to process on one connection; 0 serves until the
 *            client closes between requests (see thrift_server_serve_connection()).
 * @param[in] timeout_ms Positive timeout for each blocking read/write, in milliseconds.
 * @param[in] kind THRIFT_BINARY or THRIFT_COMPACT.
 * @param[in] max_frame_size Positive frame payload bound, at most THRIFT_FRAMED_MAX_FRAME_SIZE.
 * @return THRIFT_OK if all requests and close succeed; otherwise the first setup/processing error, or the close error.
 */
enum thrift_status thrift_server_serve_framed(
    struct thrift_socket *listener,
    enum thrift_status (*process)(struct thrift_protocol *, void *),
    void *handler, size_t request_count, uint32_t timeout_ms,
    enum thrift_protocol_kind kind, size_t max_frame_size);

/**
 * @brief Process requests on an already accepted connection.
 *
 * Building block for daemons that run their own accept loop, for example to
 * check a shutdown flag after THRIFT_INTERRUPTED or THRIFT_TIMEOUT, to continue
 * after THRIFT_PERMISSION_DENIED, or to inspect peer credentials first:
 * @code
 * while (!stop_requested) {
 *     status = thrift_socket_accept(listener, &client);
 *     if (status != THRIFT_OK)
 *         continue; // interrupted, timed out or rejected peer: listener still usable
 *     status = thrift_server_serve_connection(client, process, handler, 0,
 *                                             timeout_ms, THRIFT_COMPACT, max_frame_size);
 *     thrift_socket_close(client);
 * }
 * @endcode
 * With request_count 0 the connection is served until the client closes it at a
 * message boundary, which returns THRIFT_OK; a close inside a request or frame
 * still returns THRIFT_EOF. An idle client is dropped after timeout_ms with
 * THRIFT_TIMEOUT, because the timeout also bounds the wait for the next request.
 * Processing stops at the first error. The socket stays owned by the caller and
 * is never closed here; frame buffers are released on all paths.
 * @note Thread safety: synchronize access to shared mutable objects; independent objects may be used concurrently.
 *
 * @param[in,out] client Borrowed live connected socket, typically from thrift_socket_accept().
 * @param[in] process Non-NULL synchronous processor callback.
 * @param[in,out] handler Borrowed non-NULL callback context.
 * @param[in] request_count Number of requests to process; 0 serves until the client closes.
 * @param[in] timeout_ms Positive timeout for each blocking read/write, in milliseconds.
 * @param[in] kind THRIFT_BINARY or THRIFT_COMPACT.
 * @param[in] max_frame_size 0 for an unframed stream, otherwise the frame payload bound
 *            (at most THRIFT_FRAMED_MAX_FRAME_SIZE) for TFramedTransport peers.
 * @return THRIFT_OK when all requests succeed or the client closed cleanly; otherwise the first error.
 */
enum thrift_status thrift_server_serve_connection(
    struct thrift_socket *client,
    enum thrift_status (*process)(struct thrift_protocol *, void *),
    void *handler, size_t request_count, uint32_t timeout_ms,
    enum thrift_protocol_kind kind, size_t max_frame_size);
#endif
