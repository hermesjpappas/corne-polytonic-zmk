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
/* A bounded history preserves typed punctuation for literal fallback and
 * lets Backspace undo exactly one input, including same-class replacements. */
#define POLY_HISTORY_MAX 8
struct poly_entry { uint8_t mark, literal; };
struct poly_state {
    enum poly_profile profile;
    uint8_t pending, count;
    struct poly_entry history[POLY_HISTORY_MAX];
};
struct poly_output { enum poly_result result; uint8_t marks; };

static inline void poly_cancel(struct poly_state *s) { s->pending = 0; s->count = 0; }
static inline void poly_select(struct poly_state *s, enum poly_profile profile) {
    poly_cancel(s);
    s->profile = profile;
}
/* Production composition: last mark of each class wins. Preserve the full
 * short input history so a failed composition can replay literal punctuation.
 * A nonzero literal is a physical punctuation usage; explicit mark-only
 * shortcuts have literal zero. */
static inline uint8_t poly_group(uint8_t mark) {
    if (mark & (POLY_ACUTE | POLY_GRAVE | POLY_CIRC))
        return POLY_ACUTE | POLY_GRAVE | POLY_CIRC;
    if (mark & (POLY_SMOOTH | POLY_ROUGH | POLY_DIA))
        return POLY_SMOOTH | POLY_ROUGH | POLY_DIA;
    return POLY_SUB;
}
static inline void poly_rebuild(struct poly_state *s) {
    s->pending = 0;
    for (unsigned i = 0; i < s->count; ++i) {
        uint8_t mark = s->history[i].mark;
        s->pending = (uint8_t)((s->pending & ~poly_group(mark)) | mark);
    }
}
static inline bool poly_buffer_add(struct poly_state *s, enum poly_mark mark, uint8_t literal) {
    if (s->profile == POLY_PASSTHROUGH || !mark || mark > POLY_SUB ||
        (mark & (mark - 1)) || s->count >= POLY_HISTORY_MAX) return false;
    s->history[s->count++] = (struct poly_entry){mark, literal};
    poly_rebuild(s);
    return true;
}
static inline bool poly_buffer_pop(struct poly_state *s) {
    if (!s->count) return false;
    --s->count;
    poly_rebuild(s);
    return true;
}
static inline bool poly_double_literal(const struct poly_state *s, uint8_t literal) {
    return literal && s->count && s->history[s->count-1].literal == literal;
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
