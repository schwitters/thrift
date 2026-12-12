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

#ifndef THRIFT_TRANSPORT_H
#define THRIFT_TRANSPORT_H

#include <stdint.h>
#include <stddef.h>

#include "thrift/c_c11/thrift.h"

/*
 * Transport VTable — all concrete transports must provide these.
 * Uses void* self to avoid forward-declaration issues in MSVC.
 */
struct thrift_transport_vtable {
    thrift_status_t (*open)(void *self);
    thrift_status_t (*close)(void *self);
    thrift_status_t (*read)(void *self,
                            uint8_t *buf, size_t len,
                            size_t *bytes_read);
    thrift_status_t (*write)(void *self,
                             const uint8_t *buf, size_t len,
                             size_t *bytes_written);
    thrift_status_t (*flush)(void *self);
    void (*free)(void *self);
};

struct thrift_transport {
    const struct thrift_transport_vtable *vtable;
};

/*
 * Public API — narrow, explicit.
 * All functions validate preconditions and return thrift_status_t.
 */
thrift_status_t thrift_transport_open(thrift_transport_t *t);
thrift_status_t thrift_transport_close(thrift_transport_t *t);
thrift_status_t thrift_transport_read(thrift_transport_t *t,
                                      uint8_t *buf, size_t len,
                                      size_t *bytes_read);
thrift_status_t thrift_transport_read_all(thrift_transport_t *t,
                                          uint8_t *buf, size_t len,
                                          size_t *bytes_read);
thrift_status_t thrift_transport_write(thrift_transport_t *t,
                                       const uint8_t *buf, size_t len,
                                       size_t *bytes_written);
thrift_status_t thrift_transport_flush(thrift_transport_t *t);
void thrift_transport_free(thrift_transport_t *t);

#endif /* THRIFT_TRANSPORT_H */
