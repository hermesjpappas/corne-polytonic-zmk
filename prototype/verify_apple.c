/* Translate the actual planner through the desktop macOS input-source API.
 * This is not an iPadOS/iOS simulator or physical keyboard test. */
#include <Carbon/Carbon.h>
#include "native.h"
#include <stdio.h>
#include <stdlib.h>

static int vk_for_usage(unsigned usage) {
    switch (usage) {
    case PN_SEMI: return kVK_ANSI_Semicolon;
    case PN_QUOTE: return kVK_ANSI_Quote;
    case PN_LB: return kVK_ANSI_LeftBracket;
    case PN_RB: return kVK_ANSI_RightBracket;
    case PN_Q: return kVK_ANSI_Q;
    case PN_W: return kVK_ANSI_W;
    case PN_EQUAL: return kVK_ANSI_Equal;
    case PN_GRAVE: return kVK_ANSI_Grave;
    case PN_BS: return kVK_ANSI_Backslash;
    case PN_SLASH: return kVK_ANSI_Slash;
    case PN_COMMA: return kVK_ANSI_Comma;
    case PN_DOT: return kVK_ANSI_Period;
    case PN_SPACE: return kVK_Space;
    default: return -1;
    }
}
static int vk_for_letter(char ch) {
    switch (ch) {
    case 'a': return kVK_ANSI_A;
    case 'e': return kVK_ANSI_E;
    case 'h': return kVK_ANSI_H;
    case 'i': return kVK_ANSI_I;
    case 'o': return kVK_ANSI_O;
    case 'r': return kVK_ANSI_R;
    case 'v': return kVK_ANSI_V;
    case 'y': return kVK_ANSI_Y;
    default: return -1;
    }
}
static bool contains(CFStringRef text, CFStringRef needle) {
    return text && CFStringFind(text, needle, kCFCompareCaseInsensitive).location != kCFNotFound;
}
static CFDataRef find_layout(CFArrayRef list) {
    for (CFIndex i = 0; i < CFArrayGetCount(list); ++i) {
        TISInputSourceRef source = (TISInputSourceRef)CFArrayGetValueAtIndex(list, i);
        CFStringRef id = TISGetInputSourceProperty(source, kTISPropertyInputSourceID);
        CFStringRef name = TISGetInputSourceProperty(source, kTISPropertyLocalizedName);
        if (!(contains(id, CFSTR("Greek")) && contains(id, CFSTR("Polytonic"))) &&
            !(contains(name, CFSTR("Greek")) && contains(name, CFSTR("Polytonic")))) continue;
        CFDataRef data = TISGetInputSourceProperty(source, kTISPropertyUnicodeKeyLayoutData);
        if (data && CFDataGetLength(data)) {
            char label[256] = {0};
            if (id) CFStringGetCString(id, label, sizeof(label), kCFStringEncodingUTF8);
            fprintf(stderr, "Using native macOS input source %s\n", label);
            return data;
        }
    }
    return NULL;
}
static OSStatus translate(const UCKeyboardLayout *layout, int vk, unsigned mods,
                          UInt32 *state, UniChar *text, UniCharCount *n) {
    if (vk < 0) return paramErr;
    unsigned macmods = 0;
    if (mods & PN_SHIFT) macmods |= (shiftKey >> 8);
    if (mods & PN_ALTGR) macmods |= (optionKey >> 8);
    *n = 0;
    return UCKeyTranslate(layout, (UInt16)vk, kUCKeyActionDown, macmods, 40,
                          0, state, 32, n, text);
}
/* Search dead-key state transitions for the one failing desktop mapping;
 * no actual keystrokes or application input are generated. */
