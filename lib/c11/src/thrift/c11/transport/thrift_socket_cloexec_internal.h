/* SPDX-License-Identifier: Apache-2.0 */
#ifndef THRIFT_SOCKET_CLOEXEC_INTERNAL_H
#define THRIFT_SOCKET_CLOEXEC_INTERNAL_H

/* Create and accept descriptors that are closed on exec(), so sockets of a
 * daemon never leak into helper processes it spawns. Both return -1 with errno
 * set on failure, like socket()/accept(). Implementations: _linux.c creates the
 * flag atomically (SOCK_CLOEXEC, accept4); _posix.c sets it with fcntl() right
 * after creation. */
int thrift_socket_cloexec(int domain, int type, int protocol);
int thrift_accept_cloexec(int listener);
#endif
