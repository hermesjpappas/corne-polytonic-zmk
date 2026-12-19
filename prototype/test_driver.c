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
        assert(fake_report_count==2); expect(0,syms[i],true,0); expect(1,syms[i],false,0);
        clear_reports(); symbol(syms[i],true);
        assert(fake_report_count==4); expect(1,syms[i],true,PN_SHIFT); expect(2,syms[i],false,PN_SHIFT);
    }
    tap("ctl",PT_APPLE); assert(state.profile==POLY_APPLE);
    symbol(PN_DOT,false); symbol(PN_SEMI,false); symbol(PN_SLASH,true);
    clear_reports(); tap("key",4); /* ᾅ */
    assert(fake_report_count==8);
    expect(0,PN_QUOTE,true,PN_SHIFT); expect(1,PN_QUOTE,false,PN_SHIFT);
    expect(2,PN_SEMI,true,0); expect(3,PN_SEMI,false,0);
    expect(4,PN_LB,true,PN_SHIFT); expect(5,PN_LB,false,PN_SHIFT);
    expect(6,4,true,0); expect(7,4,false,0);
    symbol(PN_COMMA,false); symbol(PN_SEMI,false);
    shift(true); clear_reports(); tap("key",4); /* Ἄ */
    assert(fake_report_count==6); expect(0,PN_QUOTE,true,0); expect(2,PN_SEMI,true,0);
    expect(4,4,true,PN_SHIFT); expect(5,4,false,PN_SHIFT); assert(!fake_mask);
    shift(false);
    /* Undo only the most recent mark; replace accent without retyping breathing. */
    symbol(PN_DOT,false); symbol(PN_SEMI,false);
    clear_reports(); tap("key",PN_BACKSPACE);
    assert(!fake_report_count && state.pending==POLY_ROUGH);
    symbol(PN_QUOTE,false); tap("key",4);
    assert(fake_report_count==6); expect(0,PN_QUOTE,true,PN_SHIFT);
    expect(2,PN_RB,true,0); expect(4,4,true,0);
    symbol(PN_SEMI,false); clear_reports(); tap("key",PN_BACKSPACE);
    assert(!fake_report_count && !state.pending); tap("key",PN_BACKSPACE);
    assert(fake_report_count==2); expect(0,PN_BACKSPACE,true,0);
    /* Timeout replays punctuation, not a dead key. */
    symbol(PN_SEMI,false); fake_clock+=5001;
    clear_reports(); tap("key",4); assert(fake_report_count==4);
    expect(0,PN_SEMI,true,PN_ALTGR); expect(2,4,true,0);
    symbol(PN_SEMI,false); press("key",0xe0); clear_reports(); tap("symbol",PN_SEMI);
    assert(fake_report_count==2); expect(0,PN_SEMI,true,1); release("key",0xe0);
    /* Literal punctuation before consonant, space, Enter, and digits. */
    for(unsigned i=0;i<5;i++){
        const unsigned following[]={5,PN_SPACE,40,30};
        for(unsigned j=0;j<4;j++){
            clear_reports(); symbol(syms[i],false); tap("key",following[j]);
            assert(fake_report_count==4);
            expect(0,syms[i],true,(i==0||i==1||i==4)?PN_ALTGR:0);
            expect(2,following[j],true,0);
        }
        /* Double tap produces one literal immediately, then plain vowel. */
        clear_reports(); symbol(syms[i],false); symbol(syms[i],false);
        assert(fake_report_count==2 && !state.pending);
        expect(0,syms[i],true,(i==0||i==1||i==4)?PN_ALTGR:0);
        tap("key",4); assert(fake_report_count==4); expect(2,4,true,0);
    }
    clear_reports(); symbol(PN_COMMA,false); symbol(PN_SEMI,false); symbol(PN_QUOTE,false);
    tap("key",PN_BACKSPACE); assert(state.pending==(POLY_SMOOTH|POLY_ACUTE));
    tap("key",4); assert(fake_report_count==6); expect(0,PN_QUOTE,true,0);
    expect(2,PN_SEMI,true,0); expect(4,4,true,0);
    clear_reports(); symbol(PN_SLASH,false); tap("key",8); /* epsilon cannot take circumflex */
    assert(fake_report_count==4); expect(0,PN_SLASH,true,PN_ALTGR); expect(2,8,true,0);
    clear_reports(); symbol(PN_DOT,false); fake_clock+=5001;
    tap("key",PN_BACKSPACE); assert(!state.pending && !fake_report_count);
    clear_reports(); symbol(PN_SEMI,false); tap("ctl",PT_OFF);
    assert(!state.pending && !fake_report_count && state.profile==POLY_PASSTHROUGH);
    tap("ctl",PT_APPLE);
    clear_reports(); symbol(PN_DOT,false); symbol(PN_COMMA,false); tap("key",PN_SPACE);
    assert(fake_report_count==6); expect(0,PN_DOT,true,0);
    expect(2,PN_COMMA,true,0); expect(4,PN_SPACE,true,0);
    clear_reports(); press("key",6); symbol(PN_COMMA,false); tap("key",4);
    assert(fake_report_count==5); expect(1,PN_COMMA,true,0); expect(3,4,true,0);
    release("key",6);
    press("symbol",PN_COMMA); assert(state.pending==POLY_SMOOTH);
    switch_ble(2); assert(state.profile==POLY_PASSTHROUGH && !state.pending);
    clear_reports(); release("symbol",PN_COMMA); assert(!fake_report_count);
    symbol(PN_SEMI,false); assert(fake_report_count==2); /* unknown work device */
    switch_ble(0); assert(state.profile==POLY_APPLE && !state.pending);
    symbol(PN_SEMI,false); switch_ble(1); assert(!state.pending && state.profile==POLY_PASSTHROUGH);
    tap("ctl",PT_WINDOWS); assert(state.profile==POLY_WINDOWS);
    symbol(PN_DOT,false); symbol(PN_SEMI,false); symbol(PN_SLASH,true);
    clear_reports(); tap("key",4);
    assert(fake_report_count==4); expect(0,PN_SLASH,true,PN_SHIFT|PN_ALTGR); expect(2,4,true,0);
    const unsigned windows_keys[]={PN_Q,PN_QUOTE,PN_COMMA,PN_DOT,PN_SLASH};
    for(unsigned i=0;i<5;i++){
        clear_reports(); symbol(syms[i],false); tap("key",PN_SPACE);
        bool needs_space=(i==0||i==1||i==4);
        assert(fake_report_count==(needs_space?6:4));
        expect(0,windows_keys[i],true,0);
        if(needs_space) expect(2,PN_SPACE,true,0);
        expect(needs_space?4:2,PN_SPACE,true,0);
        clear_reports(); symbol(syms[i],false); symbol(syms[i],false);
        assert(fake_report_count==(needs_space?4:2) && !state.pending);
        expect(0,windows_keys[i],true,0);
    }
    switch_ble(0); assert(state.profile==POLY_APPLE);
    fake_slots[0].connected=false; ble_changed(NULL); assert(state.profile==POLY_PASSTHROUGH);
    fake_slots[0].connected=true; ble_changed(NULL); assert(state.profile==POLY_APPLE);
    fake_slots[0].paired=false; ble_changed(NULL); assert(state.profile==POLY_PASSTHROUGH);
    fake_slots[0].paired=true; ble_changed(NULL); assert(state.profile==POLY_PASSTHROUGH);
    switch_ble(1); assert(state.profile==POLY_WINDOWS);
    fake_slots[1].addr.a.val[0]=42; clear_reports(); tap("symbol",PN_SEMI);
    assert(state.profile==POLY_PASSTHROUGH && fake_report_count==2);
    fake_endpoint.transport=ZMK_TRANSPORT_USB; fake_usb_ready=true;
    endpoint_changed(NULL); tap("ctl",PT_WINDOWS); assert(state.profile==POLY_WINDOWS);
    fake_usb_ready=false; usb_changed(NULL); assert(state.profile==POLY_PASSTHROUGH);
    fake_usb_ready=true; usb_changed(NULL); assert(state.profile==POLY_PASSTHROUGH);
    puts("Production driver mock: pass-through, prefix order, modifier restoration, cancellation, timeout, rollover guard, profile switching and bond identity passed");
    return 0;
}
