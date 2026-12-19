#ifndef CORNE_POLYTONIC_PROFILE_MEMORY_H
#define CORNE_POLYTONIC_PROFILE_MEMORY_H
#include "compose.h"
#include <string.h>

/* Ephemeral, per-bond identity. Never persist or log these bytes. */
#define POLY_PEER_ID_LEN 7
struct poly_peer_profile {
    bool known;
    uint8_t peer[POLY_PEER_ID_LEN];
    enum poly_profile profile;
};
static inline enum poly_profile poly_peer_lookup(struct poly_peer_profile *entry,
                                                 bool paired, const uint8_t *peer) {
    if (!paired || !peer || !entry->known ||
        memcmp(entry->peer, peer, POLY_PEER_ID_LEN) != 0) {
        memset(entry, 0, sizeof(*entry));
        return POLY_PASSTHROUGH;
    }
    return entry->profile;
}
static inline void poly_peer_remember(struct poly_peer_profile *entry,
                                      bool paired, const uint8_t *peer,
                                      enum poly_profile profile) {
    if (!paired || !peer || (profile != POLY_APPLE && profile != POLY_WINDOWS)) {
        memset(entry, 0, sizeof(*entry));
        return;
    }
    memcpy(entry->peer, peer, POLY_PEER_ID_LEN);
    entry->profile = profile;
    entry->known = true;
}

/* Cancel on endpoint/identity/connectivity change, even if both devices happen
 * to use the same OS profile. USB identity is intentionally never remembered. */
struct poly_route {
    int slot; /* -1 = USB, -2 = unavailable */
    uint8_t peer[POLY_PEER_ID_LEN];
};
static inline bool poly_route_equal(const struct poly_route *a, const struct poly_route *b) {
    return a->slot == b->slot &&
           (a->slot < 0 || !memcmp(a->peer, b->peer, POLY_PEER_ID_LEN));
}
static inline void poly_route_sync(struct poly_state *s, struct poly_route *previous,
                                  const struct poly_route *current, enum poly_profile desired,
                                  bool force_cancel) {
    if (force_cancel || !poly_route_equal(previous, current) || s->profile != desired)
        poly_select(s, desired);
    *previous = *current;
}
#endif
