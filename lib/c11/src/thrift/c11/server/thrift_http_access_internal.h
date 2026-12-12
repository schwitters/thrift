/* SPDX-License-Identifier: Apache-2.0 */
#ifndef THRIFT_HTTP_ACCESS_INTERNAL_H
#define THRIFT_HTTP_ACCESS_INTERNAL_H
#include <thrift/c11/server/thrift_http_access.h>
#include <civetweb.h>

/* Owned copy of a policy; zero-initialized state is the default policy. */
struct thrift_http_access_state {
    char **origins;
    size_t origin_count;
    char **hosts;
    size_t host_count;
    bool require_origin;
    enum thrift_status (*authorize)(const struct thrift_http_request *, void *);
    void *context;
};
/* policy may be NULL. Rejects NULL/empty entries and entries with control
 * characters or spaces; on failure the state is left cleared. */
enum thrift_status thrift_http_access_copy(const struct thrift_http_access *policy,
                                           struct thrift_http_access_state *state);
void thrift_http_access_clear(struct thrift_http_access_state *state);
/* Returns 0 when the request is admitted, otherwise the HTTP status to answer
 * (400, 401 or 403). allowed_origin receives the request's Origin value when it
 * matched the allow-list (borrowed from the connection), else NULL. authenticate
 * false skips the authorize callback (CORS preflights carry no credentials). */
int thrift_http_access_check(const struct thrift_http_access_state *state,
                             struct mg_connection *connection, bool authenticate,
                             const char **allowed_origin);
#endif
