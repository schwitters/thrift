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

#ifndef THRIFT_TRANSPORT_SSL_SOCKET_H
#define THRIFT_TRANSPORT_SSL_SOCKET_H

#include <stdint.h>
#include <stddef.h>

#include "thrift/c_c11/thrift.h"
#include "thrift/c_c11/transport/thrift_transport.h"
#include "thrift/c_c11/transport/thrift_transport_socket.h"

#include <openssl/ssl.h>

/*
 * SSL Socket Transport — wraps a socket with TLS/SSL encryption
 * using OpenSSL.
 *
 * This is a socket variant, not a decorator. It manages the socket
 * fd and the SSL layer together.
 *
 * Usage (client):
 *   thrift_ssl_socket_t *ssl;
 *   thrift_transport_ssl_socket_new_client("example.com", 443, &ssl);
 *   // optional: ssl->ctx  (configure certificates, etc.)
 *   thrift_transport_t *t = (thrift_transport_t *)ssl;
 *   thrift_transport_open(t);       // connects + SSL handshake
 *
 * Usage (server):
 *   thrift_ssl_socket_t *ss;
 *   thrift_transport_ssl_socket_new_server("0.0.0.0", 443, &ss);
 *   thrift_transport_t *server = (thrift_transport_t *)ss;
 *   thrift_transport_open(server);  // binds + listens
 *   thrift_transport_t *client;
 *   thrift_transport_ssl_socket_accept(server, &client);
 *
 * Requires OpenSSL. Link with -lssl -lcrypto.
 *
 * The caller is responsible for:
 *   - Calling SSL_library_init() once before using this transport
 *   - Setting up certificate verification via ssl->ctx if desired
 */

typedef struct thrift_transport_ssl_socket thrift_transport_ssl_socket_t;

struct thrift_transport_ssl_socket {
    const struct thrift_transport_vtable *vtable;

    /* Socket base */
    thrift_sock_t sock_fd;
    char *host;     /* client: server name  |  server: listen address */
    uint16_t port;
    int timeout_ms;
    uint8_t is_server;

    /* SSL state */
    SSL_CTX *ctx;   /* public — caller may configure before open() */
    SSL *ssl;
    int connected;  /* 1 after SSL_accept/connect succeeds */

    /* TLS configuration */
    int allow_selfsigned;  /* 1 = accept self-signed certs */
};

/* Client constructor — host must be non-NULL.
 * Sets up the socket fd and creates a default SSL context.
 * The caller may configure ssl->ctx before calling open(). */
thrift_status_t thrift_transport_ssl_socket_new_client(
    const char *host, uint16_t port,
    thrift_transport_ssl_socket_t **out);

/* Server constructor — binds and listens on the given address.
 * host may be NULL or "0.0.0.0" for all interfaces. */
thrift_status_t thrift_transport_ssl_socket_new_server(
    const char *host, uint16_t port,
    thrift_transport_ssl_socket_t **out);

/* Accept an incoming connection on a server SSL socket.
 * Returns a new client-side thrift_transport_ssl_socket_t. */
thrift_status_t thrift_transport_ssl_socket_accept(
    thrift_transport_t *server_transport,
    thrift_transport_t **client_out);

/* Free a client-side SSL socket (both client and server variants). */
void thrift_transport_ssl_socket_free(thrift_transport_t *t);

void thrift_transport_ssl_socket_set_timeout(
    thrift_transport_t *t, int ms);

#endif /* THRIFT_TRANSPORT_SSL_SOCKET_H */
