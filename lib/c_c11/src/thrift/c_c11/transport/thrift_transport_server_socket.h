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

#ifndef THRIFT_TRANSPORT_SERVER_SOCKET_H
#define THRIFT_TRANSPORT_SERVER_SOCKET_H

#include <stdint.h>
#include <stddef.h>

#include "thrift/c_c11/thrift.h"
#include "thrift/c_c11/transport/thrift_transport.h"
#include "thrift/c_c11/transport/thrift_transport_socket.h"

/*
 * Server Socket Transport — listens for incoming TCP connections.
 *
 * This is a server-side transport. It binds to a host:port, listens,
 * and accepts incoming client connections, returning them as a
 * thrift_transport_t that can be read/written.
 *
 * Supports both IPv4 TCP sockets and Unix domain sockets (UNIX sockets).
 *
 * Usage:
 *   // TCP server:
 *   thrift_transport_server_socket_t *ss;
 *   thrift_transport_server_socket_new("0.0.0.0", 9090, 1024, &ss);
 *   thrift_transport_t *server = (thrift_transport_t *)ss;
 *   thrift_transport_open(server);    // bind + listen
 *   thrift_transport_t *client;
 *   thrift_transport_server_socket_accept(server, &client);
 *   // use client transport...
 *   thrift_transport_free(client);
 *   thrift_transport_free(server);
 *
 *   // Unix domain socket:
 *   thrift_transport_server_socket_new_unix("/tmp/mysocket.sock", 1024, &ss);
 *   // ... same flow
 */

typedef struct thrift_transport_server_socket thrift_transport_server_socket_t;

struct thrift_transport_server_socket {
    const struct thrift_transport_vtable *vtable;

    thrift_sock_t sock_fd;
    char *host;       /* TCP: bind address  |  Unix: socket path */
    uint16_t port;    /* TCP port (0 for Unix sockets) */
    int backlog;      /* accept(2) backlog
                       * (0 = use OS default, SOMAXCONN) */
    uint8_t is_unix;  /* 1 = Unix domain socket */
};

/* Create a TCP server socket.
 * host: bind address (NULL or "0.0.0.0" for all interfaces)
 * port: TCP port to listen on
 * backlog: max pending connections (0 = OS default) */
thrift_status_t thrift_transport_server_socket_new(
    const char *host, uint16_t port, int backlog,
    thrift_transport_server_socket_t **out);

/* Create a Unix domain socket server.
 * path: filesystem path for the socket (max 107 chars)
 * backlog: max pending connections (0 = OS default) */
thrift_status_t thrift_transport_server_socket_new_unix(
    const char *path, int backlog,
    thrift_transport_server_socket_t **out);

/* Accept an incoming client connection.
 * Returns a new thrift_transport_t wrapping the accepted socket.
 * The caller owns the returned transport and must free it. */
thrift_status_t thrift_transport_server_socket_accept(
    thrift_transport_t *server_transport,
    thrift_transport_t **client_out);

/* Free a server socket transport.
 * Does NOT free any client transports returned by accept(). */
void thrift_transport_server_socket_free(thrift_transport_t *t);

#endif /* THRIFT_TRANSPORT_SERVER_SOCKET_H */
