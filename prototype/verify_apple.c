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
    CFRelease(list);
    fprintf(stderr, "Translated %u planner cases on desktop macOS\n", count);
    return 0;
}
