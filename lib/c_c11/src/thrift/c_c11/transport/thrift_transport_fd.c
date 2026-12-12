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

#include "thrift/c_c11/transport/thrift_transport_fd.h"

#include <errno.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <sys/uio.h>

/* ------------------------------------------------------------------ */
/* Forward declarations                                                */
/* ------------------------------------------------------------------ */

static int fd_open(void *self);
static int fd_close(void *self);
static int fd_read(void *self, uint8_t *buf, size_t len, size_t *nread);
static int fd_write(void *self, const uint8_t *buf, size_t len,
                    size_t *written);
static int fd_flush(void *self);
static void fd_free(void *self);

static const struct thrift_transport_vtable fd_vtable = {
    .open    = fd_open,
    .close   = fd_close,
    .read    = fd_read,
    .write   = fd_write,
    .flush   = fd_flush,
    .free    = fd_free,
};

/* ------------------------------------------------------------------ */
/* VTable implementations                                              */
/* ------------------------------------------------------------------ */

static int fd_open(void *self)
{
    (void)self;
    return 0; /* fd is always "open" once created */
}

static int fd_close(void *self)
{
    thrift_transport_fd_t *t = (thrift_transport_fd_t *)self;
    if (t->own_fd && t->fd >= 0) {
        close(t->fd);
    }
    t->fd = -1;
    return 0;
}

static int fd_read(void *self, uint8_t *buf, size_t len, size_t *nread)
{
    thrift_transport_fd_t *t = (thrift_transport_fd_t *)self;
    ssize_t n;
    size_t total = 0;

    while (total < len) {
        n = read(t->fd, buf + total, len - total);
        if (n < 0) {
            if (errno == EINTR)
                continue;
            return -1;
        }
        if (n == 0)
            break; /* EOF */
        total += (size_t)n;
    }

    *nread = total;
    return (int)total;
}

static int fd_write(void *self, const uint8_t *buf, size_t len,
                    size_t *written)
{
    thrift_transport_fd_t *t = (thrift_transport_fd_t *)self;
    ssize_t n;
    size_t total = 0;

    while (total < len) {
        n = write(t->fd, buf + total, len - total);
        if (n < 0) {
            if (errno == EINTR)
                continue;
            return -1;
        }
        if (n == 0)
            break;
        total += (size_t)n;
    }

    *written = total;
    return (int)total;
}

static int fd_flush(void *self)
{
    thrift_transport_fd_t *t = (thrift_transport_fd_t *)self;

    /* Sockets and pipes have no disk backing — write() is sufficient.
     * fsync() on sockets returns EINVAL on Linux, so detect sockets and
     * skip fsync for them. */
    {
        int sock_type = 0;
        socklen_t opt_len = sizeof(sock_type);
        if (getsockopt(t->fd, SOL_SOCKET, SO_TYPE,
                        &sock_type, &opt_len) == 0) {
            /* fd is a socket — nothing to flush */
            return 0;
        }
    }

    /* Regular file — ensure data is on disk */
    if (fsync(t->fd) < 0)
        return -1;
    return 0;
}

static void fd_free(void *self)
{
    thrift_transport_fd_t *t = (thrift_transport_fd_t *)self;
    if (t->own_fd && t->fd >= 0)
        close(t->fd);
    free(t);
}

/* ------------------------------------------------------------------ */
/* Public API                                                          */
/* ------------------------------------------------------------------ */

thrift_status_t thrift_transport_fd_new(int fd,
                                        thrift_transport_t **out)
{
    if (fd < 0 || out == NULL)
        return THRIFT_STATUS_INVAL;

    thrift_transport_fd_t *t = calloc(1, sizeof(*t));
    if (t == NULL)
        return THRIFT_STATUS_NOMEM;

    t->vtable    = &fd_vtable;
    t->fd        = fd;
    t->own_fd    = 0;

    *out = (thrift_transport_t *)t;
    return THRIFT_STATUS_OK;
}

thrift_status_t thrift_transport_fd_new_owned(int fd,
                                              thrift_transport_t **out)
{
    if (fd < 0 || out == NULL)
        return THRIFT_STATUS_INVAL;

    thrift_transport_fd_t *t = calloc(1, sizeof(*t));
    if (t == NULL)
        return THRIFT_STATUS_NOMEM;

    t->vtable    = &fd_vtable;
    t->fd        = fd;
    t->own_fd    = 1;

    *out = (thrift_transport_t *)t;
    return THRIFT_STATUS_OK;
}

void thrift_transport_fd_free(thrift_transport_t *t)
{
    if (t == NULL)
        return;
    thrift_transport_free(t);
}
