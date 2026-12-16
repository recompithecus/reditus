// Adapted from vegas-dream-recomp 370e9a3, port/recipe/netplay_tailcat.c
#ifdef NETPLAY
#include "netplay_transport.h"
#include "tailcat_datagrams.h"
#include <fcntl.h>

#include <errno.h>
#include <pthread.h>
#include <stdatomic.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <time.h>
#include <unistd.h>

/* One local, bounded datagram queue in each direction. Only the worker calls
 * libtailcat, whose Go ABI uses blocking I/O even with a deadline. */
typedef struct {
    int game, worker;
    pthread_t thread;
    bool running, host;
    const char *options; /* borrowed for the lifetime of the transport */
    atomic_bool stopping, failed;
} TailcatEndpoint;

_Static_assert(NETPLAY_MAX_DATAGRAM == NP_TAILCAT_MAX_DATAGRAM,
               "Tailcat payload limit must match the lockstep transport");

static const char *path_name(np_tailcat_path path)
{
    return path == NP_TAILCAT_DIRECT ? "direct" : "derp";
}

static bool verify_path(TailcatEndpoint *endpoint, np_tailcat *session, const char *expected)
{
    for (int i = 0; i < 16 && !atomic_load(&endpoint->stopping); ++i) {
        np_tailcat_path path;
        if (np_tailcat_probe(session, 300, &path) == NP_TAILCAT_OK &&
            !strcmp(path_name(path), expected)) {
            fprintf(stderr, "netplay tailcat: path %s\n", path_name(path));
            return true;
        }
        nanosleep(&(struct timespec){.tv_nsec = 100000000}, NULL);
    }
    return false;
}

static bool transient(void)
{
    return errno == EAGAIN || errno == EWOULDBLOCK || errno == EINTR || errno == ENOBUFS;
}

static bool queue(int fd, const uint8_t *data, size_t size)
{
    ssize_t sent = send(fd, data, size, MSG_NOSIGNAL);
    return sent == (ssize_t)size || (sent < 0 && transient());
}

static bool send_pending(TailcatEndpoint *endpoint, np_tailcat *session)
{
    for (int i = 0; i < 16; ++i) {
        uint8_t data[NETPLAY_MAX_DATAGRAM];
        ssize_t size = recv(endpoint->worker, data, sizeof(data), MSG_TRUNC);
        if (size < 0) return transient();
        if (!size || (size_t)size > sizeof(data)) continue;
        np_tailcat_result result = np_tailcat_send(session, data, (size_t)size, 100);
        if (result != NP_TAILCAT_OK && result != NP_TAILCAT_TIMEOUT) return false;
    }
    return true;
}

static void *tailcat_worker(void *ctx)
{
    TailcatEndpoint *endpoint = ctx;
    np_tailcat *session = NULL;
    const char *invite = NULL;
    const char *failure = endpoint->host ? "host startup failed" : "join startup failed";
    np_tailcat_result result = endpoint->host
        ? np_tailcat_host(endpoint->options, 10000, &session, &invite)
        : np_tailcat_join(endpoint->options, 10000, &session);
    if (result != NP_TAILCAT_OK) goto done;
    bool connected = !endpoint->host;
    if (endpoint->host) {
        failure = "cannot create private netplay.invite (remove stale file before hosting)";
        int fd = open("netplay.invite", O_WRONLY | O_CREAT | O_EXCL | O_CLOEXEC, 0600);
        if (fd < 0) goto done;
        int n = dprintf(fd, "%s\n", invite);
        if (close(fd) || n < 0) goto done;
        fprintf(stderr, "netplay: share netplay.invite privately\n");
        failure = "accept failed";
        while (!atomic_load(&endpoint->stopping)) {
            result = np_tailcat_accept(session, 50);
            if (result == NP_TAILCAT_OK) { connected = true; break; }
            if (result != NP_TAILCAT_TIMEOUT) goto done;
            /* The core may send hello while waiting; don't accumulate stale packets. */
            uint8_t unused[NETPLAY_MAX_DATAGRAM];
            recv(endpoint->worker, unused, sizeof(unused), 0);
        }
    } else {
        const char *expected = getenv("NP_TAILCAT_PROOF_PATH");
        failure = "did not observe the requested proof path";
        if (expected && !verify_path(endpoint, session, expected)) goto done;
    }
    failure = "datagram I/O failed";
    while (!atomic_load(&endpoint->stopping)) {
        if (!send_pending(endpoint, session)) goto done;
        uint8_t data[NETPLAY_MAX_DATAGRAM];
        size_t size;
        result = np_tailcat_recv(session, data, &size, 2);
        if (result == NP_TAILCAT_TIMEOUT) continue;
        if (result != NP_TAILCAT_OK || (size && !queue(endpoint->worker, data, size))) goto done;
    }
    if (connected) send_pending(endpoint, session);
    failure = NULL;
done:
    if (failure && !atomic_load(&endpoint->stopping)) {
        fprintf(stderr, "netplay tailcat: %s\n", failure);
        atomic_store(&endpoint->failed, true);
    }
    np_tailcat_close(session);
    return NULL;
}

