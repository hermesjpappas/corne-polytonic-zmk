/* SPDX-License-Identifier: MIT */
#define DT_DRV_COMPAT corne_behavior_polytonic
#include <zephyr/device.h>
#include <zephyr/kernel.h>
#include <drivers/behavior.h>
#include <zmk/behavior.h>
#include <zmk/event_manager.h>
#include <zmk/events/keycode_state_changed.h>
#include <zmk/events/endpoint_changed.h>
#if IS_ENABLED(CONFIG_ZMK_BLE)
#include <zmk/events/ble_active_profile_changed.h>
#endif
#include <zmk/hid.h>
#include <zmk/endpoints.h>
#include <dt-bindings/zmk/polytonic.h>
#include "../prototype/native.h"

#if DT_HAS_COMPAT_STATUS_OKAY(DT_DRV_COMPAT)
struct poly_cfg { bool control; bool symbol; };
static struct poly_symbol_latch symbol_latch;
static struct poly_state state;
static int64_t last_mark;
#define SHIFT_BITS POLY_SHIFT_MODS
#define KEYBOARD_PAGE 0x07u
#define MAX_PENDING_MS 5000

/* Never queue a pending accent across a device change. */
static int endpoint_changed(const zmk_event_t *eh) {
    (void)eh;
    poly_select(&state, POLY_PASSTHROUGH);
    return ZMK_EV_EVENT_BUBBLE;
}
ZMK_LISTENER(poly_endpoint, endpoint_changed);
ZMK_SUBSCRIPTION(poly_endpoint, zmk_endpoint_changed);
#if IS_ENABLED(CONFIG_ZMK_BLE)
ZMK_SUBSCRIPTION(poly_endpoint, zmk_ble_active_profile_changed);
#endif

static bool ordinary_key_held(void) {
    for (unsigned k = 4; k <= ZMK_HID_KEYBOARD_MAX_USAGE && k < 0xe0; ++k)
        if (zmk_hid_keyboard_is_pressed(k)) return true;
    return false;
}

static void expire(void) {
    if (state.pending && k_uptime_get() - last_mark > MAX_PENDING_MS) poly_cancel(&state);
}

static int handle_control(uint32_t command) {
    if (command >= PT_OFF && command <= PT_WINDOWS) {
        poly_select(&state, (enum poly_profile)(command - PT_OFF));
        return ZMK_BEHAVIOR_OPAQUE;
    }
    expire();
    if (zmk_hid_get_explicit_mods() & ~SHIFT_BITS) poly_cancel(&state);
    else if (poly_mark_key(&state, (enum poly_mark)command)) last_mark = k_uptime_get();
    return ZMK_BEHAVIOR_OPAQUE;
}

static int on_press(struct zmk_behavior_binding *binding, struct zmk_behavior_binding_event event) {
    const struct device *dev = zmk_behavior_get_binding(binding->behavior_dev);
    const struct poly_cfg *cfg = dev->config;
    uint32_t encoded = binding->param1;
    if (cfg->control) return handle_control(encoded);
    expire();
    struct zmk_keycode_state_changed key =
        zmk_keycode_state_changed_from_encoded(encoded, true, event.timestamp);
    if (cfg->symbol && key.usage_page == KEYBOARD_PAGE &&
        !key.implicit_modifiers && !key.explicit_modifiers &&
        poly_symbol_press(&symbol_latch, &state, key.keycode, zmk_hid_get_explicit_mods())) {
        last_mark = k_uptime_get();
        return ZMK_BEHAVIOR_OPAQUE;
    }
    if (!state.pending || state.profile == POLY_PASSTHROUGH)
        return raise_zmk_keycode_state_changed(key);

    if (key.usage_page == KEYBOARD_PAGE && (key.keycode == 0xe1 || key.keycode == 0xe5))
        return raise_zmk_keycode_state_changed(key); /* shift may follow marks */

    uint8_t mods = zmk_hid_get_explicit_mods();
    if (key.usage_page != KEYBOARD_PAGE || key.keycode < 4 || key.keycode > 29 ||
        key.implicit_modifiers || key.explicit_modifiers || (mods & ~SHIFT_BITS) ||
        ordinary_key_held()) {
        poly_cancel(&state);
        return raise_zmk_keycode_state_changed(key);
    }
    struct poly_output out = poly_commit(&state, 'a' + key.keycode - 4, (mods & SHIFT_BITS) != 0);
    if (out.result != POLY_COMPOSE) return raise_zmk_keycode_state_changed(key);
    struct poly_plan plan = poly_native_plan(state.profile, out.marks);
    if (!plan.count) return raise_zmk_keycode_state_changed(key);

    /* Emit native prefix taps before the actual held letter; no text deletion.
     * Mask physical Shift while emitting the dead keys, then restore it for the vowel.
     * This synchronous prototype needs BLE/USB timing and rollover tests on real hardware. */
    zmk_hid_masked_modifiers_set(SHIFT_BITS);
    for (unsigned i = 0; i < plan.count; ++i) {
        struct zmk_keycode_state_changed dead = {
            .usage_page = KEYBOARD_PAGE, .keycode = plan.keys[i].usage,
            .implicit_modifiers = plan.keys[i].mods, .state = true,
            .timestamp = event.timestamp
        };
        raise_zmk_keycode_state_changed(dead);
        dead.state = false;
        raise_zmk_keycode_state_changed(dead);
    }
    zmk_hid_masked_modifiers_clear();
    return raise_zmk_keycode_state_changed(key);
}

