/* SPDX-License-Identifier: Apache-2.0 */
/**
 * @file
 * @brief Framed transport public API.
 * @details See thrift.h for the shared ownership and synchronization contract.
 */
#ifndef THRIFT_FRAMED_TRANSPORT_H
#define THRIFT_FRAMED_TRANSPORT_H
#include <thrift/c11/transport/thrift_transport.h>

/** @brief Framing constants. */
enum {
    /** @brief Largest payload the wire format can describe (signed 32-bit length). */
    THRIFT_FRAMED_MAX_FRAME_SIZE = 0x7fffffff,
    /** @brief Default payload bound, matching the C++ TFramedTransport default (256 MiB). */
    THRIFT_FRAMED_DEFAULT_MAX_FRAME_SIZE = 256 * 1024 * 1024
};

/** @brief Opaque owned framing wrapper; exclusive access is required per instance. */
struct thrift_framed;

/**
 * @brief Wrap a byte transport with Thrift frames (TFramedTransport wire format).
 *
 * Every frame is a 4-byte big-endian payload length followed by the payload.
 * Writes are buffered; each flush with pending output emits exactly one frame in
 * a single underlying write and then flushes the underlying transport if it
 * supports flushing. A flush without pending output writes no frame but still
 * flushes the underlying transport, as the C++ implementation does (for example
 * after oneway calls). Reads consume exactly one frame from the underlying
 * transport when the current frame is exhausted, so blocking socket reads never
 * wait for a following message. Empty incoming frames are skipped, with a bound
 * on consecutive empty frames. Negative lengths are rejected as THRIFT_PROTOCOL
 * and lengths above max_frame_size as THRIFT_LIMIT.
 *
 * Errors are sticky: after any I/O, limit or protocol failure every later call
 * returns the same status. Discard the wrapper and the connection afterwards.
 * The underlying context must outlive the wrapper.
 * @note Thread safety: synchronize access to shared mutable objects; independent objects may be used concurrently.
 *
 * @param[in] underlying Borrowed transport with both read and write callbacks; flush is optional.
 * @param[in] max_frame_size Positive payload bound in bytes for both directions, at most THRIFT_FRAMED_MAX_FRAME_SIZE.
 * @param[out] result Owned wrapper; cleared to NULL when both outputs are valid.
 * @param[out] transport Borrowed view of the wrapper, assigned only on success.
 * @return THRIFT_OK, THRIFT_INVALID, or THRIFT_NOMEM.
 */
enum thrift_status thrift_framed_create(struct thrift_transport underlying,
    size_t max_frame_size, struct thrift_framed **result,
    struct thrift_transport *transport);
/**
 * @brief Release frame buffers without flushing or closing the underlying transport.
 *
 * Pending unflushed output is discarded. Invalidates all borrowed views of the wrapper.
 * @note Thread safety: synchronize access to shared mutable objects; independent objects may be used concurrently.
 *
 * @param[in,out] framed Owned wrapper; NULL is a no-op.
 */
void thrift_framed_destroy(struct thrift_framed *framed);
#endif
