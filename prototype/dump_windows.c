/* Export the actual firmware planner for independent native Windows validation. */
#include "native.h"
#include <stdio.h>
int main(void) {
    puts("key,upper,marks,usage,mods");
    const char *letters = "aehiorvy";
    for (const char *k = letters; *k; ++k)
        for (unsigned upper = 0; upper < 2; ++upper)
            for (unsigned m = 1; m < 128; ++m) {
                struct poly_plan plan = poly_native_plan(POLY_WINDOWS, m);
                if (!plan.count) continue;
                struct poly_state s = {.profile = POLY_WINDOWS, .pending = m};
                if (poly_commit(&s,*k,upper).result != POLY_COMPOSE) continue;
                if (plan.count != 1) return 1;
                printf("%c,%u,%u,%u,%u\n", *k, upper, m,
                    plan.keys[0].usage, plan.keys[0].mods);
            }
    return 0;
}
