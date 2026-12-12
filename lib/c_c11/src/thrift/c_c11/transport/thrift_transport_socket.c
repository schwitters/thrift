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

#include "thrift/c_c11/transport/thrift_transport_socket.h"

#include <stdlib.h>
#include <string.h>
#include <stdio.h>

#if defined(_WIN32) || defined(_WIN64)
#include <ws2tcpip.h>
#define thrift_close(s) closesocket(s)
#define thrift_strdup _strdup
#else
#include <sys/types.h>
#include <sys/time.h>
#include <netinet/in.h>
#include <netinet/tcp.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <netdb.h>
#define thrift_close(s) close(s)
#define thrift_strdup strdup
#endif

/* ------------------------------------------------------------------ */
/* Platform socket initialisation                                      */
/* ------------------------------------------------------------------ */

#if defined(_WIN32) || defined(_WIN64)

static int g_sock_init_ref = 0;

static void thrift_sock_init(void)
{
    WSADATA wsa_data;
    if (WSAStartup(MAKEWORD(2, 2), &wsa_data) == 0)
        g_sock_init_ref = 1;
}

static void thrift_sock_cleanup(void)
{
    if (g_sock_init_ref) {
        WSACleanup();
        g_sock_init_ref = 0;
    }
}

#else

#define thrift_sock_init()   ((void)0)
#define thrift_sock_cleanup() ((void)0)

#endif

/* ------------------------------------------------------------------ */
/* VTable                                                              */
/* ------------------------------------------------------------------ */

static thrift_status_t sock_open(void *self);
static thrift_status_t sock_close(void *self);
static thrift_status_t sock_read(void *self,
                                 uint8_t *buf, size_t len,
                                 size_t *bytes_read);
static thrift_status_t sock_write(void *self,
                                  const uint8_t *buf, size_t len,
                                  size_t *bytes_written);
static thrift_status_t sock_flush(void *self);
static void            sock_free(void *self);

const struct thrift_transport_vtable thrift_socket_vtable = {
    .open      = sock_open,
    .close     = sock_close,
    .read      = sock_read,
    .write     = sock_write,
    .flush     = sock_flush,
    .free      = sock_free,
};

/* ------------------------------------------------------------------ */
/* VTable implementations                                              */
/* ------------------------------------------------------------------ */

static thrift_status_t sock_open(void *self)
{
    thrift_socket_t *s = (thrift_socket_t *)self;

    if (s->sock_fd >= 0)
        return THRIFT_STATUS_OK;

    thrift_sock_init();

    s->sock_fd = (thrift_sock_t)socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (s->sock_fd < 0)
        return THRIFT_STATUS_TRANSPORT;

    struct addrinfo hints, *result = NULL, *rp = NULL;
    char port_str[16];

    memset(&hints, 0, sizeof(hints));
    hints.ai_family   = AF_INET;
    hints.ai_socktype = SOCK_STREAM;
    hints.ai_protocol = IPPROTO_TCP;

    snprintf(port_str, sizeof(port_str), "%u", s->port);

    int rc = getaddrinfo(s->host, port_str, &hints, &result);
    if (rc != 0) {
        thrift_close(s->sock_fd);
        s->sock_fd = THRIFT_INVALID_SOCKET;
        return THRIFT_STATUS_TRANSPORT;
    }

    for (rp = result; rp != NULL; rp = rp->ai_next) {
        if (connect(s->sock_fd, rp->ai_addr,
                    (socklen_t)rp->ai_addrlen) == 0)
            break;
    }

    freeaddrinfo(result);

    if (rp == NULL) {
        thrift_close(s->sock_fd);
        s->sock_fd = THRIFT_INVALID_SOCKET;
        return THRIFT_STATUS_TRANSPORT;
    }

    if (s->timeout_ms > 0) {
        struct timeval tv;
        tv.tv_sec  = s->timeout_ms / 1000;
        tv.tv_usec = (s->timeout_ms % 1000) * 1000;
        setsockopt(s->sock_fd, SOL_SOCKET, SO_RCVTIMEO,
                   (const char *)&tv, (socklen_t)sizeof(tv));
        setsockopt(s->sock_fd, SOL_SOCKET, SO_SNDTIMEO,
                   (const char *)&tv, (socklen_t)sizeof(tv));
    }

    return THRIFT_STATUS_OK;
}

