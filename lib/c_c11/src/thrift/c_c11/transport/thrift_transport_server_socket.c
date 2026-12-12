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

#define _POSIX_C_SOURCE 200809L

#include "thrift/c_c11/transport/thrift_transport_server_socket.h"

#include <errno.h>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>

#if defined(_WIN32) || defined(_WIN64)
#include <ws2tcpip.h>
#define thrift_close(s) closesocket(s)
#define thrift_strdup _strdup
#define THRIFT_INVALID_SERVER_FD INVALID_SOCKET
#else
#include <sys/types.h>
#include <sys/socket.h>
#include <sys/un.h>
#include <netinet/in.h>
#include <netinet/tcp.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <netdb.h>
#define thrift_close(s) close(s)
#define thrift_strdup strdup
#define THRIFT_INVALID_SERVER_FD -1
#endif

/* ------------------------------------------------------------------ */
/* Forward declarations (server socket)                                */
/* ------------------------------------------------------------------ */

static thrift_status_t srv_open(void *self);
static thrift_status_t srv_close(void *self);
static thrift_status_t srv_read(void *self, uint8_t *buf, size_t len,
                                size_t *bytes_read);
static thrift_status_t srv_write(void *self, const uint8_t *buf, size_t len,
                                 size_t *bytes_written);
static thrift_status_t srv_flush(void *self);
static void            srv_free(void *self);

static const struct thrift_transport_vtable srv_vtable = {
    .open    = srv_open,
    .close   = srv_close,
    .read    = srv_read,
    .write   = srv_write,
    .flush   = srv_flush,
    .free    = srv_free,
};

/* ------------------------------------------------------------------ */
/* Helpers                                                             */
/* ------------------------------------------------------------------ */

static int check_unix_path_length(const char *path)
{
#if defined(_WIN32) || defined(_WIN64)
    (void)path;
    return -1;
#else
    const size_t path_len = strlen(path);
    const size_t sun_path_len = sizeof(((struct sockaddr_un *)0)->sun_path);
    if (path_len >= sun_path_len)
        return -1;
    return 0;
#endif
}

/* ------------------------------------------------------------------ */
/* VTable implementations (server socket)                              */
/* ------------------------------------------------------------------ */

static thrift_status_t srv_open(void *self)
{
    thrift_transport_server_socket_t *ss =
        (thrift_transport_server_socket_t *)self;

    if (ss->sock_fd >= 0)
        return THRIFT_STATUS_OK;

#if defined(_WIN32) || defined(_WIN64)
    {
        WSADATA wsa_data;
        if (WSAStartup(MAKEWORD(2, 2), &wsa_data) != 0)
            return THRIFT_STATUS_TRANSPORT;
    }
#endif

    if (ss->is_unix) {
        struct sockaddr_un addr;

        ss->sock_fd = (thrift_sock_t)socket(AF_UNIX, SOCK_STREAM, 0);
        if (ss->sock_fd < 0)
            return THRIFT_STATUS_TRANSPORT;

        memset(&addr, 0, sizeof(addr));
        addr.sun_family = AF_UNIX;
        strncpy(addr.sun_path, ss->host, sizeof(addr.sun_path) - 1);
        addr.sun_path[sizeof(addr.sun_path) - 1] = '\0';

        unlink(ss->host);

        if (bind(ss->sock_fd, (const struct sockaddr *)&addr,
                 (socklen_t)sizeof(addr)) < 0) {
            thrift_close(ss->sock_fd);
            ss->sock_fd = THRIFT_INVALID_SERVER_FD;
            return THRIFT_STATUS_TRANSPORT;
        }

        int backlog = ss->backlog > 0 ? ss->backlog : SOMAXCONN;
        if (listen(ss->sock_fd, backlog) < 0) {
            unlink(ss->host);
            thrift_close(ss->sock_fd);
            ss->sock_fd = THRIFT_INVALID_SERVER_FD;
            return THRIFT_STATUS_TRANSPORT;
        }
    } else {
        struct sockaddr_in addr;
        const char *bind_host = ss->host ? ss->host : "0.0.0.0";
        struct addrinfo *result = NULL;

        ss->sock_fd = (thrift_sock_t)socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
        if (ss->sock_fd < 0)
            return THRIFT_STATUS_TRANSPORT;

        int opt = 1;
        setsockopt(ss->sock_fd, SOL_SOCKET, SO_REUSEADDR,
                   (const char *)&opt, (socklen_t)sizeof(opt));

        int rc = getaddrinfo(bind_host, NULL, NULL, &result);
        if (rc != 0) {
            thrift_close(ss->sock_fd);
            ss->sock_fd = THRIFT_INVALID_SERVER_FD;
            return THRIFT_STATUS_TRANSPORT;
        }

        memset(&addr, 0, sizeof(addr));
        addr.sin_family = AF_INET;
        addr.sin_port = htons(ss->port);

        /* Extract IP from getaddrinfo result WITHOUT overwriting port */
        if (result && result->ai_family == AF_INET) {
            struct sockaddr_in *src = (struct sockaddr_in *)result->ai_addr;
            addr.sin_addr = src->sin_addr;
        } else {
            addr.sin_addr.s_addr = htonl(INADDR_ANY);
        }
        freeaddrinfo(result);

        if (bind(ss->sock_fd, (const struct sockaddr *)&addr,
                 (socklen_t)sizeof(addr)) < 0) {
            thrift_close(ss->sock_fd);
            ss->sock_fd = THRIFT_INVALID_SERVER_FD;
            return THRIFT_STATUS_TRANSPORT;
        }

        int backlog = ss->backlog > 0 ? ss->backlog : SOMAXCONN;
        if (listen(ss->sock_fd, backlog) < 0) {
            thrift_close(ss->sock_fd);
            ss->sock_fd = THRIFT_INVALID_SERVER_FD;
            return THRIFT_STATUS_TRANSPORT;
        }
    }

    return THRIFT_STATUS_OK;
}

