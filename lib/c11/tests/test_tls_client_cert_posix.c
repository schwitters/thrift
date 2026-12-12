/* SPDX-License-Identifier: Apache-2.0 */
/* Mutual TLS (Linux/OpenSSL): a server context with ca_file demands a client
 * certificate from that CA, and the server's authorize_peer callback can admit
 * or reject the verified subject. With TLS 1.3 a client learns about a rejected
 * certificate only after its own handshake, so every case performs an RPC.
 *   test_tls_client_cert CERTIFICATE_DIRECTORY */
#include "fixture_types.h"
#include <thrift/c11/server/thrift_tls_server.h>
#include "../src/thrift/c11/transport/thrift_tls_internal.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define CHECK(condition) do { if (!(condition)) { \
    fprintf(stderr, "%s:%d: %s\n", __FILE__, __LINE__, #condition); return EXIT_FAILURE; \
} } while (0)
enum { DIRECTORY_ARGUMENT = 1, ARGUMENT_COUNT = 2, PATH_SIZE = 512, SUBJECT_SIZE = 128,
       RPC_DEADLINE_MS = 3000, FRAME_LIMIT = 65536, CONNECTION_LIMIT = 4, WORKER_COUNT = 1,
       POLL_MS = 2, PING_SEQUENCE = 1 };
static const char client_subject[] = "CN=thrift-test-client";
static const char server_subject[] = "CN=localhost";

struct rpc_job {
    struct thrift_tls_context *context;
    uint16_t port;
    enum thrift_status status;
    char peer[SUBJECT_SIZE];
};
struct authorization {
    unsigned calls;
    bool admit;
    char seen[SUBJECT_SIZE];
};

static enum thrift_status ping(void *user_context, const struct test_echo_ping_args *args,
    struct test_echo_ping_result *result)
{
    (void)user_context; (void)args; (void)result;
    return THRIFT_OK;
}
static enum thrift_status process(struct thrift_protocol *protocol, void *context)
{
    struct test_echo_handler handler = {0};
    (void)context;
    handler.f_ping = ping;
    return test_echo_process(protocol, &handler);
}
static enum thrift_status authorize(const char *subject, void *context)
{
    struct authorization *authorization = context;
    ++authorization->calls;
    if (strlen(subject) < sizeof(authorization->seen))
        memcpy(authorization->seen, subject, strlen(subject) + 1);
    return authorization->admit && !strcmp(subject, client_subject) ? THRIFT_OK : THRIFT_PERMISSION_DENIED;
}
static void call_rpc(void *context)
{
    struct rpc_job *job = context;
    struct thrift_tls_socket *socket = NULL;
    struct thrift_tls_client *client = NULL;
    struct thrift_transport transport = {0};
    struct thrift_protocol protocol;
    struct test_echo_ping_args args = {0};
    struct test_echo_ping_result result = {0};
    job->peer[0] = 0;
    job->status = thrift_tls_connect(job->context, "127.0.0.1", job->port, "localhost", RPC_DEADLINE_MS, &socket);
    if (job->status == THRIFT_OK)
        job->status = thrift_tls_client_create(socket, FRAME_LIMIT, RPC_DEADLINE_MS, &client, &transport);
    if (job->status == THRIFT_OK)
        job->status = thrift_protocol_init_kind(&protocol, transport, THRIFT_COMPACT);
    if (job->status == THRIFT_OK)
        job->status = test_echo_ping_call(&protocol, PING_SEQUENCE, &args, &result);
    if (job->status == THRIFT_OK)
        job->status = thrift_tls_peer_subject(socket, job->peer, sizeof(job->peer));
    test_echo_ping_result_clear(&result);
    thrift_tls_client_destroy(client);
    thrift_tls_socket_destroy(socket);
}

