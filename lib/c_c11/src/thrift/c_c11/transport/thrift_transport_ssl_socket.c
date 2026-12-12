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

#include "thrift/c_c11/transport/thrift_transport_ssl_socket.h"

#include <errno.h>
#include <fcntl.h>
#include <string.h>
#include <stdio.h>

#include <openssl/err.h>

#if defined(_WIN32) || defined(_WIN64)
#include <ws2tcpip.h>
#define thrift_close(s) closesocket(s)
#define thrift_strdup _strdup
#define THRIFT_INVALID_SOCKET INVALID_SOCKET
#else
#include <sys/types.h>
#include <sys/time.h>
#include <sys/select.h>
#include <netinet/in.h>
#include <netinet/tcp.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <netdb.h>
#define thrift_close(s) close(s)
#define thrift_strdup strdup
#define THRIFT_INVALID_SOCKET ((thrift_sock_t)(-1))
#endif

/* ------------------------------------------------------------------ */
/* Forward declarations                                                */
/* ------------------------------------------------------------------ */

static thrift_status_t ssl_open(void *self);
static thrift_status_t ssl_close(void *self);
static thrift_status_t ssl_read(void *self,
                                uint8_t *buf, size_t len,
                                size_t *bytes_read);
static thrift_status_t ssl_write(void *self,
                                 const uint8_t *buf, size_t len,
                                 size_t *bytes_written);
static thrift_status_t ssl_flush(void *self);
static void            ssl_free(void *self);

static const struct thrift_transport_vtable ssl_vtable = {
    .open    = ssl_open,
    .close   = ssl_close,
    .read    = ssl_read,
    .write   = ssl_write,
    .flush   = ssl_flush,
    .free    = ssl_free,
};

/* ------------------------------------------------------------------ */
/* Helpers                                                             */
/* ------------------------------------------------------------------ */

static int sock_set_nonblock(thrift_sock_t fd, int on)
{
#if defined(_WIN32) || defined(_WIN64)
    ulong arg = (on ? 1UL : 0UL);
    return ioctlsocket(fd, FIONBIO, &arg);
#else
    int flags = fcntl(fd, F_GETFL, 0);
    if (flags < 0)
        return -1;
    return fcntl(fd, F_SETFL, on ? (flags | O_NONBLOCK) : (flags & ~O_NONBLOCK));
#endif
}

static int send_all(thrift_sock_t fd, const uint8_t *buf, size_t len)
{
    size_t total = 0;
    while (total < len) {
#if defined(_WIN32) || defined(_WIN64)
        int n = (int)send(fd, (const char *)(buf + total),
                          (unsigned int)(len - total), 0);
        if (n < 0)
            return -1;
#else
        ssize_t n = write(fd, buf + total, len - total);
        if (n < 0) {
            if (errno == EINTR)
                continue;
            return -1;
        }
        if (n == 0)
            break;
#endif
        total += (size_t)n;
    }
    return 0;
}

/* Perform the SSL handshake (connect or accept) using BIO pairs
 * for non-blocking I/O.  Returns 0 on success, -1 on error. */
