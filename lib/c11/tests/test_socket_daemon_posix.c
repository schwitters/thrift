/* SPDX-License-Identifier: Apache-2.0 */
/* Daemon-oriented POSIX socket behavior:
 * - a signal handler installed without SA_RESTART interrupts a blocking accept,
 *   which returns THRIFT_INTERRUPTED and leaves the listener usable;
 * - every TCP and Unix-domain descriptor (listener, client, accepted) is close-on-exec. */
#define _POSIX_C_SOURCE 200809L
#include <thrift/c11/transport/thrift_unix_socket.h>
#include <errno.h>
#include <fcntl.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/time.h>
#include <unistd.h>
#define CHECK(x) do { if (!(x)) { fprintf(stderr, "%s:%d: %s\n", __FILE__, __LINE__, #x); return EXIT_FAILURE; } } while (0)

enum { PATH_SIZE = 96, TIMER_MICROSECONDS = 200000, SAFETY_TIMEOUT_MS = 5000, FD_SCAN_LIMIT = 1024,
       SOCKETS_PER_KIND = 3 };
static volatile sig_atomic_t stop_requested;

static void request_stop(int signal_number)
{
    (void)signal_number;
    stop_requested = 1;
}

static int interrupted_accept(const char *path)
{
    struct sigaction action, previous;
    struct itimerval timer = {{0, 0}, {0, TIMER_MICROSECONDS}}, cancel = {{0, 0}, {0, 0}};
    struct thrift_socket *listener = NULL, *client = NULL, *accepted = NULL;
    memset(&action, 0, sizeof(action));
    action.sa_handler = request_stop;
    action.sa_flags = 0; /* No SA_RESTART, as a daemon's shutdown handler would. */
    CHECK(sigemptyset(&action.sa_mask) == 0);
    CHECK(sigaction(SIGALRM, &action, &previous) == 0);
    CHECK(thrift_socket_listen_unix(path, &listener) == THRIFT_OK);
    /* Bound the test if interruption were swallowed: the timeout would end accept. */
    CHECK(thrift_socket_timeout(listener, SAFETY_TIMEOUT_MS) == THRIFT_OK);
    CHECK(setitimer(ITIMER_REAL, &timer, NULL) == 0);
    accepted = (struct thrift_socket *)listener; /* Must be cleared by accept. */
    CHECK(thrift_socket_accept(listener, &accepted) == THRIFT_INTERRUPTED);
    CHECK(accepted == NULL && stop_requested);
    CHECK(setitimer(ITIMER_REAL, &cancel, NULL) == 0);
    CHECK(sigaction(SIGALRM, &previous, NULL) == 0);
    /* The listener still accepts after the interruption. */
    CHECK(thrift_socket_connect_unix(path, &client) == THRIFT_OK);
    CHECK(thrift_socket_accept(listener, &accepted) == THRIFT_OK);
    CHECK(thrift_socket_close(accepted) == THRIFT_OK);
    CHECK(thrift_socket_close(client) == THRIFT_OK);
    CHECK(thrift_socket_close(listener) == THRIFT_OK);
    CHECK(unlink(path) == 0);
    return EXIT_SUCCESS;
}

static bool is_socket(int fd)
{
    struct stat info;
    return fstat(fd, &info) == 0 && S_ISSOCK(info.st_mode);
}

static int close_on_exec(const char *path)
{
    struct thrift_socket *sockets[2 * SOCKETS_PER_KIND] = {NULL};
    bool inherited[FD_SCAN_LIMIT];
    uint16_t port = 0;
    size_t created = 0, index;
    int fd;
    /* Descriptors the test process inherited (stdin may itself be a socket). */
    for (fd = 0; fd < FD_SCAN_LIMIT; ++fd)
        inherited[fd] = is_socket(fd);
    CHECK(thrift_socket_listen("127.0.0.1", 0, &sockets[0]) == THRIFT_OK);
    CHECK(thrift_socket_port(sockets[0], &port) == THRIFT_OK);
    CHECK(thrift_socket_connect("127.0.0.1", port, &sockets[1]) == THRIFT_OK);
    CHECK(thrift_socket_accept(sockets[0], &sockets[2]) == THRIFT_OK);
    CHECK(thrift_socket_listen_unix(path, &sockets[3]) == THRIFT_OK);
    CHECK(thrift_socket_connect_unix(path, &sockets[4]) == THRIFT_OK);
    CHECK(thrift_socket_accept(sockets[3], &sockets[5]) == THRIFT_OK);
    for (fd = 0; fd < FD_SCAN_LIMIT; ++fd) {
        int flags;
        if (inherited[fd] || !is_socket(fd))
            continue;
        flags = fcntl(fd, F_GETFD);
        CHECK(flags >= 0);
        if (!(flags & FD_CLOEXEC)) {
            fprintf(stderr, "socket descriptor %d is inherited across exec\n", fd);
            return EXIT_FAILURE;
        }
        ++created;
    }
    CHECK(created == 2 * SOCKETS_PER_KIND);
    for (index = 0; index < 2 * SOCKETS_PER_KIND; ++index)
        CHECK(thrift_socket_close(sockets[index]) == THRIFT_OK);
    CHECK(unlink(path) == 0);
    return EXIT_SUCCESS;
}

int main(void)
{
    char directory[] = "/tmp/thrift-daemon-XXXXXX";
    char path[PATH_SIZE];
    int result;
    if (!mkdtemp(directory))
        return EXIT_FAILURE;
    if (snprintf(path, sizeof(path), "%s/daemon.sock", directory) >= (int)sizeof(path))
        return EXIT_FAILURE;
    result = interrupted_accept(path);
    if (result == EXIT_SUCCESS)
        result = close_on_exec(path);
    unlink(path);
    if (rmdir(directory) != 0)
        result = EXIT_FAILURE;
    return result;
}