static void find_omega_alternative(const UCKeyboardLayout *layout) {
    struct node { UInt32 state; unsigned len; int vk[3]; unsigned mods[3]; };
    struct node queue[4096] = {{0}};
    unsigned head = 0, tail = 1;
    const unsigned mods[] = {0, PN_SHIFT, PN_ALTGR, PN_SHIFT | PN_ALTGR};
    while (head < tail) {
        struct node now = queue[head++];
        UInt32 endstate = now.state;
        UniChar text[32] = {0};
        UniCharCount n = 0;
        if (now.len && !translate(layout, kVK_ANSI_V, PN_SHIFT, &endstate, text, &n) &&
            n == 1 && text[0] == 0x1f6a) {
            fprintf(stderr, "Found alternative for U+1F6A:");
            for (unsigned i = 0; i < now.len; ++i)
                fprintf(stderr, " vk=%d mods=%u", now.vk[i], now.mods[i]);
            fputc('\n', stderr);
            return;
        }
        if (now.len >= 3) continue;
        for (int vk = 0; vk < 128; ++vk)
            for (unsigned j = 0; j < sizeof(mods)/sizeof(mods[0]); ++j) {
                struct node next = now;
                if (translate(layout, vk, mods[j], &next.state, text, &n) ||
                    n || !next.state) continue;
                bool seen = false;
                for (unsigned i = 0; i < tail; ++i)
                    if (queue[i].state == next.state) { seen = true; break; }
                if (seen || tail >= sizeof(queue)/sizeof(queue[0])) continue;
                next.vk[next.len] = vk;
                next.mods[next.len++] = mods[j];
                queue[tail++] = next;
            }
    }
    fprintf(stderr, "No alternate U+1F6A native dead-key sequence found (%u states)\n", tail);
}
int main(void) {
    CFArrayRef list = TISCreateInputSourceList(NULL, true);
    if (!list) { fputs("Cannot enumerate macOS input layouts\n", stderr); return 1; }
    CFDataRef data = find_layout(list);
    if (!data) {
        fputs("Native Greek Polytonic Unicode layout unavailable\n", stderr);
        CFRelease(list);
        return 2;
    }
    const UCKeyboardLayout *layout = (const UCKeyboardLayout *)CFDataGetBytePtr(data);
    puts("key,upper,marks,codepoints");
    const char *letters = "aehiorvy";
    unsigned count = 0;
    for (const char *k = letters; *k; ++k)
        for (unsigned upper = 0; upper < 2; ++upper)
            for (unsigned m = 1; m < 128; ++m) {
                struct poly_plan plan = poly_native_plan(POLY_APPLE,m);
                if (!plan.count) continue;
                struct poly_state s = {.profile = POLY_APPLE, .pending = m};
                if (poly_commit(&s,*k,upper).result != POLY_COMPOSE) continue;
                UInt32 state = 0;
                UniChar text[32] = {0};
                UniCharCount n = 0;
                printf("%c,%u,%u,", *k, upper, m);
                for (unsigned p = 0; p < plan.count; ++p) {
                    OSStatus error = translate(layout, vk_for_usage(plan.keys[p].usage),
                                              plan.keys[p].mods, &state, text, &n);
                    if (error) { fprintf(stderr,"UCKeyTranslate failed: %d\n",(int)error); return 3; }
                    for (UniCharCount j = 0; j < n; ++j) printf("%04x ", text[j]);
                }
                OSStatus error = translate(layout, vk_for_letter(*k), upper ? PN_SHIFT : 0,
                                          &state, text, &n);
                if (error) { fprintf(stderr,"UCKeyTranslate failed: %d\n",(int)error); return 3; }
                for (UniCharCount j = 0; j < n; ++j) printf("%04x ", text[j]);
                putchar('\n');
                ++count;
            }
    find_omega_alternative(layout);
    UInt32 punctuation_state = 0;
    UniChar punctuation[32] = {0};
    UniCharCount punctuation_n = 0;
    if (!translate(layout, kVK_ANSI_Q, 0, &punctuation_state, punctuation, &punctuation_n)) {
        fprintf(stderr, "Q output:");
        for (UniCharCount j = 0; j < punctuation_n; ++j) fprintf(stderr, " %04x", punctuation[j]);
        if (!translate(layout, kVK_Space, 0, &punctuation_state, punctuation, &punctuation_n)) {
            fprintf(stderr, "; following Space output:");
            for (UniCharCount j = 0; j < punctuation_n; ++j) fprintf(stderr, " %04x", punctuation[j]);
        }
        fputc('\n', stderr);
    }
    /* Identify literal punctuation paths, independently of physical dead keys. */
    const int vks[] = {kVK_ANSI_Q,kVK_ANSI_Semicolon,kVK_ANSI_Quote,kVK_ANSI_Comma,
        kVK_ANSI_Period,kVK_ANSI_Slash,kVK_ANSI_Grave,kVK_ANSI_Backslash,kVK_ANSI_LeftBracket,
        kVK_ANSI_RightBracket,kVK_ANSI_Minus,kVK_ANSI_Equal};
    const unsigned hid[] = {PN_Q,PN_SEMI,PN_QUOTE,PN_COMMA,PN_DOT,PN_SLASH,PN_GRAVE,PN_BS,
        PN_LB,PN_RB,PN_MINUS,PN_EQUAL};
    const unsigned mods[] = {0,PN_SHIFT,PN_ALTGR,PN_SHIFT|PN_ALTGR};
    for (unsigned i=0;i<sizeof(vks)/sizeof(vks[0]);i++) for(unsigned j=0;j<4;j++) {
        UInt32 st=0; UniChar out[32]={0}; UniCharCount n=0;
        if (translate(layout,vks[i],mods[j],&st,out,&n)) continue;
        bool space=st!=0;
        if (space && translate(layout,kVK_Space,0,&st,out,&n)) continue;
        if(n==1 && !st && (out[0]==0x27 || out[0]==0x2f || out[0]==0x3b ||
            out[0]==0x37e || out[0]==0x2c || out[0]==0x2e))
            fprintf(stderr,"LITERAL APPLE U+%04x HID=%02x mods=%02x space=%d\n",out[0],hid[i],mods[j],space);
    }
    const unsigned literal_keys[] = {PN_SEMI,PN_QUOTE,PN_COMMA,PN_DOT,PN_SLASH};
    const UniChar expected[] = {0x3b,0x27,0x2c,0x2e,0x2f};
    for(unsigned i=0;i<5;i++){
        struct poly_plan plan=poly_literal_plan(POLY_APPLE,literal_keys[i]);
        UInt32 st=0; unsigned total=0; UniChar actual=0;
        for(unsigned j=0;j<plan.count;j++){
            UniChar out[32]={0}; UniCharCount n=0;
            if(translate(layout,vk_for_usage(plan.keys[j].usage),plan.keys[j].mods,&st,out,&n)) return 4;
            if(n) actual=out[0];
            total+=n;
        }
        if(total!=1 || actual!=expected[i] || st){
            fprintf(stderr,"Literal punctuation failed HID=%02x U+%04x n=%u state=%u\n",
                literal_keys[i],actual,total,(unsigned)st);
            return 5;
        }
    }
    fputs("Five actual Apple literal punctuation plans passed\n",stderr);
    CFRelease(list);
    fprintf(stderr, "Translated %u planner cases on desktop macOS\n", count);
    return 0;
}
