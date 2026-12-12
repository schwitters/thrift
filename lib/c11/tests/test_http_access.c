/* SPDX-License-Identifier: Apache-2.0 */
/* HTTP (and, when built, WebSocket) servers with a selectable access policy,
 * driven by test_http_access.py.
 *   test_http_access default|policy|hosts|browser
 * Prints "READY <http port> <websocket port or 0>" and serves until stdin closes. */
#include <thrift/c11/server/thrift_http_server.h>
#ifdef THRIFT_TEST_WEBSOCKET
#include <thrift/c11/server/thrift_websocket_server.h>
#endif
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define CHECK(x) do { if (!(x)) { fprintf(stderr, "%s:%d: %s\n", __FILE__, __LINE__, #x); return EXIT_FAILURE; } } while (0)
enum { MODE_ARGUMENT = 1, ARGUMENT_COUNT = 2, BODY_LIMIT = 65536, TIMEOUT_MS = 5000, WORKER_COUNT = 2 };
static const char *const allowed_origins[] = {"https://admin.example"};
static const char *const allowed_hosts[] = {"thrift.test"};
static const char expected_authorization[] = "Bearer secret-token";

static enum thrift_status authorize(const struct thrift_http_request *request, void *context)
{
    const char *expected = context;
    if (!request->method || !request->path || strcmp(request->path, "/rpc") || !request->remote_address)
        return THRIFT_INVALID;
    return request->authorization && !strcmp(request->authorization, expected) ?
        THRIFT_OK : THRIFT_PERMISSION_DENIED;
}

/* No methods are registered: every call is answered with an application
 * exception, which is a successful HTTP exchange. */
static enum thrift_status process(struct thrift_protocol *protocol, void *context)
{
    return thrift_process(protocol, NULL, 0, context);
}

static int invalid_policies(void)
{
    static const char *const with_space[] = {"https://admin.example evil"};
    static const char *const empty[] = {""};
    struct thrift_http_server_options options = {"127.0.0.1:0", "/rpc", BODY_LIMIT, TIMEOUT_MS, THRIFT_BINARY, NULL, NULL};
    struct thrift_http_access access = {0};
    struct thrift_http_server *server = (struct thrift_http_server *)&options;
    int handler = 0;
    options.access = &access;
    access.allowed_origins = with_space; access.allowed_origin_count = 1;
    CHECK(thrift_http_server_start(&options, process, &handler, &server) == THRIFT_INVALID && !server);
    access.allowed_origins = empty;
    CHECK(thrift_http_server_start(&options, process, &handler, &server) == THRIFT_INVALID);
    access.allowed_origins = NULL;
    CHECK(thrift_http_server_start(&options, process, &handler, &server) == THRIFT_INVALID);
    access.allowed_origin_count = 0;
    access.allowed_hosts = empty; access.allowed_host_count = 1;
    CHECK(thrift_http_server_start(&options, process, &handler, &server) == THRIFT_INVALID);
    return EXIT_SUCCESS;
}

int main(int argc, char **argv)
{
    struct thrift_http_server_options http_options = {"127.0.0.1:0", "/rpc", BODY_LIMIT, TIMEOUT_MS, THRIFT_BINARY, NULL, NULL};
    struct thrift_http_access access = {0};
    struct thrift_http_server *http = NULL;
    uint16_t http_port = 0, websocket_port = 0;
    int handler = 0, character;
#ifdef THRIFT_TEST_WEBSOCKET
    struct thrift_websocket_server_options websocket_options = {
        "127.0.0.1:0", "/rpc", BODY_LIMIT, TIMEOUT_MS, WORKER_COUNT, THRIFT_BINARY, NULL, NULL};
    struct thrift_websocket_server *websocket = NULL;
#endif
    CHECK(argc == ARGUMENT_COUNT);
    if (!strcmp(argv[MODE_ARGUMENT], "policy")) {
        access.allowed_origins = allowed_origins; access.allowed_origin_count = 1;
        access.authorize = authorize; access.context = (void *)expected_authorization;
    } else if (!strcmp(argv[MODE_ARGUMENT], "hosts")) {
        access.allowed_hosts = allowed_hosts; access.allowed_host_count = 1;
    } else if (!strcmp(argv[MODE_ARGUMENT], "browser")) {
        access.allowed_origins = allowed_origins; access.allowed_origin_count = 1;
        access.require_origin = true;
    } else {
        CHECK(!strcmp(argv[MODE_ARGUMENT], "default"));
    }
    CHECK(thrift_http_server_library_init() == THRIFT_OK);
    CHECK(invalid_policies() == EXIT_SUCCESS);
    /* "default" passes no policy at all; the others pass the configured one. */
    http_options.access = strcmp(argv[MODE_ARGUMENT], "default") ? &access : NULL;
    CHECK(thrift_http_server_start(&http_options, process, &handler, &http) == THRIFT_OK);
    CHECK(thrift_http_server_port(http, &http_port) == THRIFT_OK);
#ifdef THRIFT_TEST_WEBSOCKET
    websocket_options.access = http_options.access;
    CHECK(thrift_websocket_server_start(&websocket_options, process, &handler, &websocket) == THRIFT_OK);
    CHECK(thrift_websocket_server_port(websocket, &websocket_port) == THRIFT_OK);
#endif
    CHECK(printf("READY %u %u\n", (unsigned)http_port, (unsigned)websocket_port) > 0 && fflush(stdout) == 0);
    do {
        character = getchar();
    } while (character != EOF);
#ifdef THRIFT_TEST_WEBSOCKET
    thrift_websocket_server_stop(websocket);
#endif
    thrift_http_server_stop(http);
    CHECK(thrift_http_server_library_cleanup() == THRIFT_OK);
    return EXIT_SUCCESS;
}
