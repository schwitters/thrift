/* SPDX-License-Identifier: Apache-2.0 */
/* Peer-credential query and listener peer policy on Linux Unix-domain sockets.
 * A connect() to a listening Unix socket completes through the backlog, so one
 * thread can play both peers. Rejection of a foreign user is modelled by policies
 * that exclude the test's own IDs, since creating another user needs root. */
#define _POSIX_C_SOURCE 200809L
#include <thrift/c11/transport/thrift_unix_socket.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#define CHECK(x) do { if (!(x)) { fprintf(stderr, "%s:%d: %s\n", __FILE__, __LINE__, #x); return EXIT_FAILURE; } } while (0)

enum { PATH_SIZE = 96, CALLBACK_MARKER = 0x5eed, CLOSE_TIMEOUT_MS = 1000 };

struct callback_state {
    int marker;
    unsigned calls;
    struct thrift_peer_credentials seen;
    enum thrift_status answer;
};

static enum thrift_status authorize(const struct thrift_peer_credentials *credentials, void *context)
{
    struct callback_state *state = context;
    ++state->calls;
    state->seen = *credentials;
    return state->marker == CALLBACK_MARKER ? state->answer : THRIFT_INVALID;
}

/* Connect a client and accept it; returns accept's status and closes both sides. */
static enum thrift_status connect_and_accept(const char *path, struct thrift_socket *listener,
                                             bool *client_sees_close)
{
    struct thrift_socket *client = NULL, *accepted = NULL;
    struct thrift_transport transport;
    unsigned char byte;
    enum thrift_status status = thrift_socket_connect_unix(path, &client);
    if (status != THRIFT_OK)
        return THRIFT_IO; /* Distinct from any admission result. */
    status = thrift_socket_accept(listener, &accepted);
    *client_sees_close = false;
    if (status != THRIFT_OK && thrift_socket_timeout(client, CLOSE_TIMEOUT_MS) == THRIFT_OK &&
        thrift_socket_transport(client, &transport) == THRIFT_OK)
        *client_sees_close = transport.read(transport.context, &byte, 1) == THRIFT_EOF;
    if ((status == THRIFT_OK) != (accepted != NULL))
        status = THRIFT_INVALID;
    if (thrift_socket_close(accepted) != THRIFT_OK || thrift_socket_close(client) != THRIFT_OK)
        status = THRIFT_IO;
    return status;
}

static int credentials(const char *path)
{
    struct thrift_socket *listener = NULL, *client = NULL, *accepted = NULL, *tcp = NULL;
    struct thrift_peer_credentials peer = {0}, untouched = {-1, 1, 1};
    CHECK(thrift_socket_listen_unix(path, &listener) == THRIFT_OK);
    CHECK(thrift_socket_connect_unix(path, &client) == THRIFT_OK);
    CHECK(thrift_socket_accept(listener, &accepted) == THRIFT_OK);
    /* Daemon side sees the connecting process ... */
    CHECK(thrift_socket_peer_credentials(accepted, &peer) == THRIFT_OK);
    CHECK(peer.pid == (int64_t)getpid() && peer.uid == (uint32_t)geteuid() && peer.gid == (uint32_t)getegid());
    /* ... and the client side sees the process that called listen(). */
    memset(&peer, 0, sizeof(peer));
    CHECK(thrift_socket_peer_credentials(client, &peer) == THRIFT_OK);
    CHECK(peer.pid == (int64_t)getpid() && peer.uid == (uint32_t)geteuid());
    /* Listeners, TCP sockets and NULL arguments are rejected without output. */
    peer = untouched;
    CHECK(thrift_socket_peer_credentials(listener, &peer) == THRIFT_INVALID);
    CHECK(thrift_socket_peer_credentials(NULL, &peer) == THRIFT_INVALID);
    CHECK(thrift_socket_peer_credentials(accepted, NULL) == THRIFT_INVALID);
    CHECK(peer.pid == untouched.pid && peer.uid == untouched.uid);
    CHECK(thrift_socket_listen("127.0.0.1", 0, &tcp) == THRIFT_OK);
    CHECK(thrift_socket_peer_credentials(tcp, &peer) == THRIFT_INVALID);
    CHECK(thrift_socket_close(tcp) == THRIFT_OK);
    CHECK(thrift_socket_close(accepted) == THRIFT_OK);
    CHECK(thrift_socket_close(client) == THRIFT_OK);
    CHECK(thrift_socket_close(listener) == THRIFT_OK);
    CHECK(unlink(path) == 0);
    return EXIT_SUCCESS;
}