/* Run one RPC against a fresh server; reports the client's final status. */
static int run_rpc(struct thrift_tls_context *server_context, struct thrift_tls_context *client_context,
    struct authorization *authorization, struct rpc_job *job)
{
    struct thrift_tls_server_options options = {0};
    struct thrift_tls_server *server = NULL;
    struct thrift_tls_worker *client_worker = NULL;
    void *completed = NULL;
    uint64_t now, deadline;
    int handler = 0;
    options.context = server_context; options.max_connections = CONNECTION_LIMIT;
    options.max_frame_size = FRAME_LIMIT; options.timeout_ms = RPC_DEADLINE_MS;
    options.worker_count = WORKER_COUNT; options.kind = THRIFT_COMPACT;
    if (authorization) { options.authorize_peer = authorize; options.authorize_context = authorization; }
    CHECK(thrift_tls_server_create(&options, process, &handler, &server) == THRIFT_OK);
    memset(job, 0, sizeof(*job));
    job->context = client_context;
    CHECK(thrift_tls_server_port(server, &job->port) == THRIFT_OK);
    CHECK(thrift_tls_worker_create(call_rpc, &client_worker) == THRIFT_OK);
    CHECK(thrift_tls_worker_submit(client_worker, job) == THRIFT_OK);
    CHECK(thrift_tls_now(&now) == THRIFT_OK);
    deadline = now + 2 * RPC_DEADLINE_MS;
    while (!thrift_tls_worker_take(client_worker, &completed)) {
        CHECK(thrift_tls_server_poll(server, POLL_MS) == THRIFT_OK);
        CHECK(thrift_tls_now(&now) == THRIFT_OK && now < deadline);
    }
    CHECK(completed == job);
    thrift_tls_worker_destroy(client_worker);
    thrift_tls_server_destroy(server);
    return EXIT_SUCCESS;
}

static int join(char *path, const char *directory, const char *name)
{
    int size = snprintf(path, PATH_SIZE, "%s/%s", directory, name);
    return size > 0 && size < PATH_SIZE ? EXIT_SUCCESS : EXIT_FAILURE;
}

