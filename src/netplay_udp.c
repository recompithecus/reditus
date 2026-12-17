// Adapted from vegas-dream-recomp 370e9a3, port/recipe/netplay_udp.c
#ifdef NETPLAY
#include "netplay_transport.h"

#include <arpa/inet.h>

#include <errno.h>
#include <netdb.h>
#include <netinet/in.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>

typedef struct {
    int fd;
    bool selected;
    struct sockaddr_in candidate;
} UdpEndpoint;

static bool udp_open(void *ctx) { (void)ctx; return true; }
static bool udp_poll(void *ctx) { (void)ctx; return true; }

static bool udp_connect(void *ctx, bool host, const char *endpoint)
{
    UdpEndpoint *udp = ctx;
    const char *separator = host ? NULL : strrchr(endpoint, ':');
    if (!host && (!separator || separator == endpoint)) return false;
    const char *port = host ? endpoint : separator + 1;
    if (!*port || strspn(port, "0123456789") != strlen(port) ||
        strtoul(port, NULL, 10) < 1 || strtoul(port, NULL, 10) > 65535) return false;
    char name[256];
    if (!host) {
        size_t len = (size_t)(separator - endpoint);
        if (len >= sizeof name) return false;
        memcpy(name, endpoint, len);
        name[len] = 0;
    }
    struct addrinfo hints = {0}, *addresses;
    hints.ai_family = AF_INET;
    hints.ai_socktype = SOCK_DGRAM;
    hints.ai_flags = AI_NUMERICSERV | (host ? AI_PASSIVE : 0);
    int error = getaddrinfo(host ? NULL : name, port, &hints, &addresses);
    if (error) {
        fprintf(stderr, "netplay UDP: %s\n", gai_strerror(error));
        return false;
    }
    for (struct addrinfo *a = addresses; a; a = a->ai_next) {
        int fd = socket(a->ai_family, a->ai_socktype | SOCK_NONBLOCK | SOCK_CLOEXEC, a->ai_protocol);
        if (fd < 0) continue;
        int rc = host ? bind(fd, a->ai_addr, a->ai_addrlen) : connect(fd, a->ai_addr, a->ai_addrlen);
        if (rc == 0) {
            udp->fd = fd;
            udp->selected = !host;
            break;
        }
        close(fd);
    }
    freeaddrinfo(addresses);
    return udp->fd >= 0;
}

static bool transient(void)
{
    return errno == EAGAIN || errno == EWOULDBLOCK || errno == EINTR ||
           errno == ENOBUFS || errno == ECONNREFUSED;
}

static bool udp_send(void *ctx, const uint8_t *data, size_t size)
{
    UdpEndpoint *udp = ctx;
    /* The core's first host send replies to a parsed hello. Pin that
     * sender; the socket will filter packets from other endpoints. */
    if (!udp->selected) {
        if (connect(udp->fd, (struct sockaddr *)&udp->candidate, sizeof udp->candidate) < 0)
            return false;
        udp->selected = true;
    }
    ssize_t n = send(udp->fd, data, size, 0);
    return n == (ssize_t)size || (n < 0 && transient());
}

static int udp_receive(void *ctx, uint8_t *data, size_t capacity)
{
    UdpEndpoint *udp = ctx;
    /* A sockaddr is not part of the core interface. Once selected, the
     * connected UDP socket filters packets from all other endpoints. */
    socklen_t len = sizeof udp->candidate;
    ssize_t n = recvfrom(udp->fd, data, capacity, MSG_TRUNC,
                         (struct sockaddr *)&udp->candidate, &len);
    return n < 0 ? (transient() ? 0 : -1) : (size_t)n > capacity ? 0 : (int)n;
}

static void udp_close(void *ctx)
{
    UdpEndpoint *udp = ctx;
    if (udp->fd >= 0) close(udp->fd);
    udp->fd = -1;
    free(udp);
}

const NetplayTransport *netplay_udp(void **ctx)
{
    UdpEndpoint *udp = calloc(1, sizeof *udp);
    if (!udp) return NULL;
    udp->fd = -1;
    static const NetplayTransport transport = {
        .open = udp_open, .connect = udp_connect, .poll = udp_poll,
        .send = udp_send, .receive = udp_receive, .close = udp_close,
    };
    *ctx = udp;
    return &transport;
}
#endif
