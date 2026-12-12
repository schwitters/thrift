/* SPDX-License-Identifier: Apache-2.0 */
#include "thrift_http_access_internal.h"
#include "../thrift_log_internal.h"
#include <stdlib.h>
#include <string.h>

enum { HTTP_BAD_REQUEST = 400, HTTP_UNAUTHORIZED = 401, HTTP_FORBIDDEN = 403, ACCESS_ENTRY_LIMIT = 256,
       ACCESS_VALUE_LIMIT = 2048 };

static char lower_ascii(char character)
{
    return character >= 'A' && character <= 'Z' ? (char)(character + ('a' - 'A')) : character;
}

static bool equals_ignore_case(const char *left, const char *right)
{
    while (*left && *right)
        if (lower_ascii(*left++) != lower_ascii(*right++))
            return false;
    return *left == *right;
}

static void free_list(char **list, size_t count)
{
    size_t index;
    if (!list)
        return;
    for (index = 0; index < count; ++index)
        free(list[index]);
    free(list);
}

static enum thrift_status copy_list(const char *const *source, size_t count, char ***out)
{
    char **list;
    size_t index;
    *out = NULL;
    if (!count)
        return THRIFT_OK;
    if (!source)
        return THRIFT_INVALID;
    if (count > ACCESS_ENTRY_LIMIT)
        return THRIFT_LIMIT;
    list = calloc(count, sizeof(*list));
    if (!list)
        return THRIFT_NOMEM;
    for (index = 0; index < count; ++index) {
        const char *entry = source[index];
        size_t size, position;
        enum thrift_status status = THRIFT_OK;
        if (!entry || !entry[0])
            status = THRIFT_INVALID;
        for (size = 0; status == THRIFT_OK && entry[size]; ++size)
            if (size == ACCESS_VALUE_LIMIT)
                status = THRIFT_LIMIT;
        for (position = 0; status == THRIFT_OK && position < size; ++position)
            if ((unsigned char)entry[position] <= ' ' || (unsigned char)entry[position] == 0x7f)
                status = THRIFT_INVALID;
        if (status == THRIFT_OK) {
            list[index] = malloc(size + 1);
            if (!list[index])
                status = THRIFT_NOMEM;
        }
        if (status != THRIFT_OK) {
            free_list(list, index);
            return status;
        }
        memcpy(list[index], entry, size + 1);
    }
    *out = list;
    return THRIFT_OK;
}

void thrift_http_access_clear(struct thrift_http_access_state *state)
{
    if (!state)
        return;
    free_list(state->origins, state->origin_count);
    free_list(state->hosts, state->host_count);
    memset(state, 0, sizeof(*state));
}

enum thrift_status thrift_http_access_copy(const struct thrift_http_access *policy,
                                           struct thrift_http_access_state *state)
{
    enum thrift_status status;
    if (!state)
        return THRIFT_INVALID;
    memset(state, 0, sizeof(*state));
    if (!policy)
        return THRIFT_OK;
    status = copy_list(policy->allowed_origins, policy->allowed_origin_count, &state->origins);
    if (status == THRIFT_OK) {
        state->origin_count = policy->allowed_origin_count;
        status = copy_list(policy->allowed_hosts, policy->allowed_host_count, &state->hosts);
    }
    if (status != THRIFT_OK) {
        thrift_http_access_clear(state);
        return status;
    }
    state->host_count = policy->allowed_host_count;
    state->require_origin = policy->require_origin;
    state->authorize = policy->authorize;
    state->context = policy->context;
    return THRIFT_OK;
}

/* A repeated security-relevant header is ambiguous between this server and any
 * intermediary, so it is rejected rather than resolved. */
static int single_header(const struct mg_request_info *info, const char *name, const char **value)
{
    int index, found = 0;
    *value = NULL;
    for (index = 0; index < info->num_headers; ++index) {
        if (!info->http_headers[index].name || !equals_ignore_case(info->http_headers[index].name, name))
            continue;
        if (++found > 1)
            return HTTP_BAD_REQUEST;
        *value = info->http_headers[index].value;
    }
    return 0;
}

static bool listed(char *const *list, size_t count, const char *value)
{
    size_t index;
    for (index = 0; index < count; ++index)
        if (equals_ignore_case(list[index], value))
            return true;
    return false;
}

static int rejected(int code, const char *reason)
{
    /* The reason is a fixed string: request content is never logged. */
    const struct thrift_log_event event = {
        THRIFT_LOG_WARNING, THRIFT_LOG_END, "http.access", THRIFT_PERMISSION_DENIED, 0, "http", code, reason
    };
    thrift_log_write(&event);
    return code;
}

int thrift_http_access_check(const struct thrift_http_access_state *state,
                             struct mg_connection *connection, bool authenticate,
                             const char **allowed_origin)
{
    const struct mg_request_info *info = mg_get_request_info(connection);
    struct thrift_http_request request = {0};
    const char *host = NULL, *origin = NULL, *authorization = NULL;
    if (allowed_origin)
        *allowed_origin = NULL;
    if (!state || !info)
        return HTTP_BAD_REQUEST;
    if (single_header(info, "Host", &host) || single_header(info, "Origin", &origin) ||
        single_header(info, "Authorization", &authorization))
        return rejected(HTTP_BAD_REQUEST, "request rejected: repeated Host, Origin or Authorization header");
    if (state->host_count && (!host || !listed(state->hosts, state->host_count, host)))
        return rejected(HTTP_FORBIDDEN, "request rejected: Host not allowed");
    if (origin) {
        if (!listed(state->origins, state->origin_count, origin))
            return rejected(HTTP_FORBIDDEN, "request rejected: Origin not allowed");
        if (allowed_origin)
            *allowed_origin = origin;
    } else if (state->require_origin) {
        return rejected(HTTP_FORBIDDEN, "request rejected: Origin required");
    }
    if (authenticate && state->authorize) {
        request.method = info->request_method;
        request.path = info->local_uri;
        request.host = host;
        request.origin = origin;
        request.authorization = authorization;
        request.remote_address = info->remote_addr;
        if (state->authorize(&request, state->context) != THRIFT_OK)
            return rejected(HTTP_UNAUTHORIZED, "request rejected: not authorized");
    }
    return 0;
}