static int on_release(struct zmk_behavior_binding *binding, struct zmk_behavior_binding_event event) {
    const struct device *dev = zmk_behavior_get_binding(binding->behavior_dev);
    const struct poly_cfg *cfg = dev->config;
    if (cfg->control) return ZMK_BEHAVIOR_OPAQUE;
    if (cfg->symbol) {
        struct zmk_keycode_state_changed key =
            zmk_keycode_state_changed_from_encoded(binding->param1, false, event.timestamp);
        if (key.usage_page == KEYBOARD_PAGE && poly_symbol_release(&symbol_latch, key.keycode))
            return ZMK_BEHAVIOR_OPAQUE;
    }
    return raise_zmk_keycode_state_changed_from_encoded(binding->param1, false, event.timestamp);
}

#if IS_ENABLED(CONFIG_ZMK_BEHAVIOR_METADATA)
static const struct behavior_parameter_value_metadata key_values[] = {{
    .display_name = "Key", .type = BEHAVIOR_PARAMETER_VALUE_TYPE_HID_USAGE
}};
static const struct behavior_parameter_metadata_set key_set = {
    .param1_values = key_values, .param1_values_len = ARRAY_SIZE(key_values)
};
static const struct behavior_parameter_value_metadata ctl_values[] = {
    {.display_name="Acute", .type=BEHAVIOR_PARAMETER_VALUE_TYPE_VALUE, .value=PT_ACUTE},
    {.display_name="Grave", .type=BEHAVIOR_PARAMETER_VALUE_TYPE_VALUE, .value=PT_GRAVE},
    {.display_name="Circumflex", .type=BEHAVIOR_PARAMETER_VALUE_TYPE_VALUE, .value=PT_CIRC},
    {.display_name="Smooth", .type=BEHAVIOR_PARAMETER_VALUE_TYPE_VALUE, .value=PT_SMOOTH},
    {.display_name="Rough", .type=BEHAVIOR_PARAMETER_VALUE_TYPE_VALUE, .value=PT_ROUGH},
    {.display_name="Diaeresis", .type=BEHAVIOR_PARAMETER_VALUE_TYPE_VALUE, .value=PT_DIA},
    {.display_name="Iota subscript", .type=BEHAVIOR_PARAMETER_VALUE_TYPE_VALUE, .value=PT_SUB},
    {.display_name="Off", .type=BEHAVIOR_PARAMETER_VALUE_TYPE_VALUE, .value=PT_OFF},
    {.display_name="Apple", .type=BEHAVIOR_PARAMETER_VALUE_TYPE_VALUE, .value=PT_APPLE},
    {.display_name="Windows", .type=BEHAVIOR_PARAMETER_VALUE_TYPE_VALUE, .value=PT_WINDOWS},
};
static const struct behavior_parameter_metadata_set ctl_set = {
    .param1_values = ctl_values, .param1_values_len = ARRAY_SIZE(ctl_values)
};
static int get_metadata(const struct device *dev, struct behavior_parameter_metadata *metadata) {
    const struct poly_cfg *cfg = dev->config;
    metadata->sets_len = 1;
    metadata->sets = cfg->control ? &ctl_set : &key_set;
    return 0;
}
#endif

static const struct behavior_driver_api api = {
    .binding_pressed = on_press, .binding_released = on_release,
#if IS_ENABLED(CONFIG_ZMK_BEHAVIOR_METADATA)
    .get_parameter_metadata = get_metadata,
#endif
};
#define INST(n) \
    static const struct poly_cfg cfg_##n = {.control = DT_INST_PROP(n, control), .symbol = DT_INST_PROP(n, symbol)}; \
    BEHAVIOR_DT_INST_DEFINE(n, NULL, NULL, NULL, &cfg_##n, POST_KERNEL, \
                            CONFIG_KERNEL_INIT_PRIORITY_DEFAULT, &api);
DT_INST_FOREACH_STATUS_OKAY(INST)
#endif