static thrift_status_t sock_close(void *self)
{
    thrift_socket_t *s = (thrift_socket_t *)self;
    if (s->sock_fd >= 0) {
#if defined(_WIN32) || defined(_WIN64)
        shutdown(s->sock_fd, SD_BOTH);
#else
        shutdown(s->sock_fd, SHUT_RDWR);
#endif
        thrift_close(s->sock_fd);
        s->sock_fd = THRIFT_INVALID_SOCKET;
    }
    return THRIFT_STATUS_OK;
}

static thrift_status_t sock_read(void *self,
                                 uint8_t *buf, size_t len,
                                 size_t *bytes_read)
{
    thrift_socket_t *s = (thrift_socket_t *)self;

    if (buf == NULL && len > 0)
        return THRIFT_STATUS_INVAL;
    if (len == 0) {
        *bytes_read = 0;
        return THRIFT_STATUS_OK;
    }
    if (s->sock_fd < 0)
        return THRIFT_STATUS_NOT_OPEN;

#if defined(_WIN32) || defined(_WIN64)
    int n = recv(s->sock_fd, (char *)buf, (unsigned int)len, 0);
#else
    ssize_t n = read(s->sock_fd, buf, len);
#endif

    // debug logging removed
    if (n <= 0) {
        *bytes_read = 0;
        return (n == 0) ? THRIFT_STATUS_EOF : THRIFT_STATUS_TRANSPORT;
    }

    *bytes_read = (size_t)n;
    return THRIFT_STATUS_OK;
}

static thrift_status_t sock_write(void *self,
                                  const uint8_t *buf, size_t len,
                                  size_t *bytes_written)
{
    thrift_socket_t *s = (thrift_socket_t *)self;

    if (buf == NULL && len > 0)
        return THRIFT_STATUS_INVAL;
    if (len == 0) {
        *bytes_written = 0;
        return THRIFT_STATUS_OK;
    }
    if (s->sock_fd < 0)
        return THRIFT_STATUS_NOT_OPEN;

#if defined(_WIN32) || defined(_WIN64)
    int n = send(s->sock_fd, (const char *)buf, (unsigned int)len, 0);
#else
    ssize_t n = write(s->sock_fd, buf, len);
#endif

    // debug logging removed
    if (n <= 0) {
        *bytes_written = 0;
        return (n == 0) ? THRIFT_STATUS_EOF : THRIFT_STATUS_TRANSPORT;
    }

    *bytes_written = (size_t)n;
    return THRIFT_STATUS_OK;
}

static thrift_status_t sock_flush(void *self)
{
    (void)self;
    return THRIFT_STATUS_OK;
}

static void sock_free(void *self)
{
    thrift_socket_t *s = (thrift_socket_t *)self;
    if (s->sock_fd >= 0) {
#if defined(_WIN32) || defined(_WIN64)
        shutdown(s->sock_fd, SD_BOTH);
#else
        shutdown(s->sock_fd, SHUT_RDWR);
#endif
        thrift_close(s->sock_fd);
    }
    free(s->host);
    free(s);
    thrift_sock_cleanup();
}

/* ------------------------------------------------------------------ */
/* Public API                                                          */
/* ------------------------------------------------------------------ */

thrift_status_t thrift_socket_new(const char *host, uint16_t port,
                                  thrift_transport_t **out)
{
    if (host == NULL || out == NULL)
        return THRIFT_STATUS_INVAL;

    thrift_socket_t *s = calloc(1, sizeof(*s));
    if (s == NULL)
        return THRIFT_STATUS_NOMEM;

    s->vtable      = &thrift_socket_vtable;
    s->sock_fd     = THRIFT_INVALID_SOCKET;
    s->host        = (char *)thrift_strdup(host);
    s->port        = port;
    s->timeout_ms  = 0;

    if (s->host == NULL) {
        free(s);
        return THRIFT_STATUS_NOMEM;
    }

    *out = (thrift_transport_t *)s;
    return THRIFT_STATUS_OK;
}

void thrift_socket_free(thrift_transport_t *t)
{
    thrift_transport_free(t);
}

void thrift_socket_set_timeout(thrift_transport_t *t, int ms)
{
    if (t == NULL)
        return;
    thrift_socket_t *s = (thrift_socket_t *)t;
    s->timeout_ms = ms;
}