static int do_handshake(thrift_transport_ssl_socket_t *s)
{
    int rc;
    BIO *rbio, *wbio;

    /* Set up BIO pair for non-blocking I/O during handshake */
    rbio = BIO_new(BIO_s_mem());
    wbio = BIO_new(BIO_s_mem());
    if (!rbio || !wbio) {
        BIO_free(rbio);
        BIO_free(wbio);
        return -1;
    }

    /* Create SSL object and attach BIOs */
    s->ssl = SSL_new(s->ctx);
    if (!s->ssl) {
        BIO_free(rbio);
        BIO_free(wbio);
        return -1;
    }

    SSL_set_bio(s->ssl, rbio, wbio);  /* SSL takes ownership */

    if (s->is_server) {
        SSL_set_accept_state(s->ssl);
    }

    /* Switch socket to non-blocking for handshake */
    sock_set_nonblock(s->sock_fd, 1);

    do {
        rc = (s->is_server) ? SSL_accept(s->ssl) : SSL_connect(s->ssl);
        if (rc <= 0) {
            int err = SSL_get_error(s->ssl, rc);

            if (err == SSL_ERROR_WANT_READ) {
                /* Flush any pending data from SSL write BIO to socket */
                wbio = SSL_get_wbio(s->ssl);
                int wlen = BIO_pending(wbio);
                if (wlen > 0) {
                    uint8_t tmp[256];
                    while ((wlen = BIO_pending(wbio)) > 0) {
                        int n = BIO_read(wbio, tmp,
                                         wlen > (int)sizeof(tmp)
                                             ? (int)sizeof(tmp) : wlen);
                        if (n <= 0)
                            break;
                        if (send_all(s->sock_fd, tmp, (size_t)n) < 0) {
                            sock_set_nonblock(s->sock_fd, 0);
                            return -1;
                        }
                    }
                }
                /* Wait for data on socket */
                fd_set rfds;
                struct timeval tv;
                FD_ZERO(&rfds);
                FD_SET(s->sock_fd, &rfds);
                tv.tv_sec  = 5;
                tv.tv_usec = 0;
                if (select(s->sock_fd + 1, &rfds, NULL, NULL, &tv) <= 0)
                    return -1;
                /* Drain any available data into read BIO */
                rbio = SSL_get_rbio(s->ssl);
                uint8_t tmp[256];
                int n = recv(s->sock_fd, tmp, sizeof(tmp), 0);
                if (n > 0)
                    BIO_write(rbio, tmp, n);
            }
            else if (err == SSL_ERROR_WANT_WRITE) {
                wbio = SSL_get_wbio(s->ssl);
                /* Flush pending data */
                int wlen = BIO_pending(wbio);
                if (wlen > 0) {
                    uint8_t tmp[256];
                    while ((wlen = BIO_pending(wbio)) > 0) {
                        int n = BIO_read(wbio, tmp,
                                         wlen > (int)sizeof(tmp)
                                             ? (int)sizeof(tmp) : wlen);
                        if (n <= 0)
                            break;
                        if (send_all(s->sock_fd, tmp, (size_t)n) < 0) {
                            sock_set_nonblock(s->sock_fd, 0);
                            return -1;
                        }
                    }
                }
                /* Wait for socket to be writable */
                fd_set wfds;
                struct timeval tv;
                FD_ZERO(&wfds);
                FD_SET(s->sock_fd, &wfds);
                tv.tv_sec  = 5;
                tv.tv_usec = 0;
                if (select(s->sock_fd + 1, NULL, &wfds, NULL, &tv) <= 0)
                    return -1;
            }
            else {
                /* Real error */
                return -1;
            }
        }
    } while (rc <= 0);

    /* Switch socket back to blocking */
    sock_set_nonblock(s->sock_fd, 0);

    s->connected = 1;
    return 0;
}

/* ------------------------------------------------------------------ */
/* VTable implementations                                              */
/* ------------------------------------------------------------------ */

static thrift_status_t ssl_open(void *self)
{
    thrift_transport_ssl_socket_t *s =
        (thrift_transport_ssl_socket_t *)self;

    if (s->sock_fd >= 0)
        return THRIFT_STATUS_OK;

    /* Create socket */
    s->sock_fd = (thrift_sock_t)socket(AF_INET, SOCK_STREAM, IPPROTO_TCP);
    if (s->sock_fd < 0)
        return THRIFT_STATUS_TRANSPORT;

    if (s->is_server) {
        /* Server mode: bind + listen */
        struct sockaddr_in addr;
        const char *bind_host = s->host ? s->host : "0.0.0.0";
        struct addrinfo *result = NULL;

        memset(&addr, 0, sizeof(addr));
        addr.sin_family      = AF_INET;
        addr.sin_port        = s->port;

        int rc = getaddrinfo(bind_host, NULL, NULL, &result);
        if (rc != 0) {
            thrift_close(s->sock_fd);
            s->sock_fd = THRIFT_INVALID_SOCKET;
            return THRIFT_STATUS_TRANSPORT;
        }

        if (result && result->ai_family == AF_INET) {
            memcpy(&addr, result->ai_addr, result->ai_addrlen);
        } else {
            addr.sin_addr.s_addr = htonl(INADDR_ANY);
        }
        freeaddrinfo(result);

        int opt = 1;
        setsockopt(s->sock_fd, SOL_SOCKET, SO_REUSEADDR,
                   (const char *)&opt, (socklen_t)sizeof(opt));

        if (bind(s->sock_fd, (const struct sockaddr *)&addr,
                 (socklen_t)sizeof(addr)) < 0) {
            thrift_close(s->sock_fd);
            s->sock_fd = THRIFT_INVALID_SOCKET;
            return THRIFT_STATUS_TRANSPORT;
        }

        if (listen(s->sock_fd, SOMAXCONN) < 0) {
            thrift_close(s->sock_fd);
            s->sock_fd = THRIFT_INVALID_SOCKET;
            return THRIFT_STATUS_TRANSPORT;
        }
    } else {
        /* Client mode: connect */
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
    }

    /* Perform SSL handshake */
    if (do_handshake(s) < 0)
        return THRIFT_STATUS_TRANSPORT;

    return THRIFT_STATUS_OK;
}

