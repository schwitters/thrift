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

#ifndef THRIFT_TRANSPORT_FD_H
#define THRIFT_TRANSPORT_FD_H

#include "thrift/c_c11/thrift.h"
#include "thrift/c_c11/transport/thrift_transport.h"

/*
 * FD Transport — reads/writes from/to a POSIX file descriptor.
 *
 * Supports stdin/stdout, pipes, sockets, or any open file.
 * The transport does NOT close the fd on free — the caller manages
 * fd lifetime.
 *
 * Usage:
 *   thrift_transport_fd_new(STDIN_FILENO, &t);
 *   thrift_transport_fd_new(STDOUT_FILENO, &t);
 *   thrift_transport_fd_new(pipe_fds[1], &t);
 */

typedef struct thrift_transport_fd thrift_transport_fd_t;

struct thrift_transport_fd {
    const struct thrift_transport_vtable *vtable;
    int fd;
    int own_fd;  /* 1 = free() calls close() on fd during free */
};

thrift_status_t thrift_transport_fd_new(int fd,
                                        thrift_transport_t **out);

thrift_status_t thrift_transport_fd_new_owned(int fd,
                                              thrift_transport_t **out);

void thrift_transport_fd_free(thrift_transport_t *t);

#endif /* THRIFT_TRANSPORT_FD_H */
