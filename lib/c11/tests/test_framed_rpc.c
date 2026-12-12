/* SPDX-License-Identifier: Apache-2.0 */
/* Generated RPC endpoints over framed TCP, driven by test_framed_rpc.py.
 *   --server PROTOCOL [SERVICE]       listen on loopback, print "READY <port>"
 *   --client PORT PROTOCOL [SERVICE]  perform REQUEST_COUNT calls, print results
 *   --serve-until-eof PROTOCOL raw|framed
 *       accept one connection with an own accept loop step and serve it with
 *       thrift_server_serve_connection() until the client closes; print "SERVED" */
#include "fixture_types.h"
#include <thrift/c11/processor/thrift_multiplexed_processor.h>
#include <thrift/c11/protocol/thrift_multiplexed_protocol.h>
#include <thrift/c11/server/thrift_simple_server.h>
#include <thrift/c11/transport/thrift_framed_transport.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { MODE_ARGUMENT = 1, SERVER_PROTOCOL_ARGUMENT = 2, SERVER_SERVICE_ARGUMENT = 3,
       CLIENT_PORT_ARGUMENT = 2, CLIENT_PROTOCOL_ARGUMENT = 3, CLIENT_SERVICE_ARGUMENT = 4,
       SERVER_MIN_ARGUMENTS = 3, CLIENT_MIN_ARGUMENTS = 4, DECIMAL_BASE = 10,
       EOF_FRAMING_ARGUMENT = 3, EOF_ARGUMENTS = 4, SERVE_UNTIL_EOF = 0,
       RPC_TIMEOUT_MS = 3000, REQUEST_COUNT = 2, REQUEST_SEQUENCE = 7,
       REQUEST_VALUE = 42, MAX_FRAME_SIZE = 1024 * 1024 };
static const char loopback[] = "127.0.0.1";

struct server_context {
    struct test_base_handler handler;
    const char *service_name;
};

static enum thrift_status inherited(void *user_context,
    const struct test_base_inherited_args *args,
    struct test_base_inherited_result *result)
{
    (void)user_context;
    result->f_success = args->f_value;
    result->has_success = true;
    return THRIFT_OK;
}

static enum thrift_status process(struct thrift_protocol *protocol, void *context)
{
    struct server_context *server = context;
    if (server->service_name) {
        struct thrift_service service = test_base_service(&server->handler);
        service.name = server->service_name;
        return thrift_multiplexed_process(protocol, &service, 1, NULL);
    }
    return test_base_process(protocol, &server->handler);
}

static enum thrift_status parse_kind(const char *text, enum thrift_protocol_kind *kind)
{
    if (!strcmp(text, "binary"))
        *kind = THRIFT_BINARY;
    else if (!strcmp(text, "compact"))
        *kind = THRIFT_COMPACT;
    else
        return THRIFT_INVALID;
    return THRIFT_OK;
}

static enum thrift_status parse_port(const char *text, uint16_t *port)
{
    char *end = NULL;
    unsigned long value;
    errno = 0;
    value = strtoul(text, &end, DECIMAL_BASE);
    if (errno || !end || *end || !value || value > UINT16_MAX)
        return THRIFT_INVALID;
    *port = (uint16_t)value;
    return THRIFT_OK;
}

static enum thrift_status serve(int argc, char **argv)
{
    struct server_context server = {{NULL, inherited}, NULL};
    struct thrift_socket *listener = NULL;
    enum thrift_protocol_kind kind;
    enum thrift_status status, close_status;
    uint16_t port = 0;
    if (argc > SERVER_MIN_ARGUMENTS + 1)
        return THRIFT_INVALID;
    status = parse_kind(argv[SERVER_PROTOCOL_ARGUMENT], &kind);
    if (status != THRIFT_OK)
        return status;
    if (argc > SERVER_MIN_ARGUMENTS)
        server.service_name = argv[SERVER_SERVICE_ARGUMENT];
    status = thrift_socket_listen(loopback, 0, &listener);
    if (status == THRIFT_OK)
        status = thrift_socket_port(listener, &port);
    if (status == THRIFT_OK && (printf("READY %u\n", (unsigned)port) < 0 || fflush(stdout) != 0))
        status = THRIFT_IO;
    if (status == THRIFT_OK)
        status = thrift_server_serve_framed(listener, process, &server, REQUEST_COUNT,
                                            RPC_TIMEOUT_MS, kind, MAX_FRAME_SIZE);
    close_status = thrift_socket_close(listener);
    return status == THRIFT_OK ? close_status : status;
}

