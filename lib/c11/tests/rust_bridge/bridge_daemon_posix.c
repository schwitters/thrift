/* SPDX-License-Identifier: Apache-2.0 */
/* C11 side of the Rust interoperability test: a "privileged" daemon that serves
 * one front-end connection on a filesystem Unix-domain socket with the Compact
 * protocol, either unframed or framed.
 *   bridge_daemon --server PATH buffered|framed ALLOWED_UID
 * Only peers with ALLOWED_UID may connect (SO_PEERCRED). Prints "READY" once
 * listening, then "CANCELLED <ids>" after the connection or "DENIED" if the
 * peer was rejected. */
#include "bridge_types.h"
#include <thrift/c11/server/thrift_simple_server.h>
#include <thrift/c11/transport/thrift_unix_socket.h>
#include <errno.h>
#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { MODE_ARGUMENT = 1, PATH_ARGUMENT = 2, FRAMING_ARGUMENT = 3, UID_ARGUMENT = 4,
       ARGUMENT_COUNT = 5, DECIMAL_BASE = 10,
       RPC_TIMEOUT_MS = 5000, MAX_FRAME_SIZE = 4 * 1024 * 1024,
       /* ping, execute (allowed), execute (denied), execute (large), cancel,
        * cancelled_count, shutdown (not installed), ping. Must match the client. */
       REQUEST_COUNT = 8, MAX_CANCELLED = 8, SUMMARY_SIZE = 256 };
static const char allowed_tool[] = "read_status";
static const char echo_tool[] = "echo_bytes";
static const char user_key[] = "user";

struct daemon_state {
    struct bridge_privileged_daemon_handler handler;
    int64_t cancelled[MAX_CANCELLED];
    size_t cancelled_count;
};

static bool bytes_equal(const struct thrift_bytes *bytes, const char *text)
{
    size_t length = strlen(text);
    return bytes->size == length && (!length || !memcmp(bytes->data, text, length));
}

static const struct thrift_bytes *metadata_value(const struct bridge_tool_call *call, const char *key)
{
    const struct thrift_bytes *keys = call->f_metadata.keys;
    const struct thrift_bytes *values = call->f_metadata.values;
    size_t index;
    if (!call->has_metadata)
        return NULL;
    for (index = 0; index < call->f_metadata.size; ++index)
        if (bytes_equal(&keys[index], key))
            return &values[index];
    return NULL;
}

static enum thrift_status ping(void *user_context, const struct bridge_privileged_daemon_ping_args *args,
                               struct bridge_privileged_daemon_ping_result *result)
{
    (void)user_context;
    (void)args;
    (void)result;
    return THRIFT_OK;
}

static enum thrift_status deny(const struct bridge_tool_call *call,
                               struct bridge_privileged_daemon_execute_result *result)
{
    enum thrift_status status;
    result->f_denied = bridge_permission_denied_new();
    if (!result->f_denied)
        return THRIFT_NOMEM;
    result->has_denied = true;
    status = bridge_permission_denied_set_tool(result->f_denied, call->f_tool.data, call->f_tool.size);
    if (status == THRIFT_OK)
        status = bridge_permission_denied_set_reason(result->f_denied, "tool not allowed", strlen("tool not allowed"));
    return status;
}

/* Summarize what arrived so the client can verify every field crossed the wire:
 * "ok:<tool>:<user>:<scope count>:<argument bytes>". */
static enum thrift_status summarize(const struct bridge_tool_call *call, struct bridge_tool_result *value)
{
    char summary[SUMMARY_SIZE];
    const struct thrift_bytes *user = metadata_value(call, user_key);
    int length = snprintf(summary, sizeof(summary), "ok:%.*s:%.*s:%zu:%zu",
        (int)call->f_tool.size, (const char *)call->f_tool.data,
        user ? (int)user->size : 0, user ? (const char *)user->data : "",
        call->has_scopes ? call->f_scopes.size : (size_t)0, call->f_arguments_json.size);
    if (length < 0 || (size_t)length >= sizeof(summary))
        return THRIFT_LIMIT;
    return bridge_tool_result_set_content_json(value, summary, (size_t)length);
}

static enum thrift_status execute(void *user_context, const struct bridge_privileged_daemon_execute_args *args,
                                  struct bridge_privileged_daemon_execute_result *result)
{
    const struct bridge_tool_call *call = args->f_call;
    struct bridge_tool_result *value;
    enum thrift_status status;
    (void)user_context;
    if (!bytes_equal(&call->f_tool, allowed_tool) && !bytes_equal(&call->f_tool, echo_tool))
        return deny(call, result);
    value = bridge_tool_result_new();
    if (!value)
        return THRIFT_NOMEM;
    result->f_success = value;
    result->has_success = true;
    status = bridge_tool_result_set_request_id(value, call->f_request_id);
    if (status == THRIFT_OK)
        status = bridge_tool_result_set_outcome(value, BRIDGE_OUTCOME_COMPLETED);
    if (status == THRIFT_OK)
        status = bridge_tool_result_set_exit_code(value, 0);
    if (status == THRIFT_OK && bytes_equal(&call->f_tool, echo_tool))
        status = bridge_tool_result_set_content_json(value, call->f_arguments_json.data, call->f_arguments_json.size);
    else if (status == THRIFT_OK)
        status = summarize(call, value);
    return status;
}

