#ifndef CORNE_POLYTONIC_COMPOSE_H
#define CORNE_POLYTONIC_COMPOSE_H
#include <stdbool.h>
#include <stdint.h>

/* Portable prefix state machine. No HID calls, timers, or host assumptions. */
enum poly_mark {
    POLY_ACUTE = 1u << 0, POLY_GRAVE = 1u << 1, POLY_CIRC = 1u << 2,
    POLY_SMOOTH = 1u << 3, POLY_ROUGH = 1u << 4, POLY_DIA = 1u << 5,
    POLY_SUB = 1u << 6
};
enum poly_profile { POLY_PASSTHROUGH, POLY_APPLE, POLY_WINDOWS };
enum poly_result { POLY_PLAIN, POLY_COMPOSE, POLY_REJECT };
struct poly_state { enum poly_profile profile; uint8_t pending; };
struct poly_output { enum poly_result result; uint8_t marks; };

static inline void poly_cancel(struct poly_state *s) { s->pending = 0; }
static inline void poly_select(struct poly_state *s, enum poly_profile profile) {
    poly_cancel(s);
    s->profile = profile;
}
static inline bool poly_mark_key(struct poly_state *s, enum poly_mark mark) {
    const uint8_t accent = POLY_ACUTE | POLY_GRAVE | POLY_CIRC;
    const uint8_t top = POLY_SMOOTH | POLY_ROUGH | POLY_DIA;
    uint8_t group;
    if (s->profile == POLY_PASSTHROUGH) return false;
    switch (mark) {
    case POLY_ACUTE: case POLY_GRAVE: case POLY_CIRC: group = accent; break;
    case POLY_SMOOTH: case POLY_ROUGH: case POLY_DIA: group = top; break;
    case POLY_SUB: group = POLY_SUB; break;
    default: return false;
    }
    if (s->pending & mark) s->pending &= (uint8_t)~mark;
    else s->pending = (uint8_t)((s->pending & ~group) | mark);
    return true;
}

/* US physical letter positions in the native Greek layout. Shift is separate. */
static inline struct poly_output poly_commit(struct poly_state *s, char key, bool upper) {
    const uint8_t marks = s->pending;
    poly_cancel(s);
    if (s->profile == POLY_PASSTHROUGH || !marks)
        return (struct poly_output){POLY_PLAIN, 0};
    if (key >= 'A' && key <= 'Z') { key += 'a' - 'A'; upper = true; }
    bool vowel = key == 'a' || key == 'e' || key == 'h' || key == 'i' ||
                 key == 'o' || key == 'y' || key == 'v';
    bool valid = vowel || (key == 'r' &&
                 (marks == POLY_ROUGH || (!upper && marks == POLY_SMOOTH)));
    if ((marks & POLY_CIRC) && (key == 'e' || key == 'o')) valid = false;
    if ((marks & POLY_DIA) && key != 'i' && key != 'y') valid = false;
    if ((marks & POLY_SUB) && key != 'a' && key != 'h' && key != 'v') valid = false;
    /* Do not emit unsupported precomposed capitals or diaeresis+subscript. */
    if (upper && key == 'y' && (marks & POLY_SMOOTH)) valid = false;
    if (upper && (marks & POLY_CIRC) && !(marks & (POLY_SMOOTH | POLY_ROUGH))) valid = false;
    if (upper && (marks & POLY_DIA) && (marks & (POLY_ACUTE | POLY_GRAVE | POLY_CIRC))) valid = false;
    if (upper && (marks & POLY_SUB) && (marks & (POLY_ACUTE | POLY_GRAVE | POLY_CIRC)) &&
        !(marks & (POLY_SMOOTH | POLY_ROUGH))) valid = false;
    /* Apple's desktop native state table returned U+1F6C instead of U+1F6A
     * for this exact case; no alternate dead-key path was found. Until the
     * mobile layout is checked, fail closed rather than emit the wrong accent. */
    if (s->profile == POLY_APPLE && upper && key == 'v' && marks == (POLY_SMOOTH | POLY_GRAVE))
        valid = false;
    return (struct poly_output){valid ? POLY_COMPOSE : POLY_REJECT, valid ? marks : 0};
}
#endif
