/* Export the actual firmware planner for independent native Windows validation. */
#include "native.h"
#include <stdio.h>
#include <string.h>
int main(int argc, char **argv) {
    if(argc>1 && !strcmp(argv[1],"--literals")) {
        puts("literal,step,usage,mods");
        const unsigned keys[]={PN_SEMI,PN_QUOTE,PN_COMMA,PN_DOT,PN_SLASH};
        for(unsigned i=0;i<5;i++){
            struct poly_plan plan=poly_literal_plan(POLY_WINDOWS,keys[i]);
            for(unsigned j=0;j<plan.count;j++) printf("%u,%u,%u,%u\n",keys[i],j,plan.keys[j].usage,plan.keys[j].mods);
        }
        return 0;
    }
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
