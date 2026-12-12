/* SPDX-License-Identifier: Apache-2.0 */
/* Portable fallback: the flag is set immediately after creation. A fork()/exec()
 * in another thread between the two calls can still inherit the descriptor. */
#define _POSIX_C_SOURCE 200809L
#include "thrift_socket_cloexec_internal.h"
#include <errno.h>
#include <fcntl.h>
#include <stddef.h>
#include <sys/socket.h>
#include <unistd.h>

static int set_cloexec(int fd)
{
    int flags, saved_error;
    if (fd < 0)
        return fd;
    flags = fcntl(fd, F_GETFD);
    if (flags >= 0 && fcntl(fd, F_SETFD, flags | FD_CLOEXEC) == 0)
        return fd;
    saved_error = errno;
    (void)close(fd); /* The fcntl failure is the error being reported. */
    errno = saved_error;
    return -1;
}

int thrift_socket_cloexec(int domain, int type, int protocol)
{
    return set_cloexec(socket(domain, type, protocol));
}

int thrift_accept_cloexec(int listener)
{
    return set_cloexec(accept(listener, NULL, NULL));
}
