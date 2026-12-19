#include "profile_memory.h"
#include <assert.h>
#include <stdio.h>
int main(void) {
    const uint8_t a[] = {0,1,2,3,4,5,6}, b[] = {1,1,2,3,4,5,6};
    const uint8_t c[] = {0,6,5,4,3,2,1};
    struct poly_peer_profile slots[3] = {0};
    struct poly_state s = {0};
    struct poly_route previous = {.slot = -2}, device_a = {.slot = 0},
        device_b = {.slot = 1}, work = {.slot = 2}, disconnected = {.slot = -2},
        usb = {.slot = -1};
    memcpy(device_a.peer,a,sizeof(a)); memcpy(device_b.peer,b,sizeof(b)); memcpy(work.peer,c,sizeof(c));
    assert(poly_peer_lookup(&slots[0], true, a) == POLY_PASSTHROUGH);
    poly_peer_remember(&slots[0],true,a,POLY_APPLE);
    poly_peer_remember(&slots[1],true,b,POLY_APPLE);
    poly_route_sync(&s,&previous,&device_a,poly_peer_lookup(&slots[0],true,a),false);
    assert(s.profile == POLY_APPLE);
    assert(poly_buffer_add(&s, POLY_ACUTE, 0));
    poly_route_sync(&s,&previous,&device_a,POLY_APPLE,false);
    assert(s.pending == POLY_ACUTE);
    poly_route_sync(&s,&previous,&device_b,poly_peer_lookup(&slots[1],true,b),false);
    assert(!s.pending && s.profile == POLY_APPLE); /* same OS, different host */
    assert(poly_buffer_add(&s, POLY_GRAVE, 0));
    poly_route_sync(&s,&previous,&work,poly_peer_lookup(&slots[2],true,c),false);
    assert(!s.pending && s.profile == POLY_PASSTHROUGH);
    poly_route_sync(&s,&previous,&device_a,poly_peer_lookup(&slots[0],true,a),false);
    assert(s.profile == POLY_APPLE);
    assert(poly_buffer_add(&s, POLY_ACUTE, 0));
    poly_route_sync(&s,&previous,&disconnected,POLY_PASSTHROUGH,true);
    assert(!s.pending && s.profile == POLY_PASSTHROUGH);
    poly_route_sync(&s,&previous,&device_a,poly_peer_lookup(&slots[0],true,a),false);
    assert(s.profile == POLY_APPLE); /* same paired device reconnects */
    poly_peer_remember(&slots[0],true,a,POLY_PASSTHROUGH);
    assert(poly_peer_lookup(&slots[0],true,a) == POLY_PASSTHROUGH);
    poly_peer_remember(&slots[0],true,a,POLY_WINDOWS);
    assert(poly_peer_lookup(&slots[0],true,a) == POLY_WINDOWS);
    assert(poly_peer_lookup(&slots[0],true,b) == POLY_PASSTHROUGH); /* same slot different identity */
    assert(poly_peer_lookup(&slots[0],true,a) == POLY_PASSTHROUGH);
    poly_peer_remember(&slots[1],true,b,POLY_APPLE);
    assert(poly_peer_lookup(&slots[1],false,NULL) == POLY_PASSTHROUGH); /* bond cleared */
    assert(poly_peer_lookup(&slots[1],true,b) == POLY_PASSTHROUGH);
    poly_peer_remember(&slots[2],false,NULL,POLY_WINDOWS);
    assert(poly_peer_lookup(&slots[2],true,c) == POLY_PASSTHROUGH);
    poly_route_sync(&s,&previous,&usb,POLY_PASSTHROUGH,true);
    assert(s.profile == POLY_PASSTHROUGH);
    poly_select(&s,POLY_WINDOWS); /* USB manual mode only */
    assert(poly_buffer_add(&s, POLY_ACUTE, 0));
    poly_route_sync(&s,&previous,&usb,s.profile,false);
    assert(s.pending == POLY_ACUTE);
    poly_route_sync(&s,&previous,&usb,POLY_PASSTHROUGH,true);
    assert(!s.pending && s.profile == POLY_PASSTHROUGH);
    puts("Session profile routing, identity isolation, bond clear, reconnect and USB checks passed");
    return 0;
}
