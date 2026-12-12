/* SPDX-License-Identifier: Apache-2.0 */
/* POSIX systems without a supported peer-credential query fail cleanly. */
#include "thrift_peer_credentials_internal.h"

enum thrift_status thrift_peer_credentials_native(int handle, struct thrift_peer_credentials *credentials)
{
    (void)handle;
    (void)credentials;
    return THRIFT_IO;
}