static enum thrift_status cancel(void *user_context, const struct bridge_privileged_daemon_cancel_args *args,
                                 struct bridge_privileged_daemon_cancel_result *result)
{
    struct daemon_state *state = user_context;
    (void)result;
    if (state->cancelled_count >= MAX_CANCELLED)
        return THRIFT_LIMIT;
    state->cancelled[state->cancelled_count++] = args->f_request_id;
    return THRIFT_OK;
}

static enum thrift_status cancelled_count(void *user_context,
    const struct bridge_privileged_daemon_cancelled_count_args *args,
    struct bridge_privileged_daemon_cancelled_count_result *result)
{
    struct daemon_state *state = user_context;
    (void)args;
    result->f_success = (int64_t)state->cancelled_count;
    result->has_success = true;
    return THRIFT_OK;
}

static enum thrift_status parse_uid(const char *text, uint32_t *uid)
{
    char *end = NULL;
    unsigned long value;
    errno = 0;
    value = strtoul(text, &end, DECIMAL_BASE);
    if (errno || !end || end == text || *end || value > UINT32_MAX)
        return THRIFT_INVALID;
    *uid = (uint32_t)value;
    return THRIFT_OK;
}

static enum thrift_status process(struct thrift_protocol *protocol, void *context)
{
    struct daemon_state *state = context;
    return bridge_privileged_daemon_process(protocol, &state->handler);
}

int main(int argc, char **argv)
{
    struct daemon_state state = {{0}, {0}, 0};
    struct thrift_socket *listener = NULL;
    struct thrift_peer_policy policy = {0};
    uint32_t allowed_uid = 0;
    enum thrift_status status, close_status;
    bool framed;
    size_t index;
    if (argc != ARGUMENT_COUNT || strcmp(argv[MODE_ARGUMENT], "--server"))
        return EXIT_FAILURE;
    if (!strcmp(argv[FRAMING_ARGUMENT], "framed"))
        framed = true;
    else if (!strcmp(argv[FRAMING_ARGUMENT], "buffered"))
        framed = false;
    else
        return EXIT_FAILURE;
    if (parse_uid(argv[UID_ARGUMENT], &allowed_uid) != THRIFT_OK)
        return EXIT_FAILURE;
    policy.uids = &allowed_uid;
    policy.uid_count = 1;
    state.handler.user_context = &state;
    state.handler.f_ping = ping;
    state.handler.f_execute = execute;
    state.handler.f_cancel = cancel;
    state.handler.f_cancelled_count = cancelled_count;
    /* f_shutdown stays NULL: the client must receive an application exception. */
    status = thrift_socket_listen_unix(argv[PATH_ARGUMENT], &listener);
    if (status == THRIFT_OK)
        status = thrift_socket_set_peer_policy(listener, &policy);
    if (status == THRIFT_OK && (puts("READY") == EOF || fflush(stdout) != 0))
        status = THRIFT_IO;
    if (status == THRIFT_OK && framed)
        status = thrift_server_serve_framed(listener, process, &state, REQUEST_COUNT,
                                            RPC_TIMEOUT_MS, THRIFT_COMPACT, MAX_FRAME_SIZE);
    else if (status == THRIFT_OK)
        status = thrift_server_serve_kind(listener, process, &state, REQUEST_COUNT,
                                          RPC_TIMEOUT_MS, THRIFT_COMPACT);
    close_status = thrift_socket_close(listener);
    if (status == THRIFT_PERMISSION_DENIED) {
        /* Report the rejection; a real daemon would log it and accept again. */
        if (puts("DENIED") == EOF)
            status = THRIFT_IO;
        return status == THRIFT_IO || close_status != THRIFT_OK ? EXIT_FAILURE : EXIT_SUCCESS;
    }
    if (status == THRIFT_OK)
        status = close_status;
    if (status == THRIFT_OK && fputs("CANCELLED", stdout) == EOF)
        status = THRIFT_IO;
    for (index = 0; status == THRIFT_OK && index < state.cancelled_count; ++index)
        if (printf(" %" PRId64, state.cancelled[index]) < 0)
            status = THRIFT_IO;
    if (status == THRIFT_OK && putchar('\n') == EOF)
        status = THRIFT_IO;
    if (status != THRIFT_OK)
        fprintf(stderr, "bridge daemon failed: status %d\n", (int)status);
    return status == THRIFT_OK ? EXIT_SUCCESS : EXIT_FAILURE;
}
