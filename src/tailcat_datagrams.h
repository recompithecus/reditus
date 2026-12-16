// Adapted from vegas-dream-recomp 370e9a3, port/recipe/tailcat_datagrams.h
#ifndef NP_TAILCAT_TRANSPORT_H
#define NP_TAILCAT_TRANSPORT_H

#include <stddef.h>
#include <stdint.h>

#define NP_TAILCAT_MAX_DATAGRAM 1232

typedef struct np_tailcat np_tailcat;

typedef enum {
    NP_TAILCAT_OK,
    NP_TAILCAT_TIMEOUT,
    NP_TAILCAT_INVALID,
    NP_TAILCAT_CLOSED,
    NP_TAILCAT_FAILED,
} np_tailcat_result;

typedef enum {
    NP_TAILCAT_DIRECT,
    NP_TAILCAT_DERP,
} np_tailcat_path;

/* Single owner; calls must not run concurrently. Each timeout is relative in ms.
 * NULL config means an ephemeral PSK-enabled host on the public DERP map.
 * An explicit config uses libtailcat's server JSON schema. The invite is a
 * secret, borrowed until close. Failed opens set *out to NULL. */
np_tailcat_result np_tailcat_host(const char *config, int timeout_ms, np_tailcat **out,
                                        const char **invite);
np_tailcat_result np_tailcat_join(const char *invite, int timeout_ms, np_tailcat **out);

/* Host only. The joiner must send the first datagram before accept can finish.
 * One flow per session. A timeout does not close the listener or flow. */
np_tailcat_result np_tailcat_accept(np_tailcat *session, int timeout_ms);
np_tailcat_result np_tailcat_send(np_tailcat *session, const void *data, size_t size,
                                        int timeout_ms);
/* buffer must hold NP_TAILCAT_MAX_DATAGRAM bytes. Empty datagrams are valid. */
np_tailcat_result np_tailcat_recv(np_tailcat *session,
                                        uint8_t buffer[NP_TAILCAT_MAX_DATAGRAM], size_t *size,
                                        int timeout_ms);

/* Joiner only. Path of this discovery probe; it can change during a session. */
np_tailcat_result np_tailcat_probe(np_tailcat *session, int timeout_ms,
                                         np_tailcat_path *path);
void np_tailcat_close(np_tailcat *session);

#endif
