/* SPDX-License-Identifier: Apache-2.0 */
/* accept4() is a GNU extension in glibc's <sys/socket.h>. */
#define _GNU_SOURCE
#include "thrift_socket_cloexec_internal.h"
#include <stddef.h>
#include <sys/socket.h>

int thrift_socket_cloexec(int domain, int type, int protocol)
{
    return socket(domain, type | SOCK_CLOEXEC, protocol);
}

int thrift_accept_cloexec(int listener)
{
    return accept4(listener, NULL, NULL, SOCK_CLOEXEC);
}
