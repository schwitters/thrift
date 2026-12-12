/* SPDX-License-Identifier: Apache-2.0 */
/**
 * @file
 * @brief POSIX-only Unix-domain stream sockets using the common socket API.
 *
 * These declarations and implementations are not installed/built for Windows.
 * Paths name filesystem sockets; Linux abstract addresses are not supported.
 * The application owns the pathname: neither listen nor close unlinks it.
 * Use a directory controlled by the application and explicitly remove its socket
 * pathname after closing the listener. A stale pathname prevents rebinding.
 */
#ifndef THRIFT_UNIX_SOCKET_H
#define THRIFT_UNIX_SOCKET_H
#include <thrift/c11/transport/thrift_socket.h>

/**
 * @brief Connect to a filesystem Unix-domain stream socket.
 * @param[in] path Nonempty NUL-terminated native pathname, copied during the call.
 * @param[out] out Required owned-handle destination; cleared to NULL before setup.
 * @return THRIFT_OK, THRIFT_INVALID for invalid arguments, THRIFT_LIMIT if the path
 * does not fit sockaddr_un.sun_path with a terminator, or an allocation/I/O error.
 *
 * Relative paths resolve against the current working directory. Connect blocks;
 * thrift_socket_timeout() configures subsequent I/O, not connection establishment.
 * Use thrift_socket_transport() and thrift_socket_close() on the returned handle.
 * @note Independent handles may be used concurrently. Synchronize shared handles
 * and changes to the working directory when using relative paths.
 */
enum thrift_status thrift_socket_connect_unix(const char *path, struct thrift_socket **out);

/**
 * @brief Bind and listen on a filesystem Unix-domain stream socket.
 * @param[in] path Nonempty NUL-terminated native pathname, copied during the call.
 * @param[out] out Required owned-listener destination; cleared to NULL before setup.
 * @return THRIFT_OK, THRIFT_INVALID for invalid arguments, THRIFT_LIMIT for an
 * overlong pathname, or an allocation/I/O error (including an occupied path).
 *
 * Existing files, symlinks and sockets are never removed. Socket permissions
 * follow the process umask; this function does not change it. The pathname remains
 * after close, and can also remain if bind succeeds but listen subsequently fails.
 * Its lifetime and explicit removal belong to the application. Accept with
 * thrift_socket_accept() or use thrift_server_serve_kind(). Closing an accepted
 * connection does not affect the listener or pathname. Relative paths resolve
 * against the current working directory. thrift_socket_port() returns THRIFT_INVALID
 * for Unix-domain sockets because they have no TCP port.
 * @note Independent handles may be used concurrently. Synchronize shared handles,
 * pathname management and working-directory changes.
 */
enum thrift_status thrift_socket_listen_unix(const char *path, struct thrift_socket **out);

/** @brief Identity of the process at the other end of a connected Unix-domain socket.
 * Values are captured by the kernel when the peer called connect() (for accepted
 * sockets) or listen() (for client sockets); they do not follow later changes such
 * as setuid() in the peer or descriptor passing to another process. */
struct thrift_peer_credentials {
    int64_t pid; /**< Peer process ID at connect/listen time. */
    uint32_t uid; /**< Peer effective user ID. */
    uint32_t gid; /**< Peer effective primary group ID; supplementary groups are not reported. */
};

/**
 * @brief Query the peer credentials of a connected Unix-domain socket.
 *
 * Works on accepted daemon-side connections and on client connections, so a client
 * can also verify that the expected daemon owns the socket. Implemented with
 * SO_PEERCRED on Linux; other platforms return THRIFT_IO.
 * @param[in] socket Live connected Unix-domain socket, not a listener or TCP socket.
 * @param[out] credentials Destination, written only on success.
 * @return THRIFT_OK, THRIFT_INVALID for NULL arguments, listeners or non-Unix sockets,
 * or a platform error.
 * @note Independent handles may be used concurrently. Synchronize shared handles.
 */
enum thrift_status thrift_socket_peer_credentials(const struct thrift_socket *socket,
                                                  struct thrift_peer_credentials *credentials);

/** @brief Access policy applied by thrift_socket_accept() on a Unix-domain listener.
 *
 * A peer is admitted when the identity lists admit it and the optional callback
 * then returns THRIFT_OK. The identity lists admit a peer whose effective UID
 * appears in uids or whose primary GID appears in gids; if both lists are empty,
 * only the callback decides. At least one list entry or the callback is required. */
struct thrift_peer_policy {
    const uint32_t *uids; /**< Admitted user IDs, copied by thrift_socket_set_peer_policy(); NULL if uid_count is 0. */
    size_t uid_count; /**< Number of entries in uids. */
    const uint32_t *gids; /**< Admitted primary group IDs, copied; NULL if gid_count is 0. */
    size_t gid_count; /**< Number of entries in gids. */
    /** @brief Optional additional check receiving the credentials and context.
     * Return THRIFT_OK to admit or THRIFT_PERMISSION_DENIED to reject; any other
     * status rejects the connection and is returned by accept unchanged. The
     * callback runs on the accepting thread and must not use the listener. */
    enum thrift_status (*authorize)(const struct thrift_peer_credentials *credentials, void *context);
    void *context; /**< Borrowed callback context; must outlive the listener's policy. */
};

/**
 * @brief Install, replace or remove the peer policy of a Unix-domain listener.
 *
 * With a policy installed, thrift_socket_accept() reads the peer credentials of each
 * new connection before returning it. A rejected connection is closed immediately,
 * logged as a warning with its uid/gid/pid, and accept returns THRIFT_PERMISSION_DENIED
 * (or the callback's error, or the credential query's error); the listener stays usable,
 * so a daemon loop can simply accept again. The server helpers in
 * thrift_simple_server.h return that status without processing any request.
 * @param[in,out] listener Live Unix-domain listener from thrift_socket_listen_unix().
 * @param[in] policy Policy to copy; NULL removes the current policy.
 * @return THRIFT_OK, THRIFT_INVALID for a non-Unix or non-listening socket, an empty
 * policy or NULL lists with nonzero counts, THRIFT_LIMIT for overflowing counts, or
 * THRIFT_NOMEM. On failure the previous policy remains in effect.
 * @note Configure before accepting; do not change the policy concurrently with accept.
 */
enum thrift_status thrift_socket_set_peer_policy(struct thrift_socket *listener,
                                                 const struct thrift_peer_policy *policy);
#endif
