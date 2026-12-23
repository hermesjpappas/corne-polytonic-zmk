#define POLY_DRIVER_TEST
#include "../src/behavior_polytonic.c"
#include <stdio.h>
static void press(const char *n,unsigned k) {
    struct zmk_behavior_binding b = {.behavior_dev=n,.param1=k};
    assert(api.binding_pressed(&b,(struct zmk_behavior_binding_event){.timestamp=fake_clock})==0);
}
static void release(const char *n,unsigned k) {
    struct zmk_behavior_binding b = {.behavior_dev=n,.param1=k};
    assert(api.binding_released(&b,(struct zmk_behavior_binding_event){.timestamp=fake_clock})==0);
}
static void tap(const char *n,unsigned k) { press(n,k); release(n,k); }
static void clear_reports(void) { fake_report_count=0; }
static void expect(unsigned i,unsigned key,bool down,unsigned mods) {
    assert(i<fake_report_count);
    assert(fake_reports[i].key.keycode==key);
    assert(fake_reports[i].key.state==down);
    assert(fake_reports[i].effective_mods==mods);
}
static void switch_ble(unsigned i) {
    fake_active_slot=i;
    fake_endpoint=(struct zmk_endpoint_instance){.transport=ZMK_TRANSPORT_BLE,.ble={.profile_index=(int)i}};
    ble_changed(NULL); endpoint_changed(NULL);
}
static void shift(bool down) { if(down) press("key",0xe1); else release("key",0xe1); }
static void symbol(unsigned k,bool shifted) {
    if(shifted) shift(true);
    tap("symbol",k);
    if(shifted) shift(false);
}
static void expect_tap(unsigned i,unsigned key,unsigned mods) {
    expect(i,key,true,mods);expect(i+1,key,false,mods);
}
static void reset_apple(void) {
    tap("ctl",PT_APPLE);clear_reports();
}
static void letter(unsigned usage,bool upper) {
    if(upper) shift(true);
    tap("key",usage);
    if(upper) shift(false);
}
/* Every supported native mark combination in every ordering. The pure
 * planner's repertoire is unchanged; exercise the actual suffix driver. */
