#include "compose.h"
#include <assert.h>
#include <stdio.h>

int main(void) {
    struct poly_state s = {0};
    assert(!poly_mark_key(&s, POLY_ACUTE));
    assert(poly_commit(&s, 'a', false).result == POLY_PLAIN);
    unsigned checks = 2;
    const enum poly_mark marks[] = {POLY_ACUTE, POLY_GRAVE, POLY_CIRC, POLY_SMOOTH, POLY_ROUGH, POLY_DIA, POLY_SUB};
    for (unsigned profile = POLY_APPLE; profile <= POLY_WINDOWS; ++profile) {
        poly_select(&s, (enum poly_profile)profile);
        for (unsigned i = 0; i < 7; ++i) {
            assert(poly_mark_key(&s, marks[i]));
            assert(s.pending == marks[i]);
            assert(poly_mark_key(&s, marks[i]));
            assert(s.pending == 0);
            checks += 4;
        }
        const enum poly_mark trio[] = {POLY_ROUGH, POLY_ACUTE, POLY_SUB};
        for (unsigned i = 0; i < 3; ++i) for (unsigned j = 0; j < 3; ++j) {
            if (i == j) continue;
            unsigned k = 3 - i - j;
            poly_mark_key(&s, trio[i]); poly_mark_key(&s, trio[j]); poly_mark_key(&s, trio[k]);
            struct poly_output out = poly_commit(&s, 'a', false);
            assert(out.result == POLY_COMPOSE && out.marks == (POLY_ROUGH | POLY_ACUTE | POLY_SUB));
            assert(s.pending == 0); checks += 2;
        }
        poly_mark_key(&s, POLY_ACUTE); poly_mark_key(&s, POLY_GRAVE);
        assert(s.pending == POLY_GRAVE); ++checks;
        poly_mark_key(&s, POLY_SMOOTH); poly_mark_key(&s, POLY_DIA);
        assert(s.pending == (POLY_GRAVE | POLY_DIA)); ++checks;
        assert(poly_commit(&s, 'i', false).result == POLY_COMPOSE); ++checks;
        poly_mark_key(&s, POLY_CIRC); assert(poly_commit(&s, 'e', false).result == POLY_REJECT); ++checks;
        poly_mark_key(&s, POLY_SUB); assert(poly_commit(&s, 'i', false).result == POLY_REJECT); ++checks;
        poly_mark_key(&s, POLY_DIA); assert(poly_commit(&s, 'a', false).result == POLY_REJECT); ++checks;
        poly_mark_key(&s, POLY_ROUGH); assert(poly_commit(&s, 'R', true).result == POLY_COMPOSE); ++checks;
        poly_mark_key(&s, POLY_SMOOTH); assert(poly_commit(&s, 'R', true).result == POLY_REJECT); ++checks;
        poly_mark_key(&s, POLY_ACUTE); assert(poly_commit(&s, 'b', false).result == POLY_REJECT); ++checks;
        poly_mark_key(&s, POLY_SMOOTH); poly_mark_key(&s, POLY_GRAVE);
        assert(poly_commit(&s,'v',true).result == (profile == POLY_APPLE ? POLY_REJECT : POLY_COMPOSE)); ++checks;
        poly_mark_key(&s, POLY_SUB); poly_cancel(&s); assert(s.pending == 0); ++checks;
        poly_mark_key(&s, POLY_ROUGH); poly_select(&s, POLY_PASSTHROUGH); assert(s.pending == 0); ++checks;
    }
    printf("%u assertions passed\n", checks);
    return 0;
}