static thrift_status_t ssl_close(void *self)
{
    thrift_transport_ssl_socket_t *s =
        (thrift_transport_ssl_socket_t *)self;

    if (s->ssl) {
        SSL_shutdown(s->ssl);
        SSL_free(s->ssl);
        s->ssl = NULL;
    }
    s->connected = 0;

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

static thrift_status_t ssl_read(void *self,
                                uint8_t *buf, size_t len,
                                size_t *bytes_read)
{
    thrift_transport_ssl_socket_t *s =
        (thrift_transport_ssl_socket_t *)self;

    if (buf == NULL && len > 0)
        return THRIFT_STATUS_INVAL;
    if (len == 0) {
        *bytes_read = 0;
        return THRIFT_STATUS_OK;
    }
    if (!s->connected || s->sock_fd < 0)
        return THRIFT_STATUS_NOT_OPEN;

    int total = 0;
    int retry_count = 0;

    while ((size_t)total < len) {
        int remaining = (int)(len - (size_t)total);
        int n = SSL_read(s->ssl, buf + total, remaining);

        if (n > 0) {
            total += n;
            retry_count = 0;
            continue;
        }

        int err = SSL_get_error(s->ssl, n);

        if (err == SSL_ERROR_ZERO_RETURN)
            break;  /* EOF */

         if (err == SSL_ERROR_WANT_READ) {
            /* Non-blocking: retry with limited backoff */
            if (retry_count++ < 10) {
                fd_set rfds;
                struct timeval tv;
                FD_ZERO(&rfds);
                FD_SET(s->sock_fd, &rfds);
                tv.tv_sec  = 0;
                tv.tv_usec = 100;
                select(s->sock_fd + 1, &rfds, NULL, NULL, &tv);
                continue;
            }
            break;
        }

        /* Real error */
        break;
    }

    *bytes_read = (size_t)total;
    return (total > 0) ? THRIFT_STATUS_OK : THRIFT_STATUS_EOF;
}

static thrift_status_t ssl_write(void *self,
                                 const uint8_t *buf, size_t len,
                                 size_t *bytes_written)
{
    thrift_transport_ssl_socket_t *s =
        (thrift_transport_ssl_socket_t *)self;

    if (buf == NULL && len > 0)
        return THRIFT_STATUS_INVAL;
    if (len == 0) {
        *bytes_written = 0;
        return THRIFT_STATUS_OK;
    }
    if (!s->connected || s->sock_fd < 0)
        return THRIFT_STATUS_NOT_OPEN;

    int total = 0;
    int retry_count = 0;

    while (total < (int)len) {
        int remaining = (int)(len - total);
        int n = SSL_write(s->ssl, buf + total, remaining);

        if (n > 0) {
            total += n;
            retry_count = 0;
            continue;
        }

        int err = SSL_get_error(s->ssl, n);

       if (err == SSL_ERROR_WANT_WRITE) {
            /* Non-blocking: retry with limited backoff */
            if (retry_count++ < 10) {
                fd_set wfds;
                struct timeval tv;
                FD_ZERO(&wfds);
                FD_SET(s->sock_fd, &wfds);
                tv.tv_sec  = 0;
                tv.tv_usec = 100;
                select(s->sock_fd + 1, NULL, &wfds, NULL, &tv);
                continue;
            }
            break;
        }

        if (err == SSL_ERROR_WANT_READ) {
            /* OpenSSL needs to read something (e.g. alert) */
            retry_count = 0;
            continue;
        }

        /* Real error */
        break;
    }

    *bytes_written = (size_t)total;
    return (total > 0) ? THRIFT_STATUS_OK : THRIFT_STATUS_EOF;
}

static thrift_status_t ssl_flush(void *self)
{
    (void)self;
    return THRIFT_STATUS_OK;
}

static void ssl_free(void *self)
{
    thrift_transport_ssl_socket_t *s =
        (thrift_transport_ssl_socket_t *)self;

    if (s->ssl) {
        SSL_free(s->ssl);
        s->ssl = NULL;
    }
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
}

/* ------------------------------------------------------------------ */
/* Public API                                                          */
/* ------------------------------------------------------------------ */

thrift_status_t thrift_transport_ssl_socket_new_client(
    const char *host, uint16_t port,
    thrift_transport_ssl_socket_t **out)
{
    if (host == NULL || out == NULL)
        return THRIFT_STATUS_INVAL;

    thrift_transport_ssl_socket_t *s =
        calloc(1, sizeof(*s));
    if (s == NULL)
        return THRIFT_STATUS_NOMEM;

    s->vtable              = &ssl_vtable;
    s->sock_fd             = THRIFT_INVALID_SOCKET;
    s->is_server           = 0;
    s->host                = (char *)thrift_strdup(host);
    s->port                = port;
    s->timeout_ms          = 0;
    s->connected           = 0;
    s->allow_selfsigned    = 0;
    s->ssl                 = NULL;

    if (s->host == NULL) {
        free(s);
        return THRIFT_STATUS_NOMEM;
    }

    /* Create default SSL context */
    SSL_CTX *ctx = SSL_CTX_new(TLS_client_method());
    if (!ctx) {
        free(s->host);
        free(s);
        return THRIFT_STATUS_INTERNAL;
    }
    s->ctx = ctx;

    *out = s;
    return THRIFT_STATUS_OK;
}

thrift_status_t thrift_transport_ssl_socket_new_server(
    const char *host, uint16_t port,
    thrift_transport_ssl_socket_t **out)
{
    if (out == NULL)
        return THRIFT_STATUS_INVAL;

    thrift_transport_ssl_socket_t *s =
        calloc(1, sizeof(*s));
    if (s == NULL)
        return THRIFT_STATUS_NOMEM;

    s->vtable              = &ssl_vtable;
    s->sock_fd             = THRIFT_INVALID_SOCKET;
    s->is_server           = 1;
    s->host                = NULL;
    s->port                = port;
    s->timeout_ms          = 0;
    s->connected           = 0;
    s->allow_selfsigned    = 0;
    s->ssl                 = NULL;

    if (host != NULL) {
        s->host = (char *)thrift_strdup(host);
        if (s->host == NULL) {
            free(s);
            return THRIFT_STATUS_NOMEM;
        }
    }

    /* Create default SSL context */
    SSL_CTX *ctx = SSL_CTX_new(TLS_server_method());
    if (!ctx) {
        free(s->host);
        free(s);
        return THRIFT_STATUS_INTERNAL;
    }
    s->ctx = ctx;

    *out = s;
    return THRIFT_STATUS_OK;
}

void thrift_transport_ssl_socket_free(thrift_transport_t *t)
{
    if (t == NULL)
        return;
    thrift_transport_ssl_socket_t *s =
        (thrift_transport_ssl_socket_t *)t;
    if (s->ssl)
        SSL_free(s->ssl);
    if (s->ctx)
        SSL_CTX_free(s->ctx);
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
}

thrift_status_t thrift_transport_ssl_socket_accept(
    thrift_transport_t *server_transport,
    thrift_transport_t **client_out)
{
    if (server_transport == NULL || client_out == NULL)
        return THRIFT_STATUS_INVAL;

    thrift_transport_ssl_socket_t *ss =
        (thrift_transport_ssl_socket_t *)server_transport;

    if (ss->sock_fd < 0)
        return THRIFT_STATUS_NOT_OPEN;

    thrift_sock_t client_fd = THRIFT_INVALID_SOCKET;
    struct sockaddr_in addr;
    socklen_t addr_len = sizeof(addr);

    client_fd = (thrift_sock_t)accept(ss->sock_fd,
                                      (struct sockaddr *)&addr,
                                      &addr_len);
    if (client_fd < 0)
        return THRIFT_STATUS_TRANSPORT;

    /* Create a client SSL socket for the accepted connection */
    char host_str[INET_ADDRSTRLEN];
    const char *ip = inet_ntop(AF_INET, &addr.sin_addr, host_str,
                               sizeof(host_str));
    if (ip == NULL) {
        thrift_close(client_fd);
        return THRIFT_STATUS_TRANSPORT;
    }

    uint16_t client_port = (uint16_t)ntohs(addr.sin_port);

    thrift_transport_ssl_socket_t *cs =
        calloc(1, sizeof(*cs));
    if (cs == NULL) {
        thrift_close(client_fd);
        return THRIFT_STATUS_NOMEM;
    }

    cs->vtable             = &ssl_vtable;
    cs->sock_fd            = client_fd;
    cs->is_server          = 0;
    cs->host               = thrift_strdup(host_str);
    cs->port               = client_port;
    cs->timeout_ms         = 0;
    cs->connected          = 0;
    cs->allow_selfsigned   = 0;
    cs->ssl                = NULL;

    if (cs->host == NULL) {
        thrift_close(client_fd);
        free(cs);
        return THRIFT_STATUS_NOMEM;
    }

    cs->ctx = SSL_CTX_new(TLS_client_method());
    if (!cs->ctx) {
        free(cs->host);
        thrift_close(client_fd);
        free(cs);
        return THRIFT_STATUS_INTERNAL;
    }

    *client_out = (thrift_transport_t *)cs;
    return THRIFT_STATUS_OK;
}

void thrift_transport_ssl_socket_set_timeout(
    thrift_transport_t *t, int ms)
{
    if (t == NULL)
        return;
    thrift_transport_ssl_socket_t *s =
        (thrift_transport_ssl_socket_t *)t;
    s->timeout_ms = ms;
}