static unsigned suffix_cases;
static void check_orders(unsigned usage,bool upper,enum poly_profile profile,
                         uint8_t marks,uint8_t order[3],unsigned n,uint8_t remaining) {
    if (remaining) {
        for (unsigned bit=1;bit<=POLY_SUB;bit<<=1) if (remaining&bit) {
            assert(n<3);order[n]=(uint8_t)bit;
            check_orders(usage,upper,profile,marks,order,n+1,(uint8_t)(remaining&~bit));
        }
        return;
    }
    clear_reports();tap("ctl",profile==POLY_APPLE?PT_APPLE:PT_WINDOWS);
    letter(usage,upper);
    for(unsigned i=0;i<n;i++) {clear_reports();tap("ctl",order[i]);}
    assert(suffix_key==usage && rendered_marks==marks && rendered_count==n && !fake_mask);
    ++suffix_cases;
}
static void all_orders(void) {
    const unsigned letters[]={4,8,11,12,18,28,25,21};
    for(enum poly_profile profile=POLY_APPLE;profile<=POLY_WINDOWS;profile++) {
        unsigned supported=0;
        for(unsigned l=0;l<sizeof(letters)/sizeof(letters[0]);l++)
          for(unsigned upper=0;upper<2;upper++)
            for(unsigned marks=1;marks<128;marks++) {
                struct poly_state s={.profile=profile,.pending=(uint8_t)marks};
                struct poly_plan plan=poly_native_plan(profile,(uint8_t)marks);
                struct poly_output out=poly_commit(&s,'a'+letters[l]-4,upper!=0);
                if (out.result!=POLY_COMPOSE || !plan.count) continue;
                uint8_t order[3]={0};++supported;
                check_orders(letters[l],upper!=0,profile,(uint8_t)marks,order,0,(uint8_t)marks);
            }
        assert(supported==(profile==POLY_APPLE?208:209));
    }
}
int main(void) {
    static const struct poly_cfg key={0}, sym={.symbol=true}, ctl={.control=true};
    fake_key.config=&key; fake_symbol.config=&sym; fake_control.config=&ctl;
    for(unsigned i=0;i<3;i++){
        fake_slots[i].paired=true; fake_slots[i].connected=true;
        fake_slots[i].addr.a.val[0]=(uint8_t)(i+1);
    }
    switch_ble(0); assert(state.profile==POLY_PASSTHROUGH);
    const unsigned syms[]={PN_SEMI,PN_QUOTE,PN_COMMA,PN_DOT,PN_SLASH};
    for (unsigned i=0;i<5;i++) {
        clear_reports(); symbol(syms[i],false);
        assert(fake_report_count==2); expect_tap(0,syms[i],0);
        clear_reports(); symbol(syms[i],true);
        assert(fake_report_count==4); expect_tap(1,syms[i],PN_SHIFT);
    }
    /* Actual physical user sequence: letter is sent immediately. Each later
     * mark replaces the one remembered native grapheme, not the next letter. */
    reset_apple();letter(4,false);
    assert(fake_report_count==2 && suffix_key==4);expect_tap(0,4,0);
    clear_reports();symbol(PN_DOT,false);
    assert(fake_report_count==6);expect_tap(0,PN_BACKSPACE,0);
    expect_tap(2,PN_QUOTE,PN_SHIFT);expect_tap(4,4,0);
    clear_reports();symbol(PN_SEMI,false);
    assert(fake_report_count==8);expect_tap(0,PN_BACKSPACE,0);
    expect_tap(2,PN_QUOTE,PN_SHIFT);expect_tap(4,PN_SEMI,0);expect_tap(6,4,0);
    clear_reports();symbol(PN_SLASH,true); /* ᾅ */
    /* Shift has its own down/up; replacement uses original lowercase. */
    assert(fake_report_count==12);expect_tap(1,PN_BACKSPACE,0);
    expect_tap(3,PN_QUOTE,PN_SHIFT);expect_tap(5,PN_SEMI,0);
    expect_tap(7,PN_LB,PN_SHIFT);expect_tap(9,4,0);assert(!fake_mask);
    assert(rendered_marks==(POLY_ROUGH|POLY_ACUTE|POLY_SUB));
    clear_reports();tap("key",PN_BACKSPACE); /* undo subscript */
    assert(fake_report_count==8);expect_tap(0,PN_BACKSPACE,0);
    expect_tap(2,PN_QUOTE,PN_SHIFT);expect_tap(4,PN_SEMI,0);expect_tap(6,4,0);
    symbol(PN_QUOTE,false); /* replace acute with grave */
    assert(rendered_marks==(POLY_ROUGH|POLY_GRAVE));
    clear_reports();tap("key",PN_BACKSPACE);
    assert(rendered_marks==(POLY_ROUGH|POLY_ACUTE) && fake_report_count==8);
    clear_reports();tap("key",PN_BACKSPACE);tap("key",PN_BACKSPACE);
    assert(!state.pending && rendered_marks==0 && suffix_key==4);
    clear_reports();tap("key",PN_BACKSPACE);
    assert(fake_report_count==2 && !suffix_key);expect_tap(0,PN_BACKSPACE,0);
    /* Reverse order gives exactly the same composed marks, including caps. */
    reset_apple();letter(4,true);clear_reports();symbol(PN_SEMI,false);
    assert(fake_report_count==6);expect_tap(4,4,PN_SHIFT);
    clear_reports();symbol(PN_COMMA,false);
    assert(fake_report_count==8);expect_tap(2,PN_QUOTE,0);expect_tap(4,PN_SEMI,0);
    expect_tap(6,4,PN_SHIFT);assert(rendered_marks==(POLY_SMOOTH|POLY_ACUTE));
    reset_apple();letter(4,true);clear_reports();symbol(PN_SLASH,false);
    assert(fake_report_count==0 && state.pending==POLY_CIRC); /* unsupported alone */
    symbol(PN_DOT,false);assert(rendered_marks==(POLY_ROUGH|POLY_CIRC));
    assert(fake_report_count==8);expect_tap(6,4,PN_SHIFT);
    clear_reports();tap("key",PN_BACKSPACE); /* invalid capital circ alone: return plain */
    assert(fake_report_count==4 && rendered_marks==0);
    expect_tap(0,PN_BACKSPACE,0);expect_tap(2,4,PN_SHIFT);
    /* Diaeresis, subscript and aliases use unchanged mark bindings. */
    reset_apple();letter(12,false);clear_reports();symbol(PN_SEMI,true);
    assert(rendered_marks==POLY_DIA);expect_tap(3,PN_SEMI,PN_SHIFT);expect_tap(5,12,0);
    reset_apple();letter(25,false);clear_reports();tap("ctl",PT_SUB);
    assert(rendered_marks==POLY_SUB);expect_tap(2,PN_LB,PN_SHIFT);
    /* Unbound punctuation behaves literally, never prefixes a later vowel. */
    reset_apple();symbol(PN_SEMI,false);clear_reports();letter(4,false);
    assert(fake_report_count==4);expect_tap(0,PN_SEMI,PN_ALTGR);expect_tap(2,4,0);
    reset_apple();tap("ctl",PT_ACUTE);clear_reports();letter(4,false);
    assert(fake_report_count==2);expect_tap(0,4,0);
    for(unsigned i=0;i<5;i++){
        const unsigned following[]={5,PN_SPACE,40,30};
        for(unsigned j=0;j<4;j++){
            reset_apple();symbol(syms[i],false);tap("key",following[j]);
            assert(fake_report_count==4);expect_tap(0,syms[i],(i==0||i==1||i==4)?PN_ALTGR:0);
            expect_tap(2,following[j],0);
        }
        reset_apple();letter(4,false);symbol(syms[i],false);clear_reports();
        symbol(syms[i],false);
        assert(!suffix_key && !state.pending);
        /* Undo first mark, then emit one literal. */
        assert(fake_report_count==6);expect_tap(0,PN_BACKSPACE,0);
        expect_tap(2,4,0);expect_tap(4,syms[i],(i==0||i==1||i==4)?PN_ALTGR:0);
    }
    reset_apple();letter(8,false);clear_reports();symbol(PN_SLASH,false);
    assert(!fake_report_count);tap("key",PN_SPACE);
    assert(fake_report_count==4);expect_tap(0,PN_SLASH,PN_ALTGR);expect_tap(2,PN_SPACE,0);
    /* A new letter, positioning key, timeout or modifier chord invalidates
     * the previous candidate; fallback must not send a synthetic Backspace. */
    reset_apple();letter(4,false);letter(8,false);clear_reports();symbol(PN_SEMI,false);
    assert(fake_report_count==6);expect_tap(4,8,0);
    reset_apple();letter(4,false);tap("key",80);clear_reports();symbol(PN_SEMI,false);tap("key",PN_SPACE);
    assert(fake_report_count==4);expect_tap(0,PN_SEMI,PN_ALTGR);
    reset_apple();letter(4,false);fake_clock+=5001;clear_reports();symbol(PN_SEMI,false);tap("key",PN_SPACE);
    assert(fake_report_count==4);expect_tap(0,PN_SEMI,PN_ALTGR);
    reset_apple();letter(4,false);press("key",0xe0);clear_reports();tap("symbol",PN_SEMI);
    assert(fake_report_count==2);expect_tap(0,PN_SEMI,1);release("key",0xe0);
    reset_apple();press("key",4);fake_clock+=500;release("key",4);clear_reports();
    symbol(PN_SEMI,false);tap("key",PN_SPACE);assert(fake_report_count==4);
    expect_tap(0,PN_SEMI,PN_ALTGR);
    reset_apple();press("key",4);symbol(PN_COMMA,false);release("key",4);
    clear_reports();tap("key",PN_SPACE);assert(fake_report_count==4);expect_tap(0,PN_COMMA,0);
    reset_apple();letter(4,false);press("key",6);clear_reports();symbol(PN_COMMA,false);
    release("key",6);tap("key",PN_SPACE);assert(fake_report_count==5);
    expect_tap(1,PN_COMMA,0);expect_tap(3,PN_SPACE,0);
    reset_apple();letter(4,false);
    observe_external_key(&(struct zmk_keycode_state_changed){.usage_page=7,.keycode=80,.state=true});
    assert(!suffix_key && !state.pending);clear_reports();
    symbol(PN_SEMI,false);tap("key",PN_SPACE);assert(fake_report_count==4);
    expect_tap(0,PN_SEMI,PN_ALTGR);
    /* Routing: pending mark key release is swallowed on the other endpoint. */
    reset_apple();letter(4,false);press("symbol",PN_COMMA);assert(state.pending==POLY_SMOOTH);
    switch_ble(2);assert(state.profile==POLY_PASSTHROUGH && !state.pending && !suffix_key);
    clear_reports();release("symbol",PN_COMMA);assert(!fake_report_count);
    symbol(PN_SEMI,false);assert(fake_report_count==2);
    switch_ble(0);assert(state.profile==POLY_APPLE && !state.pending && !suffix_key);
    letter(4,false);switch_ble(1);assert(!suffix_key && state.profile==POLY_PASSTHROUGH);
    tap("ctl",PT_WINDOWS);assert(state.profile==POLY_WINDOWS);
    letter(4,false);symbol(PN_DOT,false);symbol(PN_SEMI,false);clear_reports();symbol(PN_SLASH,true);
    assert(fake_report_count==8);expect_tap(1,PN_BACKSPACE,0);
    expect_tap(3,PN_SLASH,PN_SHIFT|PN_ALTGR);expect_tap(5,4,0);
    const unsigned windows_keys[]={PN_Q,PN_QUOTE,PN_COMMA,PN_DOT,PN_SLASH};
    for(unsigned i=0;i<5;i++){
        tap("ctl",PT_WINDOWS);clear_reports();symbol(syms[i],false);tap("key",PN_SPACE);
        bool needs_space=(i==0||i==1||i==4);
        assert(fake_report_count==(needs_space?6:4));
        expect_tap(0,windows_keys[i],0);
        if(needs_space)expect_tap(2,PN_SPACE,0);
        expect_tap(needs_space?4:2,PN_SPACE,0);
        clear_reports();symbol(syms[i],false);symbol(syms[i],false);
        assert(fake_report_count==(needs_space?4:2) && !state.pending);
        expect_tap(0,windows_keys[i],0);
    }
    all_orders();printf("%u supported suffix sequences passed\n",suffix_cases);
    switch_ble(0);assert(state.profile==POLY_APPLE);
    fake_slots[0].connected=false;ble_changed(NULL);assert(state.profile==POLY_PASSTHROUGH);
    fake_slots[0].connected=true;ble_changed(NULL);assert(state.profile==POLY_APPLE);
    fake_slots[0].paired=false;ble_changed(NULL);assert(state.profile==POLY_PASSTHROUGH);
    fake_slots[0].paired=true;ble_changed(NULL);assert(state.profile==POLY_PASSTHROUGH);
    switch_ble(1);assert(state.profile==POLY_WINDOWS);
    fake_slots[1].addr.a.val[0]=42;clear_reports();tap("symbol",PN_SEMI);
    assert(state.profile==POLY_PASSTHROUGH && fake_report_count==2);
    fake_endpoint.transport=ZMK_TRANSPORT_USB;fake_usb_ready=true;
    endpoint_changed(NULL);tap("ctl",PT_WINDOWS);assert(state.profile==POLY_WINDOWS);
    fake_usb_ready=false;usb_changed(NULL);assert(state.profile==POLY_PASSTHROUGH && !suffix_key);
    fake_usb_ready=true;usb_changed(NULL);assert(state.profile==POLY_PASSTHROUGH);
    puts("Letter-first driver: native replacement, arbitrary order, undo, punctuation, caps, rollover, timeout, modifiers and per-host routing passed");
    return 0;
}
