#include "native.h"
#include <assert.h>
#include <stdio.h>
int main(void) {
    const unsigned keys[] = {PN_SEMI, PN_QUOTE, PN_COMMA, PN_DOT, PN_SLASH};
    const enum poly_mark plain[] = {POLY_ACUTE, POLY_GRAVE, POLY_SMOOTH, POLY_ROUGH, POLY_CIRC};
    const enum poly_mark shifted[] = {POLY_DIA, 0, 0, 0, POLY_SUB};
    unsigned cases = 0;
    for (unsigned p = POLY_PASSTHROUGH; p <= POLY_WINDOWS; ++p) {
        for (unsigned i = 0; i < 5; ++i) {
            for (unsigned mods = 0; mods < 256; ++mods) {
                struct poly_state s = {.profile = p};
                struct poly_symbol_latch l = {0};
                enum poly_mark mark = (p == POLY_PASSTHROUGH || (mods & ~POLY_SHIFT_MODS)) ? 0 :
                    ((mods & POLY_SHIFT_MODS) ? shifted[i] : plain[i]);
                assert(poly_symbol_press(&l, &s, keys[i], mods) == (mark != 0));
                assert(s.pending == mark);
                /* A BT/profile change between down and up must still swallow the matching up. */
                poly_select(&s, POLY_PASSTHROUGH);
                assert(poly_symbol_release(&l, keys[i]) == (mark != 0));
                assert(!poly_symbol_release(&l, keys[i]));
                assert(!l.swallowed);
                ++cases;
            }
        }
    }
    struct poly_state s = {.profile = POLY_WINDOWS};
    struct poly_symbol_latch l = {0};
    assert(poly_symbol_press(&l, &s, PN_DOT, 0));
    assert(poly_symbol_press(&l, &s, PN_SEMI, 0));
    assert(poly_symbol_press(&l, &s, PN_SLASH, PN_SHIFT));
    assert(poly_symbol_release(&l, PN_SEMI));
    assert(poly_symbol_release(&l, PN_DOT));
    assert(poly_symbol_release(&l, PN_SLASH));
    struct poly_output o = poly_commit(&s,'a',false);
    assert(o.result == POLY_COMPOSE && o.marks == (POLY_ROUGH|POLY_ACUTE|POLY_SUB));
    assert(poly_symbol_press(&l, &s, PN_DOT, 0));
    assert(poly_symbol_release(&l, PN_DOT));
    assert(poly_symbol_press(&l, &s, PN_SEMI, 0));
    assert(poly_symbol_release(&l, PN_SEMI));
    assert(poly_double_literal(&s, PN_SEMI));
    assert(!poly_double_literal(&s, PN_QUOTE));
    assert(poly_cancel_backspace(&l, &s, PN_BACKSPACE, 0));
    assert(poly_symbol_release(&l, PN_BACKSPACE));
    assert(s.pending == POLY_ROUGH && s.count == 1);
    assert(poly_symbol_press(&l, &s, PN_QUOTE, 0));
    assert(poly_symbol_release(&l, PN_QUOTE));
    assert(poly_commit(&s,'a',false).marks == (POLY_ROUGH|POLY_GRAVE));
    assert(poly_buffer_add(&s,POLY_ACUTE,PN_SEMI));
    assert(poly_buffer_add(&s,POLY_GRAVE,PN_QUOTE));
    assert(s.pending == POLY_GRAVE);
    assert(poly_buffer_pop(&s) && s.pending == POLY_ACUTE);
    assert(poly_buffer_pop(&s) && !s.pending);
    assert(!poly_buffer_pop(&s));
    for(unsigned i=0;i<POLY_HISTORY_MAX;i++) assert(poly_buffer_add(&s,POLY_ACUTE,PN_SEMI));
    assert(!poly_buffer_add(&s,POLY_CIRC,PN_SLASH));
    poly_cancel(&s);
    for (unsigned p = POLY_PASSTHROUGH; p <= POLY_WINDOWS; ++p) {
        for (unsigned mods = 0; mods < 256; ++mods) {
            poly_select(&s, p);
            poly_buffer_add(&s, POLY_ACUTE, 0);
            bool handled = poly_cancel_backspace(&l, &s, PN_BACKSPACE, mods);
            assert(handled == (p != POLY_PASSTHROUGH && !(mods & ~POLY_SHIFT_MODS)));
            if (handled) assert(!s.pending);
            poly_select(&s, POLY_PASSTHROUGH);
            assert(poly_symbol_release(&l, PN_BACKSPACE) == handled);
        }
    }
    poly_select(&s, POLY_APPLE);
    assert(!poly_cancel_backspace(&l, &s, PN_BACKSPACE, 0));
    assert(!poly_symbol_release(&l, PN_BACKSPACE));
    printf("%u base symbol/profile/modifier cases passed plus sequence regressions\n", cases);
    return 0;
}
