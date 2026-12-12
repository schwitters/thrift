/*
 * Licensed to the Apache Software Foundation (ASF) under one
 * or more contributor license agreements. See the NOTICE file
 * distributed with this work for additional information
 * regarding copyright ownership. The ASF licenses this file
 * to you under the Apache License, Version 2.0 (the
 * "License"); you may not use this file except in compliance
 * with the License. You may obtain a copy of the License at
 *
 *   http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing,
 * software distributed under the License is distributed on an
 * "AS IS" BASIS, WITHOUT WARRANTIES OR CONDITIONS OF ANY
 * KIND, either express or implied. See the License for the
 * specific language governing permissions and limitations
 * under the License.
 */

#ifndef THRIFT_TRANSPORT_SOCKET_H
#define THRIFT_TRANSPORT_SOCKET_H

#include <stdint.h>
#include <stddef.h>

#include "thrift/c_c11/thrift.h"
#include "thrift/c_c11/transport/thrift_transport.h"

/*
 * Platform-specific socket handle type.
 */
#if defined(_WIN32) || defined(_WIN64)
#include <winsock2.h>
typedef SOCKET thrift_sock_t;
#define THRIFT_INVALID_SOCKET INVALID_SOCKET
#else
#include <sys/socket.h>
typedef int thrift_sock_t;
#define THRIFT_INVALID_SOCKET ((thrift_sock_t)(-1))
#endif

/*
 * TCP client socket transport.
 */
typedef struct thrift_socket thrift_socket_t;

struct thrift_socket {
    const struct thrift_transport_vtable *vtable;
    thrift_sock_t sock_fd;
    char *host;
    uint16_t port;
    int timeout_ms;
};

/*
 * The socket vtable — used by both client and server-accepted sockets.
 * Defined in thrift_transport_socket.c, declared here for cross-file use.
 */
extern const struct thrift_transport_vtable thrift_socket_vtable;

/*
 * Create a client socket transport connecting to host:port.
 * The transport takes ownership of `host` (strdup'd).
 */
thrift_status_t thrift_socket_new(const char *host, uint16_t port,
                                  thrift_transport_t **out);

/*
 * Free a client socket transport.
 */
void thrift_socket_free(thrift_transport_t *t);

/*
 * Set the connect/read/write timeout in milliseconds.
 * Zero = no timeout.
 */
void thrift_socket_set_timeout(thrift_transport_t *t, int ms);

#endif /* THRIFT_TRANSPORT_SOCKET_H */
