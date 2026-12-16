// Adapted from vegas-dream-recomp 370e9a3, port/recipe/netplay_transport.h
#pragma once
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define NETPLAY_MAX_DATAGRAM 1232

/* One transport-owned context, supplied by the adapter factory. All calls
 * are serialized on the runtime thread. The adapter sees opaque datagrams;
 * it does not parse input frames, handshake identities or checksums. */
typedef struct {
    /* Acquire resources; no rendezvous yet. close follows even on failure. */
    bool (*open)(void *ctx);
    /* Start hosting or joining; success means started, not peer verified.
     * invite is opaque to the core and valid until close. In host mode it
     * may be NULL or carry adapter-specific listen options. */
    bool (*connect)(void *ctx, bool host, const char *invite);
    /* Nonblocking progress for transports with asynchronous connection or
     * rendezvous. False is fatal. Adapter may report host invite out of band. */
    bool (*poll)(void *ctx);
    /* At most NETPLAY_MAX_DATAGRAM bytes. True means sent, queued (copy), or
     * dropped (also while connecting); false means fatal. No retry promise. */
    bool (*send)(void *ctx, const uint8_t *data, size_t size);
    /* Nonblocking. Return packet length or 0 when none (also discard any
     * empty, truncated or oversized packets). Return -1 on fatal error. */
    int (*receive)(void *ctx, uint8_t *data, size_t capacity);
    /* Release adapter resources, including after partial initialization. */
    void (*close)(void *ctx);
} NetplayTransport;

const NetplayTransport *netplay_udp(void **ctx);
const NetplayTransport *netplay_tailcat(void **ctx);