static bool tailcat_open(void *ctx)
{
    TailcatEndpoint *endpoint = ctx;
    int pair[2];
    if (socketpair(AF_UNIX, SOCK_DGRAM | SOCK_NONBLOCK | SOCK_CLOEXEC, 0, pair) < 0) return false;
    endpoint->game = pair[0];
    endpoint->worker = pair[1];
    atomic_store(&endpoint->failed, false);
    atomic_store(&endpoint->stopping, false);
    return true;
}

static bool tailcat_connect(void *ctx, bool host, const char *invite)
{
    TailcatEndpoint *endpoint = ctx;
    if (!host && (!invite || strncmp(invite, "tc", 2))) return false;
    endpoint->host = host;
    endpoint->options = host ? getenv("NP_TAILCAT_SERVER_CONFIG") : invite;
    endpoint->running = pthread_create(&endpoint->thread, NULL, tailcat_worker, endpoint) == 0;
    return endpoint->running;
}

static bool tailcat_poll(void *ctx)
{
    TailcatEndpoint *endpoint = ctx;
    return !atomic_load(&endpoint->failed);
}

static bool tailcat_send(void *ctx, const uint8_t *data, size_t size)
{
    TailcatEndpoint *endpoint = ctx;
    return size <= NETPLAY_MAX_DATAGRAM && tailcat_poll(ctx) && queue(endpoint->game, data, size);
}

static int tailcat_receive(void *ctx, uint8_t *data, size_t capacity)
{
    TailcatEndpoint *endpoint = ctx;
    if (!tailcat_poll(ctx)) return -1;
    ssize_t size = recv(endpoint->game, data, capacity, MSG_TRUNC);
    return size < 0 ? (transient() ? 0 : -1) : (size_t)size > capacity ? 0 : (int)size;
}

static void tailcat_close(void *ctx)
{
    TailcatEndpoint *endpoint = ctx;
    if (endpoint->running) {
        atomic_store(&endpoint->stopping, true);
        pthread_join(endpoint->thread, NULL);
        endpoint->running = false;
    }
    if (endpoint->game >= 0) close(endpoint->game);
    if (endpoint->worker >= 0) close(endpoint->worker);
    endpoint->game = endpoint->worker = -1;
    free(endpoint);
}

const NetplayTransport *netplay_tailcat(void **ctx)
{
    TailcatEndpoint *endpoint = calloc(1, sizeof *endpoint);
    if (!endpoint) return NULL;
    endpoint->game = endpoint->worker = -1;
    static const NetplayTransport transport = {
        .open = tailcat_open, .connect = tailcat_connect, .poll = tailcat_poll,
        .send = tailcat_send, .receive = tailcat_receive, .close = tailcat_close,
    };
    *ctx = endpoint;
    return &transport;
}
#endif