static thrift_status_t srv_close(void *self)
{
    thrift_transport_server_socket_t *ss =
        (thrift_transport_server_socket_t *)self;

    if (ss->sock_fd >= 0) {
#if defined(_WIN32) || defined(_WIN64)
        shutdown(ss->sock_fd, SD_BOTH);
#else
        shutdown(ss->sock_fd, SHUT_RDWR);
#endif
        thrift_close(ss->sock_fd);
        ss->sock_fd = THRIFT_INVALID_SERVER_FD;
    }

    if (ss->is_unix && ss->host) {
        unlink(ss->host);
    }

    return THRIFT_STATUS_OK;
}

static thrift_status_t srv_read(void *self, uint8_t *buf, size_t len,
                                size_t *bytes_read)
{
    (void)self;
    (void)buf;
    (void)len;
    (void)bytes_read;
    return THRIFT_STATUS_NOT_OPEN;
}

static thrift_status_t srv_write(void *self, const uint8_t *buf, size_t len,
                                 size_t *bytes_written)
{
    (void)self;
    (void)buf;
    (void)len;
    (void)bytes_written;
    return THRIFT_STATUS_NOT_OPEN;
}

static thrift_status_t srv_flush(void *self)
{
    (void)self;
    return THRIFT_STATUS_OK;
}

static void srv_free(void *self)
{
    thrift_transport_server_socket_t *ss =
        (thrift_transport_server_socket_t *)self;

    if (ss->sock_fd >= 0) {
#if defined(_WIN32) || defined(_WIN64)
        shutdown(ss->sock_fd, SD_BOTH);
#else
        shutdown(ss->sock_fd, SHUT_RDWR);
#endif
        thrift_close(ss->sock_fd);
    }
    free((void *)ss->host);
    free(ss);
}

/* ------------------------------------------------------------------ */
/* Public API                                                          */
/* ------------------------------------------------------------------ */

thrift_status_t thrift_transport_server_socket_new(
    const char *host, uint16_t port, int backlog,
    thrift_transport_server_socket_t **out)
{
    if (out == NULL)
        return THRIFT_STATUS_INVAL;

    thrift_transport_server_socket_t *ss =
        calloc(1, sizeof(*ss));
    if (ss == NULL)
        return THRIFT_STATUS_NOMEM;

    ss->vtable       = &srv_vtable;
    ss->sock_fd      = THRIFT_INVALID_SERVER_FD;
    ss->is_unix      = 0;
    ss->port         = port;
    ss->backlog      = backlog;
    ss->host         = NULL;

    if (host != NULL) {
        ss->host = (char *)thrift_strdup(host);
        if (ss->host == NULL) {
            free(ss);
            return THRIFT_STATUS_NOMEM;
        }
    }

    *out = ss;
    return THRIFT_STATUS_OK;
}

