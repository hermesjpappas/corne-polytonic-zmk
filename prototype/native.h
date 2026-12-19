#ifndef CORNE_POLYTONIC_NATIVE_H
#define CORNE_POLYTONIC_NATIVE_H
#include "compose.h"

/* USB HID keyboard page usage IDs and modifier bits, independent of ZMK. */
enum { PN_Q=0x14, PN_W=0x1a, PN_SPACE=0x2c, PN_BACKSPACE=0x2a, PN_MINUS=0x2d, PN_EQUAL=0x2e,
       PN_LB=0x2f, PN_RB=0x30, PN_BS=0x31, PN_SEMI=0x33,
       PN_QUOTE=0x34, PN_GRAVE=0x35, PN_COMMA=0x36, PN_DOT=0x37, PN_SLASH=0x38,
       PN_SHIFT=0x02, PN_ALTGR=0x40 };
#define POLY_SHIFT_MODS 0x22u
struct poly_symbol_latch { uint8_t swallowed; };
static inline uint8_t poly_symbol_bit(unsigned usage) {
    switch (usage) {
    case PN_SEMI: return 1u;
    case PN_QUOTE: return 2u;
    case PN_COMMA: return 4u;
    case PN_DOT: return 8u;
    case PN_SLASH: return 16u;
    case PN_BACKSPACE: return 32u;
    default: return 0;
    }
}
static inline enum poly_mark poly_symbol_mark(unsigned usage, unsigned mods) {
    if (mods & ~POLY_SHIFT_MODS) return 0;
    bool shift = (mods & POLY_SHIFT_MODS) != 0;
    switch (usage) {
    case PN_SEMI: return shift ? POLY_DIA : POLY_ACUTE;
    case PN_QUOTE: return shift ? 0 : POLY_GRAVE;
    case PN_COMMA: return shift ? 0 : POLY_SMOOTH;
    case PN_DOT: return shift ? 0 : POLY_ROUGH;
    case PN_SLASH: return shift ? POLY_SUB : POLY_CIRC;
    default: return 0;
    }
}
/* Record the physical down event, not the current mode/modifiers at release. */
static inline bool poly_symbol_press(struct poly_symbol_latch *latch,
        struct poly_state *s, unsigned usage, unsigned mods) {
    enum poly_mark mark = poly_symbol_mark(usage, mods);
    if (!mark || !poly_buffer_add(s, mark, (mods & POLY_SHIFT_MODS) ? 0 : (uint8_t)usage)) return false;
    latch->swallowed |= poly_symbol_bit(usage);
    return true;
}
/* Backspace cancels a buffered mark without deleting prior text. Physical
 * release must be swallowed even if the profile or pending state changed. */
static inline bool poly_cancel_backspace(struct poly_symbol_latch *latch,
        struct poly_state *s, unsigned usage, unsigned mods) {
    if (usage != PN_BACKSPACE || (mods & ~POLY_SHIFT_MODS) ||
        s->profile == POLY_PASSTHROUGH || !s->pending) return false;
    if (!poly_buffer_pop(s)) poly_cancel(s);
    latch->swallowed |= poly_symbol_bit(usage);
    return true;
}
static inline bool poly_symbol_release(struct poly_symbol_latch *latch, unsigned usage) {
    uint8_t bit = poly_symbol_bit(usage);
    bool was_swallowed = (latch->swallowed & bit) != 0;
    latch->swallowed &= (uint8_t)~bit;
    return was_swallowed;
}
struct poly_stroke { uint8_t usage, mods; };
struct poly_plan { uint8_t count; struct poly_stroke keys[3]; };
static inline void poly_add(struct poly_plan *p, uint8_t usage, uint8_t mods) {
    if (p->count < 3) p->keys[p->count++] = (struct poly_stroke){usage, mods};
}
/* Literal output, not raw physical dead keys. Verified against the native
 * macOS and Windows polytonic layout APIs. iPadOS still needs physical tests.
 * Windows consumes the synthetic Space to resolve its punctuation dead keys;
 * the user's subsequent real Space remains a separate event. */
static inline struct poly_plan poly_literal_plan(enum poly_profile profile, uint8_t usage) {
    struct poly_plan p = {0};
    if (profile != POLY_APPLE && profile != POLY_WINDOWS) return p;
    if (usage == PN_COMMA || usage == PN_DOT) poly_add(&p, usage, 0);
    else if (usage == PN_SEMI || usage == PN_QUOTE || usage == PN_SLASH) {
        if (profile == POLY_APPLE) poly_add(&p, usage, PN_ALTGR);
        else {
            poly_add(&p, usage == PN_SEMI ? PN_Q : usage, 0);
            poly_add(&p, PN_SPACE, 0);
        }
    }
    return p;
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
