/* SPDX-License-Identifier: Apache-2.0 */
/* struct ucred and SO_PEERCRED are GNU extensions in glibc's <sys/socket.h>. */
#define _GNU_SOURCE
#include "thrift_peer_credentials_internal.h"
#include "../thrift_log_internal.h"
#include <errno.h>
#include <sys/socket.h>
#include <sys/types.h>

_Static_assert(sizeof(uid_t) <= sizeof(uint32_t) && sizeof(gid_t) <= sizeof(uint32_t),
               "peer IDs must fit the public 32-bit fields");

enum thrift_status thrift_peer_credentials_native(int handle, struct thrift_peer_credentials *credentials)
{
    struct ucred peer;
    socklen_t size = sizeof(peer);
    if (getsockopt(handle, SOL_SOCKET, SO_PEERCRED, &peer, &size) != 0) {
        int saved_error = errno;
        thrift_log_native("errno", saved_error);
        return saved_error == ENOMEM || saved_error == ENOBUFS ? THRIFT_NOMEM : THRIFT_IO;
    }
    if (size != sizeof(peer) || peer.pid < 0)
        return THRIFT_IO;
    credentials->pid = (int64_t)peer.pid;
    credentials->uid = (uint32_t)peer.uid;
    credentials->gid = (uint32_t)peer.gid;
    return THRIFT_OK;
}
