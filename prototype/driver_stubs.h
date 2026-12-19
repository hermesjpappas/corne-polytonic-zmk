#ifndef CORNE_POLYTONIC_DRIVER_STUBS_H
#define CORNE_POLYTONIC_DRIVER_STUBS_H
/* Test-only model of the small ZMK API surface used by the production driver.
 * Does not simulate Bluetooth, USB, Zephyr scheduling or real OS translation. */
#include <assert.h>
#include <stdbool.h>
#include <stdint.h>
#include <string.h>
#define CONFIG_ZMK_BLE 1
#define CONFIG_ZMK_USB 1
#define CONFIG_ZMK_BEHAVIOR_METADATA 0
#define IS_ENABLED(x) (x)
#define DT_HAS_COMPAT_STATUS_OKAY(x) 1
#define DT_INST_FOREACH_STATUS_OKAY(x)
#define ZMK_LISTENER(x,y) typedef int stub_listener_##x
#define ZMK_SUBSCRIPTION(x,y) typedef int stub_subscription_##x##_##y
#define ZMK_EV_EVENT_BUBBLE 0
#define ZMK_BEHAVIOR_OPAQUE 0
#define ZMK_BLE_PROFILE_COUNT 3
#define ZMK_HID_KEYBOARD_MAX_USAGE 255
/* Keep in sync with include/dt-bindings/zmk/polytonic.h */
#include "../include/dt-bindings/zmk/polytonic.h"
typedef struct { uint8_t type; struct { uint8_t val[6]; } a; } bt_addr_le_t;
typedef int zmk_event_t;
struct zmk_endpoint_instance {
    enum { ZMK_TRANSPORT_USB, ZMK_TRANSPORT_BLE } transport;
    struct { int profile_index; } ble;
};
struct device { const void *config; };
struct zmk_behavior_binding { const char *behavior_dev; uint32_t param1; };
struct zmk_behavior_binding_event { int64_t timestamp; };
struct zmk_keycode_state_changed {
    unsigned usage_page, keycode, implicit_modifiers, explicit_modifiers;
    bool state; int64_t timestamp;
};
struct behavior_driver_api {
    int (*binding_pressed)(struct zmk_behavior_binding *, struct zmk_behavior_binding_event);
    int (*binding_released)(struct zmk_behavior_binding *, struct zmk_behavior_binding_event);
};
static struct device fake_key, fake_symbol, fake_control;
static struct zmk_endpoint_instance fake_endpoint = {.transport=ZMK_TRANSPORT_BLE, .ble={.profile_index=0}};
static struct { bool paired, connected; bt_addr_le_t addr; } fake_slots[3];
static bool fake_usb_ready;
static unsigned fake_active_slot;
static int64_t fake_clock;
static uint8_t fake_explicit, fake_mask;
static bool fake_held[256];
static struct { struct zmk_keycode_state_changed key; unsigned effective_mods; } fake_reports[64];
static unsigned fake_report_count;
static const struct device *zmk_behavior_get_binding(const char *n) {
    return n[0]=='s' ? &fake_symbol : n[0]=='c' ? &fake_control : &fake_key;
}
static struct zmk_endpoint_instance zmk_endpoints_selected(void) { return fake_endpoint; }
static int zmk_ble_active_profile_index(void) { return (int)fake_active_slot; }
static bool zmk_ble_profile_is_open(unsigned i) { return !fake_slots[i].paired; }
static bool zmk_ble_profile_is_connected(unsigned i) { return fake_slots[i].connected; }
static bt_addr_le_t *zmk_ble_profile_address(unsigned i) { return &fake_slots[i].addr; }
static bool zmk_usb_is_hid_ready(void) { return fake_usb_ready; }
static int64_t k_uptime_get(void) { return fake_clock; }
static unsigned zmk_hid_get_explicit_mods(void) { return fake_explicit; }
static bool zmk_hid_keyboard_is_pressed(unsigned k) { return fake_held[k]; }
static void zmk_hid_masked_modifiers_set(uint8_t mods) { fake_mask=mods; }
static void zmk_hid_masked_modifiers_clear(void) { fake_mask=0; }
static struct zmk_keycode_state_changed zmk_keycode_state_changed_from_encoded(uint32_t n,
                                                                           bool down, int64_t ts) {
    return (struct zmk_keycode_state_changed){.usage_page=7,.keycode=n&255,
        .implicit_modifiers=(n>>8)&255,.explicit_modifiers=0,.state=down,.timestamp=ts};
}
static int raise_zmk_keycode_state_changed(struct zmk_keycode_state_changed key) {
    assert(fake_report_count < sizeof(fake_reports)/sizeof(fake_reports[0]));
    if (key.keycode >= 0xe0 && key.keycode <= 0xe7) {
        uint8_t mask=1u<<(key.keycode-0xe0);
        if (key.state) fake_explicit|=mask; else fake_explicit&=(uint8_t)~mask;
    } else if (key.keycode < 256) fake_held[key.keycode]=key.state;
    fake_reports[fake_report_count].key=key;
    fake_reports[fake_report_count++].effective_mods=(fake_explicit&~fake_mask)|key.implicit_modifiers;
    return 0;
}
#endif