static int policies(const char *path)
{
    struct thrift_socket *listener = NULL, *tcp = NULL, *client = NULL, *accepted = NULL;
    uint32_t own_uid = (uint32_t)geteuid(), own_gid = (uint32_t)getegid();
    uint32_t other_uid = own_uid + 1, other_gid = own_gid + 1;
    uint32_t uids[] = {other_uid, own_uid};
    struct callback_state state = {CALLBACK_MARKER, 0, {0}, THRIFT_OK};
    struct thrift_peer_policy policy = {0};
    bool closed = false;
    CHECK(thrift_socket_listen_unix(path, &listener) == THRIFT_OK);

    /* Own UID listed (second entry): admitted. */
    policy.uids = uids;
    policy.uid_count = 2;
    CHECK(thrift_socket_set_peer_policy(listener, &policy) == THRIFT_OK);
    uids[1] = other_uid; /* The policy keeps its own copy. */
    CHECK(connect_and_accept(path, listener, &closed) == THRIFT_OK);
    uids[1] = own_uid;

    /* Foreign UID only: rejected, client observes the closed connection. */
    policy.uid_count = 1;
    CHECK(thrift_socket_set_peer_policy(listener, &policy) == THRIFT_OK);
    CHECK(connect_and_accept(path, listener, &closed) == THRIFT_PERMISSION_DENIED);
    CHECK(closed);

    /* The listener stays usable: after a rejection, a group match admits. */
    policy.gids = &own_gid;
    policy.gid_count = 1;
    CHECK(thrift_socket_set_peer_policy(listener, &policy) == THRIFT_OK);
    CHECK(connect_and_accept(path, listener, &closed) == THRIFT_OK);
    policy.gids = &other_gid;
    CHECK(thrift_socket_set_peer_policy(listener, &policy) == THRIFT_OK);
    CHECK(connect_and_accept(path, listener, &closed) == THRIFT_PERMISSION_DENIED);

    /* Callback after an identity match sees the credentials and context. */
    policy.uids = &own_uid;
    policy.gid_count = 0;
    policy.gids = NULL;
    policy.authorize = authorize;
    policy.context = &state;
    CHECK(thrift_socket_set_peer_policy(listener, &policy) == THRIFT_OK);
    CHECK(connect_and_accept(path, listener, &closed) == THRIFT_OK);
    CHECK(state.calls == 1 && state.seen.pid == (int64_t)getpid() && state.seen.uid == own_uid);
    state.answer = THRIFT_PERMISSION_DENIED;
    CHECK(connect_and_accept(path, listener, &closed) == THRIFT_PERMISSION_DENIED && closed);
    /* Other callback errors reject the peer and are returned unchanged. */
    state.answer = THRIFT_NOMEM;
    CHECK(connect_and_accept(path, listener, &closed) == THRIFT_NOMEM && closed);
    /* An identity mismatch rejects before the callback runs. */
    state.calls = 0;
    state.answer = THRIFT_OK;
    policy.uids = &other_uid;
    CHECK(thrift_socket_set_peer_policy(listener, &policy) == THRIFT_OK);
    CHECK(connect_and_accept(path, listener, &closed) == THRIFT_PERMISSION_DENIED);
    CHECK(state.calls == 0);
    /* Callback-only policy. */
    policy.uid_count = 0;
    policy.uids = NULL;
    CHECK(thrift_socket_set_peer_policy(listener, &policy) == THRIFT_OK);
    CHECK(connect_and_accept(path, listener, &closed) == THRIFT_OK && state.calls == 1);

    /* Invalid policies keep the previous one in effect. */
    policy.authorize = NULL;
    CHECK(thrift_socket_set_peer_policy(listener, &policy) == THRIFT_INVALID); /* Empty. */
    policy.uid_count = 1; /* NULL list with nonzero count. */
    CHECK(thrift_socket_set_peer_policy(listener, &policy) == THRIFT_INVALID);
    state.answer = THRIFT_PERMISSION_DENIED;
    CHECK(connect_and_accept(path, listener, &closed) == THRIFT_PERMISSION_DENIED);
    /* NULL removes the policy. */
    CHECK(thrift_socket_set_peer_policy(listener, NULL) == THRIFT_OK);
    CHECK(connect_and_accept(path, listener, &closed) == THRIFT_OK);

    /* Only Unix-domain listeners accept a policy. */
    policy.uids = &own_uid;
    CHECK(thrift_socket_set_peer_policy(NULL, &policy) == THRIFT_INVALID);
    CHECK(thrift_socket_listen("127.0.0.1", 0, &tcp) == THRIFT_OK);
    CHECK(thrift_socket_set_peer_policy(tcp, &policy) == THRIFT_INVALID);
    CHECK(thrift_socket_close(tcp) == THRIFT_OK);
    CHECK(thrift_socket_connect_unix(path, &client) == THRIFT_OK);
    CHECK(thrift_socket_accept(listener, &accepted) == THRIFT_OK);
    CHECK(thrift_socket_set_peer_policy(accepted, &policy) == THRIFT_INVALID);
    CHECK(thrift_socket_set_peer_policy(client, &policy) == THRIFT_INVALID);
    CHECK(thrift_socket_close(accepted) == THRIFT_OK);
    CHECK(thrift_socket_close(client) == THRIFT_OK);
    /* Closing a listener with a policy releases it (checked by sanitizers). */
    CHECK(thrift_socket_set_peer_policy(listener, &policy) == THRIFT_OK);
    CHECK(thrift_socket_close(listener) == THRIFT_OK);
    CHECK(unlink(path) == 0);
    return EXIT_SUCCESS;
}

int main(void)
{
    char directory[] = "/tmp/thrift-peer-XXXXXX";
    char path[PATH_SIZE];
    int result;
    if (!mkdtemp(directory))
        return EXIT_FAILURE;
    if (snprintf(path, sizeof(path), "%s/peer.sock", directory) >= (int)sizeof(path))
        return EXIT_FAILURE;
    result = credentials(path);
    if (result == EXIT_SUCCESS)
        result = policies(path);
    unlink(path);
    if (rmdir(directory) != 0)
        result = EXIT_FAILURE;
    return result;
}
