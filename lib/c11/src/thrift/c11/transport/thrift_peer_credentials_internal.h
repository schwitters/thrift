/* SPDX-License-Identifier: Apache-2.0 */
#ifndef THRIFT_PEER_CREDENTIALS_INTERNAL_H
#define THRIFT_PEER_CREDENTIALS_INTERNAL_H
#include <thrift/c11/transport/thrift_unix_socket.h>

/* Read the kernel-recorded peer identity of a connected Unix-domain stream
 * descriptor. Platform implementations: _linux.c (SO_PEERCRED) and _stub.c. */
enum thrift_status thrift_peer_credentials_native(int handle, struct thrift_peer_credentials *credentials);
#endif
