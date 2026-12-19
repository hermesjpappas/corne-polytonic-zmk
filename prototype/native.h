#ifndef CORNE_POLYTONIC_NATIVE_H
#define CORNE_POLYTONIC_NATIVE_H
#include "compose.h"

/* USB HID keyboard page usage IDs and modifier bits, independent of ZMK. */
enum { PN_Q=0x14, PN_W=0x1a, PN_MINUS=0x2d, PN_EQUAL=0x2e,
       PN_LB=0x2f, PN_RB=0x30, PN_BS=0x31, PN_SEMI=0x33,
       PN_QUOTE=0x34, PN_GRAVE=0x35, PN_SLASH=0x38,
       PN_SHIFT=0x02, PN_ALTGR=0x40 };
struct poly_stroke { uint8_t usage, mods; };
struct poly_plan { uint8_t count; struct poly_stroke keys[3]; };
static inline void poly_add(struct poly_plan *p, uint8_t usage, uint8_t mods) {
    if (p->count < 3) p->keys[p->count++] = (struct poly_stroke){usage, mods};
}
static inline struct poly_plan poly_native_plan(enum poly_profile profile, uint8_t marks) {
    struct poly_plan p = {0};
    uint8_t a = marks & (POLY_ACUTE | POLY_GRAVE | POLY_CIRC);
    uint8_t b = marks & (POLY_SMOOTH | POLY_ROUGH | POLY_DIA);
    bool sub = (marks & POLY_SUB) != 0;
    if (!marks || (marks & 0x80) || (a && (a & (a-1))) ||
        (b && (b & (b-1))) || (sub && b == POLY_DIA)) return p;
    if (profile == POLY_APPLE) {
        /* macOS reference; iOS/iPadOS must be independently validated. */
        if (b == POLY_DIA) poly_add(&p, PN_SEMI, PN_SHIFT);
        else if (b) poly_add(&p, PN_QUOTE, b == POLY_ROUGH ? PN_SHIFT : 0);
        if (a) poly_add(&p, a == POLY_ACUTE ? PN_SEMI :
                            a == POLY_GRAVE ? PN_RB : PN_LB, 0);
        if (sub) poly_add(&p, PN_LB, PN_SHIFT);
        return p;
    }
    if (profile != POLY_WINDOWS) return p;
    if (b == POLY_DIA) {
        if (!a) poly_add(&p, PN_SEMI, PN_SHIFT);
        else poly_add(&p, PN_GRAVE, a == POLY_ACUTE ? 0 :
                                      a == POLY_GRAVE ? PN_SHIFT : PN_ALTGR);
    } else if (b) {
        poly_add(&p, a == POLY_ACUTE ? PN_SLASH : a == POLY_GRAVE ? PN_BS :
                     a == POLY_CIRC ? PN_EQUAL : PN_QUOTE,
                     (b == POLY_ROUGH ? PN_SHIFT : 0) | (sub ? PN_ALTGR : 0));
    } else if (a) {
        poly_add(&p, a == POLY_ACUTE ? (sub ? PN_Q : PN_SEMI) :
                     a == POLY_GRAVE ? PN_RB : PN_LB, sub ? PN_ALTGR : 0);
    } else if (sub) poly_add(&p, PN_LB, PN_SHIFT);
    return p;
}
#endif
