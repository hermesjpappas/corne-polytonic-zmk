#include "native.h"
#include <assert.h>
#include <stdio.h>
static void expect(enum poly_profile p, unsigned marks, unsigned n, unsigned key, unsigned mods) {
    struct poly_plan plan = poly_native_plan(p, marks);
    assert(plan.count == n);
    if(n) { assert(plan.keys[0].usage == key); assert(plan.keys[0].mods == mods); }
}
int main(void) {
    expect(POLY_PASSTHROUGH, POLY_ACUTE, 0, 0, 0);
    expect(POLY_WINDOWS, POLY_ACUTE, 1, PN_SEMI, 0);
    expect(POLY_WINDOWS, POLY_GRAVE, 1, PN_RB, 0);
    expect(POLY_WINDOWS, POLY_CIRC, 1, PN_LB, 0);
    expect(POLY_WINDOWS, POLY_ROUGH | POLY_ACUTE | POLY_SUB, 1, PN_SLASH, PN_SHIFT | PN_ALTGR);
    expect(POLY_WINDOWS, POLY_SMOOTH | POLY_GRAVE, 1, PN_BS, 0);
    expect(POLY_WINDOWS, POLY_SMOOTH | POLY_CIRC, 1, PN_EQUAL, 0);
    expect(POLY_WINDOWS, POLY_SUB | POLY_ACUTE, 1, PN_Q, PN_ALTGR);
    expect(POLY_WINDOWS, POLY_DIA, 1, PN_SEMI, PN_SHIFT);
    expect(POLY_WINDOWS, POLY_DIA | POLY_CIRC, 1, PN_GRAVE, PN_ALTGR);
    expect(POLY_APPLE, POLY_ROUGH | POLY_ACUTE | POLY_SUB, 3, PN_QUOTE, PN_SHIFT);
    struct poly_plan apple = poly_native_plan(POLY_APPLE, POLY_ROUGH | POLY_ACUTE | POLY_SUB);
    assert(apple.keys[1].usage == PN_SEMI && apple.keys[1].mods == 0);
    assert(apple.keys[2].usage == PN_LB && apple.keys[2].mods == PN_SHIFT);
    expect(POLY_APPLE, POLY_DIA | POLY_SUB, 0, 0, 0);
    expect(POLY_WINDOWS, POLY_ACUTE | POLY_GRAVE, 0, 0, 0);
    unsigned accepted = 0;
    for (unsigned m = 1; m < 256; ++m) {
        struct poly_plan a = poly_native_plan(POLY_APPLE, m);
        struct poly_plan w = poly_native_plan(POLY_WINDOWS, m);
        assert(a.count <= 3 && w.count <= 1);
        assert((a.count != 0) == (w.count != 0));
        if (a.count) ++accepted;
    }
    assert(accepted == 27);
    puts("Native sequence planner assertions passed");
    return 0;
}