static enum thrift_status serve_until_eof(char **argv)
{
    struct server_context server = {{NULL, inherited}, NULL};
    struct thrift_socket *listener = NULL, *client = NULL;
    enum thrift_protocol_kind kind;
    enum thrift_status status, close_status;
    size_t max_frame_size;
    uint16_t port = 0;
    status = parse_kind(argv[SERVER_PROTOCOL_ARGUMENT], &kind);
    if (status != THRIFT_OK)
        return status;
    if (!strcmp(argv[EOF_FRAMING_ARGUMENT], "framed"))
        max_frame_size = MAX_FRAME_SIZE;
    else if (!strcmp(argv[EOF_FRAMING_ARGUMENT], "raw"))
        max_frame_size = 0;
    else
        return THRIFT_INVALID;
    status = thrift_socket_listen(loopback, 0, &listener);
    if (status == THRIFT_OK)
        status = thrift_socket_port(listener, &port);
    if (status == THRIFT_OK && (printf("READY %u\n", (unsigned)port) < 0 || fflush(stdout) != 0))
        status = THRIFT_IO;
    if (status == THRIFT_OK)
        status = thrift_socket_accept(listener, &client);
    if (status == THRIFT_OK)
        status = thrift_server_serve_connection(client, process, &server, SERVE_UNTIL_EOF,
                                                RPC_TIMEOUT_MS, kind, max_frame_size);
    close_status = thrift_socket_close(client);
    if (status == THRIFT_OK)
        status = close_status;
    close_status = thrift_socket_close(listener);
    if (status == THRIFT_OK)
        status = close_status;
    if (status == THRIFT_OK && puts("SERVED") == EOF)
        status = THRIFT_IO;
    return status;
}

static enum thrift_status call(int argc, char **argv)
{
    struct thrift_socket *socket_value = NULL;
    struct thrift_framed *framed = NULL;
    struct thrift_transport transport = {0};
    struct thrift_protocol protocol;
    enum thrift_protocol_kind kind;
    enum thrift_status status, close_status;
    const char *service_name = NULL;
    uint16_t port = 0;
    int request;
    if (argc > CLIENT_MIN_ARGUMENTS + 1)
        return THRIFT_INVALID;
    status = parse_port(argv[CLIENT_PORT_ARGUMENT], &port);
    if (status == THRIFT_OK)
        status = parse_kind(argv[CLIENT_PROTOCOL_ARGUMENT], &kind);
    if (status != THRIFT_OK)
        return status;
    if (argc > CLIENT_MIN_ARGUMENTS)
        service_name = argv[CLIENT_SERVICE_ARGUMENT];
    status = thrift_socket_connect(loopback, port, &socket_value);
    if (status == THRIFT_OK)
        status = thrift_socket_timeout(socket_value, RPC_TIMEOUT_MS);
    if (status == THRIFT_OK)
        status = thrift_socket_transport(socket_value, &transport);
    if (status == THRIFT_OK)
        status = thrift_framed_create(transport, MAX_FRAME_SIZE, &framed, &transport);
    if (status == THRIFT_OK) {
        if (service_name)
            status = thrift_multiplexed_protocol_init(&protocol, transport, kind, service_name);
        else
            status = thrift_protocol_init_kind(&protocol, transport, kind);
    }
    /* Several calls on one connection exercise consecutive frames. */
    for (request = 0; status == THRIFT_OK && request < REQUEST_COUNT; ++request) {
        struct test_base_inherited_args args = {0};
        struct test_base_inherited_result result = {0};
        args.f_value = REQUEST_VALUE + request;
        status = test_base_inherited_call(&protocol, REQUEST_SEQUENCE + request, &args, &result);
        if (status == THRIFT_OK && (!result.has_success || result.f_success != args.f_value))
            status = THRIFT_PROTOCOL;
        if (status == THRIFT_OK && printf("RESULT %d\n", (int)result.f_success) < 0)
            status = THRIFT_IO;
        test_base_inherited_result_clear(&result);
    }
    thrift_framed_destroy(framed);
    close_status = thrift_socket_close(socket_value);
    return status == THRIFT_OK ? close_status : status;
}

int main(int argc, char **argv)
{
    enum thrift_status status = THRIFT_INVALID;
    if (argc >= SERVER_MIN_ARGUMENTS && !strcmp(argv[MODE_ARGUMENT], "--server"))
        status = serve(argc, argv);
    else if (argc >= CLIENT_MIN_ARGUMENTS && !strcmp(argv[MODE_ARGUMENT], "--client"))
        status = call(argc, argv);
    else if (argc == EOF_ARGUMENTS && !strcmp(argv[MODE_ARGUMENT], "--serve-until-eof"))
        status = serve_until_eof(argv);
    if (status != THRIFT_OK)
        fprintf(stderr, "framed rpc failed: status %d\n", (int)status);
    return status == THRIFT_OK ? EXIT_SUCCESS : EXIT_FAILURE;
}
