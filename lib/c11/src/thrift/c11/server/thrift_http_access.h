/* SPDX-License-Identifier: Apache-2.0 */
/**
 * @file
 * @brief Access policy shared by the HTTP and WebSocket servers.
 * @details See thrift.h for the shared ownership and synchronization contract.
 */
#ifndef THRIFT_HTTP_ACCESS_H
#define THRIFT_HTTP_ACCESS_H
#include <thrift/c11/thrift.h>

/** @brief Borrowed view of an incoming HTTP request or WebSocket upgrade, valid
 * only during the authorize callback. Header values are NULL when absent. */
struct thrift_http_request {
    const char *method; /**< Request method, for example POST or GET. */
    const char *path; /**< Decoded request path. */
    const char *host; /**< Host header. */
    const char *origin; /**< Origin header; browsers always send it for WebSockets and cross-site POSTs. */
    const char *authorization; /**< Authorization header, for example "Bearer <token>"; never logged by the runtime. */
    const char *remote_address; /**< Numeric peer address as seen by the listener (a proxy's address behind a proxy). */
};

/** @brief Who may use an HTTP or WebSocket server.
 *
 * Browsers attach the Origin of the calling page to WebSocket upgrades and to
 * cross-site POSTs, and they do not apply the same-origin policy to WebSockets,
 * so a server reachable from a browser must check it. The default (a NULL
 * policy, or a zero-initialized one) therefore rejects every request that
 * carries an Origin header and accepts requests without one, which is what
 * non-browser Thrift clients send. All strings are copied when the server starts. */
struct thrift_http_access {
    /** @brief Exact Origin values that may call the server, for example
     * "https://admin.example" (scheme, host and optional port; compared
     * case-insensitively). Requests with any other Origin get 403. */
    const char *const *allowed_origins;
    size_t allowed_origin_count; /**< Number of entries in allowed_origins. */
    /** @brief Reject requests without an Origin header as well (browser-only servers). */
    bool require_origin;
    /** @brief Optional exact Host header values, for example "localhost:9090"
     * (compared case-insensitively). When set, any other or missing Host gets
     * 403, which also defeats DNS rebinding for requests without Origin. */
    const char *const *allowed_hosts;
    size_t allowed_host_count; /**< Number of entries in allowed_hosts. */
    /** @brief Optional authentication hook, called after the Host and Origin
     * checks and before any request body is read or an upgrade is accepted.
     * Return THRIFT_OK to admit; any other status answers 401. It runs on
     * server worker threads, possibly concurrently, and must not block for long. */
    enum thrift_status (*authorize)(const struct thrift_http_request *request, void *context);
    void *context; /**< Borrowed callback context; must outlive the server. */
};
#endif
