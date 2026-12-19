#include "compose.h"
#include <assert.h>
#include <stdio.h>

int main(void) {
    struct poly_state s = {0};
    assert(!poly_buffer_add(&s, POLY_ACUTE, 0));
    assert(poly_commit(&s, 'a', false).result == POLY_PLAIN);
    unsigned checks = 2;
    const enum poly_mark marks[] = {POLY_ACUTE, POLY_GRAVE, POLY_CIRC, POLY_SMOOTH, POLY_ROUGH, POLY_DIA, POLY_SUB};
    for (unsigned profile = POLY_APPLE; profile <= POLY_WINDOWS; ++profile) {
        poly_select(&s, (enum poly_profile)profile);
        for (unsigned i = 0; i < 7; ++i) {
            assert(poly_buffer_add(&s, marks[i], 0));
            assert(s.pending == marks[i]);
            assert(poly_buffer_pop(&s));
            assert(s.pending == 0);
            checks += 4;
        }
        const enum poly_mark trio[] = {POLY_ROUGH, POLY_ACUTE, POLY_SUB};
        for (unsigned i = 0; i < 3; ++i) for (unsigned j = 0; j < 3; ++j) {
            if (i == j) continue;
            unsigned k = 3 - i - j;
            poly_buffer_add(&s, trio[i], 0); poly_buffer_add(&s, trio[j], 0); poly_buffer_add(&s, trio[k], 0);
            struct poly_output out = poly_commit(&s, 'a', false);
            assert(out.result == POLY_COMPOSE && out.marks == (POLY_ROUGH | POLY_ACUTE | POLY_SUB));
            assert(s.pending == 0); checks += 2;
        }
        poly_buffer_add(&s, POLY_ACUTE, 0); poly_buffer_add(&s, POLY_GRAVE, 0);
        assert(s.pending == POLY_GRAVE); ++checks;
        poly_buffer_add(&s, POLY_SMOOTH, 0); poly_buffer_add(&s, POLY_DIA, 0);
        assert(s.pending == (POLY_GRAVE | POLY_DIA)); ++checks;
        assert(poly_commit(&s, 'i', false).result == POLY_COMPOSE); ++checks;
        poly_buffer_add(&s, POLY_CIRC, 0); assert(poly_commit(&s, 'e', false).result == POLY_REJECT); ++checks;
        poly_buffer_add(&s, POLY_SUB, 0); assert(poly_commit(&s, 'i', false).result == POLY_REJECT); ++checks;
        poly_buffer_add(&s, POLY_DIA, 0); assert(poly_commit(&s, 'a', false).result == POLY_REJECT); ++checks;
        poly_buffer_add(&s, POLY_ROUGH, 0); assert(poly_commit(&s, 'R', true).result == POLY_COMPOSE); ++checks;
        poly_buffer_add(&s, POLY_SMOOTH, 0); assert(poly_commit(&s, 'R', true).result == POLY_REJECT); ++checks;
        poly_buffer_add(&s, POLY_ACUTE, 0); assert(poly_commit(&s, 'b', false).result == POLY_REJECT); ++checks;
        poly_buffer_add(&s, POLY_SMOOTH, 0); poly_buffer_add(&s, POLY_GRAVE, 0);
        assert(poly_commit(&s,'v',true).result == (profile == POLY_APPLE ? POLY_REJECT : POLY_COMPOSE)); ++checks;
        poly_buffer_add(&s, POLY_SUB, 0); poly_cancel(&s); assert(s.pending == 0); ++checks;
        poly_buffer_add(&s, POLY_ROUGH, 0); poly_select(&s, POLY_PASSTHROUGH); assert(s.pending == 0); ++checks;
    }
    printf("%u assertions passed\n", checks);
    return 0;
}