thrift_status_t thrift_transport_server_socket_new_unix(
    const char *path, int backlog,
    thrift_transport_server_socket_t **out)
{
    if (path == NULL || out == NULL)
        return THRIFT_STATUS_INVAL;

    if (check_unix_path_length(path) < 0)
        return THRIFT_STATUS_INVAL;

    thrift_transport_server_socket_t *ss =
        calloc(1, sizeof(*ss));
    if (ss == NULL)
        return THRIFT_STATUS_NOMEM;

    ss->vtable       = &srv_vtable;
    ss->sock_fd      = THRIFT_INVALID_SERVER_FD;
    ss->is_unix      = 1;
    ss->port         = 0;
    ss->backlog      = backlog;
    ss->host         = (char *)thrift_strdup(path);

    if (ss->host == NULL) {
        free(ss);
        return THRIFT_STATUS_NOMEM;
    }

    *out = ss;
    return THRIFT_STATUS_OK;
}

thrift_status_t thrift_transport_server_socket_accept(
    thrift_transport_t *server_transport,
    thrift_transport_t **client_out)
{
    if (server_transport == NULL || client_out == NULL)
        return THRIFT_STATUS_INVAL;

    thrift_transport_server_socket_t *ss =
        (thrift_transport_server_socket_t *)server_transport;

    if (ss->sock_fd < 0)
        return THRIFT_STATUS_NOT_OPEN;

#if !defined(_WIN32) && !defined(_WIN64)
    if (ss->is_unix) {
        struct sockaddr_un addr;
        socklen_t addr_len = sizeof(addr);

        thrift_sock_t client_fd = (thrift_sock_t)
            accept(ss->sock_fd, (struct sockaddr *)&addr, &addr_len);
        if (client_fd < 0)
            return THRIFT_STATUS_TRANSPORT;

        thrift_socket_t *s = calloc(1, sizeof(*s));
        if (s == NULL) {
            thrift_close(client_fd);
            return THRIFT_STATUS_NOMEM;
        }

        s->vtable      = &thrift_socket_vtable;
        s->sock_fd     = client_fd;
        s->host        = (char *)thrift_strdup("unix");
        s->port        = 0;
        s->timeout_ms  = 0;

        if (s->host == NULL) {
            free(s);
            thrift_close(client_fd);
            return THRIFT_STATUS_NOMEM;
        }

        *client_out = (thrift_transport_t *)s;
        return THRIFT_STATUS_OK;
    }
#endif

    struct sockaddr_in addr;
    socklen_t addr_len = sizeof(addr);

    thrift_sock_t client_fd = (thrift_sock_t)
        accept(ss->sock_fd, (struct sockaddr *)&addr, &addr_len);
    if (client_fd < 0)
        return THRIFT_STATUS_TRANSPORT;

    char host_str[INET_ADDRSTRLEN];
    const char *ip = inet_ntop(AF_INET, &addr.sin_addr, host_str,
                               sizeof(host_str));
    if (ip == NULL) {
        thrift_close(client_fd);
        return THRIFT_STATUS_TRANSPORT;
    }

    uint16_t client_port = (uint16_t)ntohs(addr.sin_port);

    thrift_socket_t *s = calloc(1, sizeof(*s));
    if (s == NULL) {
        thrift_close(client_fd);
        return THRIFT_STATUS_NOMEM;
    }

    {
        int opt = 1;
        setsockopt(client_fd, IPPROTO_TCP, TCP_NODELAY,
                   (const char *)&opt, (socklen_t)sizeof(opt));
    }

    s->vtable      = &thrift_socket_vtable;
    s->sock_fd     = client_fd;
    s->host        = (char *)thrift_strdup(ip);
    s->port        = client_port;
    s->timeout_ms  = 0;

    if (s->host == NULL) {
        free(s);
        thrift_close(client_fd);
        return THRIFT_STATUS_NOMEM;
    }

    *client_out = (thrift_transport_t *)s;
    return THRIFT_STATUS_OK;
}

void thrift_transport_server_socket_free(thrift_transport_t *t)
{
    if (t == NULL)
        return;
    thrift_transport_server_socket_t *ss =
        (thrift_transport_server_socket_t *)t;

    if (ss->sock_fd >= 0) {
#if defined(_WIN32) || defined(_WIN64)
        shutdown(ss->sock_fd, SD_BOTH);
#else
        shutdown(ss->sock_fd, SHUT_RDWR);
#endif
        thrift_close(ss->sock_fd);
    }

    if (ss->is_unix && ss->host) {
        unlink(ss->host);
    }

    free((void *)ss->host);
    free(ss);
}
