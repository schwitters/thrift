/* SPDX-License-Identifier: Apache-2.0 */
/* The TLS server reactor must survive running out of file descriptors: while
 * accept() fails with EMFILE, thrift_tls_server_poll() keeps returning THRIFT_OK
 * without spinning, and once descriptors are available again it accepts and
 * completes a TLS handshake.
 *   test_tls_shortage CERTIFICATE KEY CA */
#define _POSIX_C_SOURCE 200809L
#include <thrift/c11/server/thrift_tls_server.h>
#include <arpa/inet.h>
#include <netinet/in.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/resource.h>
#include <sys/socket.h>
#include <time.h>
#include <unistd.h>
#define CHECK(condition) do { if (!(condition)) { \
    fprintf(stderr, "%s:%d: %s\n", __FILE__, __LINE__, #condition); return EXIT_FAILURE; \
} } while (0)
enum { CERTIFICATE_ARGUMENT = 1, KEY_ARGUMENT = 2, CA_ARGUMENT = 3, ARGUMENT_COUNT = 4,
       DEADLINE_MS = 5000, FRAME_LIMIT = 4096, CONNECTION_LIMIT = 8, WORKER_COUNT = 1,
       POLL_MS = 50, PENDING_CLIENTS = 3, SHORTAGE_MS = 400, SPIN_LIMIT = 400,
       MILLISECONDS_PER_SECOND = 1000, NANOSECONDS_PER_MILLISECOND = 1000000 };

static enum thrift_status process(struct thrift_protocol *protocol, void *context)
{
    (void)protocol; (void)context;
    return THRIFT_INVALID; /* No request is sent in this test. */
}

static long long now_ms(void)
{
    struct timespec now;
    if (clock_gettime(CLOCK_MONOTONIC, &now) != 0)
        return -1;
    return (long long)now.tv_sec * MILLISECONDS_PER_SECOND + now.tv_nsec / NANOSECONDS_PER_MILLISECOND;
}

static int connect_raw(uint16_t port)
{
    struct sockaddr_in address;
    int fd = socket(AF_INET, SOCK_STREAM, 0);
    if (fd < 0)
        return -1;
    memset(&address, 0, sizeof(address));
    address.sin_family = AF_INET;
    address.sin_port = htons(port);
    address.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    if (connect(fd, (const struct sockaddr *)&address, sizeof(address)) != 0) {
        (void)close(fd);
        return -1;
    }
    return fd;
}

int main(int argc, char **argv)
{
    struct thrift_tls_options server_options = {0}, client_options = {0};
    struct thrift_tls_context *server_context = NULL, *client_context = NULL;
    struct thrift_tls_server_options options = {0};
    struct thrift_tls_server *server = NULL;
    struct thrift_tls_socket *client = NULL;
    struct rlimit original, exhausted;
    enum thrift_status status;
    int pending[PENDING_CLIENTS], lowest_free, index, handler_context = 0;
    long long start, now;
    unsigned polls = 0;
    uint16_t port = 0;
    CHECK(argc == ARGUMENT_COUNT);
    server_options.server = true;
    server_options.certificate_file = argv[CERTIFICATE_ARGUMENT];
    server_options.private_key_file = argv[KEY_ARGUMENT];
    client_options.ca_file = argv[CA_ARGUMENT];
    CHECK(thrift_tls_context_create(&server_options, &server_context) == THRIFT_OK);
    CHECK(thrift_tls_context_create(&client_options, &client_context) == THRIFT_OK);
    options.context = server_context; options.max_connections = CONNECTION_LIMIT;
    options.max_frame_size = FRAME_LIMIT; options.timeout_ms = DEADLINE_MS;
    options.worker_count = WORKER_COUNT; options.kind = THRIFT_COMPACT;
    CHECK(thrift_tls_server_create(&options, process, &handler_context, &server) == THRIFT_OK);
    CHECK(thrift_tls_server_port(server, &port) == THRIFT_OK);
    /* Connections wait in the listen backlog; the server has not polled yet. */
    for (index = 0; index < PENDING_CLIENTS; ++index)
        CHECK((pending[index] = connect_raw(port)) >= 0);
    /* dup() returns the lowest free descriptor, so a limit equal to it makes
     * every further descriptor, including accept()'s, fail with EMFILE. */
    lowest_free = dup(STDIN_FILENO);
    CHECK(lowest_free >= 0 && close(lowest_free) == 0);
    CHECK(getrlimit(RLIMIT_NOFILE, &original) == 0);
    exhausted = original;
    exhausted.rlim_cur = (rlim_t)lowest_free;
    CHECK(setrlimit(RLIMIT_NOFILE, &exhausted) == 0);
    start = now = now_ms();
    CHECK(start >= 0);
    while (now - start < SHORTAGE_MS) {
        status = thrift_tls_server_poll(server, POLL_MS);
        if (status != THRIFT_OK) {
            (void)setrlimit(RLIMIT_NOFILE, &original);
            fprintf(stderr, "poll failed during descriptor shortage: %s\n", thrift_status_string(status));
            return EXIT_FAILURE;
        }
        ++polls;
        now = now_ms();
    }
    CHECK(setrlimit(RLIMIT_NOFILE, &original) == 0);
    /* The pending connections keep the listener readable: without a pause the
     * reactor would return immediately and poll thousands of times. */
    CHECK(polls < SPIN_LIMIT);
    /* With descriptors available again, a new client completes its handshake. */
    CHECK(thrift_tls_connect(client_context, "127.0.0.1", port, "localhost", DEADLINE_MS, &client) == THRIFT_OK);
    start = now = now_ms();
    for (;;) {
        status = thrift_tls_handshake(client);
        if (status != THRIFT_AGAIN)
            break;
        CHECK(thrift_tls_server_poll(server, 1) == THRIFT_OK);
        now = now_ms();
        CHECK(now - start < DEADLINE_MS);
    }
    CHECK(status == THRIFT_OK);
    thrift_tls_socket_destroy(client);
    for (index = 0; index < PENDING_CLIENTS; ++index)
        CHECK(close(pending[index]) == 0);
    thrift_tls_server_destroy(server);
    thrift_tls_context_destroy(client_context);
    thrift_tls_context_destroy(server_context);
    return EXIT_SUCCESS;
}