int main(int argc, char **argv)
{
    char server_cert[PATH_SIZE], server_key[PATH_SIZE], ca[PATH_SIZE], client_cert[PATH_SIZE], client_key[PATH_SIZE],
         other_cert[PATH_SIZE], other_key[PATH_SIZE];
    struct thrift_tls_options options = {0};
    struct thrift_tls_context *open_server = NULL, *mutual_server = NULL, *plain_client = NULL,
        *trusted_client = NULL, *untrusted_client = NULL, *wrong_purpose_client = NULL, *invalid = NULL;
    struct thrift_tls_server_options server_options = {0};
    struct thrift_tls_server *server = NULL;
    struct authorization authorization = {0};
    struct rpc_job job;
    int handler = 0;
    const char *directory;
    CHECK(argc == ARGUMENT_COUNT);
    directory = argv[DIRECTORY_ARGUMENT];
    CHECK(join(server_cert, directory, "server.pem") == EXIT_SUCCESS && join(server_key, directory, "server-key.pem") == EXIT_SUCCESS);
    CHECK(join(ca, directory, "ca.pem") == EXIT_SUCCESS);
    CHECK(join(client_cert, directory, "client.pem") == EXIT_SUCCESS && join(client_key, directory, "client-key.pem") == EXIT_SUCCESS);
    CHECK(join(other_cert, directory, "other-client.pem") == EXIT_SUCCESS && join(other_key, directory, "other-client-key.pem") == EXIT_SUCCESS);

    options.server = true; options.certificate_file = server_cert; options.private_key_file = server_key;
    CHECK(thrift_tls_context_create(&options, &open_server) == THRIFT_OK);
    options.ca_file = ca; /* Demand client certificates issued by the test CA. */
    CHECK(thrift_tls_context_create(&options, &mutual_server) == THRIFT_OK);
    memset(&options, 0, sizeof(options));
    options.ca_file = ca;
    CHECK(thrift_tls_context_create(&options, &plain_client) == THRIFT_OK);
    options.certificate_file = client_cert; /* Certificate without its key is invalid. */
    CHECK(thrift_tls_context_create(&options, &invalid) == THRIFT_INVALID && !invalid);
    options.private_key_file = other_key;   /* Key that does not match the certificate. */
    CHECK(thrift_tls_context_create(&options, &invalid) != THRIFT_OK && !invalid);
    options.private_key_file = client_key;
    CHECK(thrift_tls_context_create(&options, &trusted_client) == THRIFT_OK);
    options.certificate_file = other_cert; options.private_key_file = other_key;
    CHECK(thrift_tls_context_create(&options, &untrusted_client) == THRIFT_OK);
    /* Issued by the trusted CA, but for server authentication only. */
    options.certificate_file = server_cert; options.private_key_file = server_key;
    CHECK(thrift_tls_context_create(&options, &wrong_purpose_client) == THRIFT_OK);

    /* authorize_peer needs a context that verifies clients. */
    server_options.context = open_server; server_options.max_connections = CONNECTION_LIMIT;
    server_options.max_frame_size = FRAME_LIMIT; server_options.timeout_ms = RPC_DEADLINE_MS;
    server_options.worker_count = WORKER_COUNT; server_options.kind = THRIFT_COMPACT;
    server_options.authorize_peer = authorize; server_options.authorize_context = &authorization;
    CHECK(thrift_tls_server_create(&server_options, process, &handler, &server) == THRIFT_INVALID && !server);

    /* Trusted client certificate: admitted, and the client sees the server's subject. */
    CHECK(run_rpc(mutual_server, trusted_client, NULL, &job) == EXIT_SUCCESS);
    CHECK(job.status == THRIFT_OK && !strcmp(job.peer, server_subject));
    /* No client certificate, or one from another CA: the RPC fails. */
    CHECK(run_rpc(mutual_server, plain_client, NULL, &job) == EXIT_SUCCESS);
    CHECK(job.status != THRIFT_OK);
    CHECK(run_rpc(mutual_server, untrusted_client, NULL, &job) == EXIT_SUCCESS);
    CHECK(job.status != THRIFT_OK);
    CHECK(run_rpc(mutual_server, wrong_purpose_client, NULL, &job) == EXIT_SUCCESS);
    CHECK(job.status != THRIFT_OK);
    /* A server that does not ask ignores an offered client certificate. */
    CHECK(run_rpc(open_server, trusted_client, NULL, &job) == EXIT_SUCCESS);
    CHECK(job.status == THRIFT_OK);
    CHECK(run_rpc(open_server, plain_client, NULL, &job) == EXIT_SUCCESS);
    CHECK(job.status == THRIFT_OK);
    /* The callback sees the verified subject and decides. */
    authorization.admit = true;
    CHECK(run_rpc(mutual_server, trusted_client, &authorization, &job) == EXIT_SUCCESS);
    CHECK(job.status == THRIFT_OK && authorization.calls == 1 && !strcmp(authorization.seen, client_subject));
    authorization.admit = false;
    CHECK(run_rpc(mutual_server, trusted_client, &authorization, &job) == EXIT_SUCCESS);
    CHECK(job.status != THRIFT_OK && authorization.calls == 2);
    /* An untrusted certificate never reaches the callback. */
    authorization.admit = true;
    CHECK(run_rpc(mutual_server, untrusted_client, &authorization, &job) == EXIT_SUCCESS);
    CHECK(job.status != THRIFT_OK && authorization.calls == 2);

    thrift_tls_context_destroy(wrong_purpose_client);
    thrift_tls_context_destroy(untrusted_client); thrift_tls_context_destroy(trusted_client);
    thrift_tls_context_destroy(plain_client); thrift_tls_context_destroy(mutual_server);
    thrift_tls_context_destroy(open_server);
    return EXIT_SUCCESS;
}
