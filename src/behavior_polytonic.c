/* SPDX-License-Identifier: MIT */
#define DT_DRV_COMPAT corne_behavior_polytonic
#ifdef POLY_DRIVER_TEST
#include "../prototype/driver_stubs.h"
#else
#include <zephyr/device.h>
#include <zephyr/kernel.h>
#include <drivers/behavior.h>
#include <zmk/behavior.h>
#include <zmk/event_manager.h>
#include <zmk/events/keycode_state_changed.h>
#include <zmk/events/endpoint_changed.h>
#if IS_ENABLED(CONFIG_ZMK_BLE)
#include <zmk/events/ble_active_profile_changed.h>
#include <zmk/ble.h>
#endif
#if IS_ENABLED(CONFIG_ZMK_USB)
#include <zmk/events/usb_conn_state_changed.h>
#include <zmk/usb.h>
#endif
#include <zmk/hid.h>
#include <zmk/endpoints.h>
#include <dt-bindings/zmk/polytonic.h>
#endif
#include "../prototype/native.h"
#include "../prototype/profile_memory.h"

#if DT_HAS_COMPAT_STATUS_OKAY(DT_DRV_COMPAT)
struct poly_cfg { bool control; bool symbol; };
static struct poly_symbol_latch symbol_latch;
static struct poly_state state;
static int64_t last_mark;
#define SHIFT_BITS POLY_SHIFT_MODS
#define KEYBOARD_PAGE 0x07u
#define MAX_PENDING_MS 5000

/* Session-only, explicitly assigned composer modes. A Bluetooth slot alone
 * is not a host identity: bind it to its current paired address, and clear
 * assignments when the bond changes. USB is never automatically restored. */
static struct poly_route route = {.slot = -2};
#if IS_ENABLED(CONFIG_ZMK_BLE)
static struct poly_peer_profile remembered[ZMK_BLE_PROFILE_COUNT];
static bool read_peer(int index, uint8_t peer[POLY_PEER_ID_LEN]) {
    if (index < 0 || index >= ZMK_BLE_PROFILE_COUNT || zmk_ble_profile_is_open(index))
        return false;
    const bt_addr_le_t *addr = zmk_ble_profile_address(index);
    peer[0] = addr->type;
    memcpy(peer + 1, addr->a.val, POLY_PEER_ID_LEN - 1);
    return true;
}
static void purge_changed_bonds(void) {
    for (int i = 0; i < ZMK_BLE_PROFILE_COUNT; ++i) {
        uint8_t peer[POLY_PEER_ID_LEN] = {0};
        bool paired = read_peer(i, peer);
        (void)poly_peer_lookup(&remembered[i], paired, peer);
    }
}
#endif

static void refresh_route(bool force_cancel) {
    struct poly_route next = {.slot = -2};
    enum poly_profile desired = POLY_PASSTHROUGH;
    struct zmk_endpoint_instance endpoint = zmk_endpoints_selected();
#if IS_ENABLED(CONFIG_ZMK_BLE)
    if (endpoint.transport == ZMK_TRANSPORT_BLE) {
        int i = endpoint.ble.profile_index;
        if (force_cancel) purge_changed_bonds();
        if (i >= 0 && i < ZMK_BLE_PROFILE_COUNT) {
            bool paired = read_peer(i, next.peer);
            enum poly_profile saved = poly_peer_lookup(&remembered[i], paired, next.peer);
            if (paired && i == zmk_ble_active_profile_index() && zmk_ble_profile_is_connected(i)) {
                next.slot = i;
                desired = saved;
            }
        }
    }
#endif
#if IS_ENABLED(CONFIG_ZMK_USB)
    if (endpoint.transport == ZMK_TRANSPORT_USB && zmk_usb_is_hid_ready()) {
        next.slot = -1;
        if (!force_cancel && route.slot == -1) desired = state.profile;
    }
#endif
    poly_route_sync(&state, &route, &next, desired, force_cancel);
}

static int endpoint_changed(const zmk_event_t *eh) {
    (void)eh;
    refresh_route(true);
    return ZMK_EV_EVENT_BUBBLE;
}
ZMK_LISTENER(poly_endpoint, endpoint_changed);
ZMK_SUBSCRIPTION(poly_endpoint, zmk_endpoint_changed);
#if IS_ENABLED(CONFIG_ZMK_BLE)
static int ble_changed(const zmk_event_t *eh) {
    (void)eh;
    purge_changed_bonds();
    refresh_route(zmk_endpoints_selected().transport == ZMK_TRANSPORT_BLE);
    return ZMK_EV_EVENT_BUBBLE;
}
ZMK_LISTENER(poly_ble, ble_changed);
ZMK_SUBSCRIPTION(poly_ble, zmk_ble_active_profile_changed);
#endif
#if IS_ENABLED(CONFIG_ZMK_USB)
static int usb_changed(const zmk_event_t *eh) {
    (void)eh;
    refresh_route(zmk_endpoints_selected().transport == ZMK_TRANSPORT_USB);
    return ZMK_EV_EVENT_BUBBLE;
}
ZMK_LISTENER(poly_usb, usb_changed);
ZMK_SUBSCRIPTION(poly_usb, zmk_usb_conn_state_changed);
#endif

static void select_mode(enum poly_profile profile) {
    refresh_route(false);
#if IS_ENABLED(CONFIG_ZMK_BLE)
    if (route.slot >= 0 && route.slot < ZMK_BLE_PROFILE_COUNT) {
        poly_peer_remember(&remembered[route.slot], true, route.peer, profile);
        poly_select(&state, profile);
        return;
    }
    /* Even disconnected, Off forgets the selected slot. Never arm on an
     * unavailable endpoint or an unpaired slot. */
    struct zmk_endpoint_instance endpoint = zmk_endpoints_selected();
    if (profile == POLY_PASSTHROUGH && endpoint.transport == ZMK_TRANSPORT_BLE &&
        endpoint.ble.profile_index >= 0 && endpoint.ble.profile_index < ZMK_BLE_PROFILE_COUNT)
        poly_peer_remember(&remembered[endpoint.ble.profile_index], false, NULL, profile);
#endif
    poly_select(&state, route.slot == -1 ? profile : POLY_PASSTHROUGH);
}

static bool ordinary_key_held(void) {
    for (unsigned k = 4; k <= ZMK_HID_KEYBOARD_MAX_USAGE && k < 0xe0; ++k)
        if (zmk_hid_keyboard_is_pressed(k)) return true;
    return false;
}

/* Synthetic strokes are delivered before the following physical key. Mask
 * explicit modifiers; implicit modifiers on the plan are still emitted.
 * Never release a key that is already physically held. */
static bool can_emit_plan(struct poly_plan plan) {
    for (unsigned i = 0; i < plan.count; ++i)
        if (zmk_hid_keyboard_is_pressed(plan.keys[i].usage)) return false;
    return plan.count != 0;
}
static void emit_plan(struct poly_plan plan, int64_t timestamp) {
    if (!can_emit_plan(plan)) return;
    zmk_hid_masked_modifiers_set(0xff);
    for (unsigned i = 0; i < plan.count; ++i) {
        struct zmk_keycode_state_changed stroke = {
            .usage_page = KEYBOARD_PAGE, .keycode = plan.keys[i].usage,
            .implicit_modifiers = plan.keys[i].mods, .state = true,
            .timestamp = timestamp
        };
        raise_zmk_keycode_state_changed(stroke);
        stroke.state = false;
        raise_zmk_keycode_state_changed(stroke);
    }
    zmk_hid_masked_modifiers_clear();
}
static void flush_literals(const struct poly_state *buffer, int64_t timestamp) {
    for (unsigned i = 0; i < buffer->count; ++i)
        if (buffer->history[i].literal)
            emit_plan(poly_literal_plan(buffer->profile, buffer->history[i].literal), timestamp);
}
static void flush_pending(int64_t timestamp) {
    struct poly_state buffer = state;
    poly_cancel(&state);
    flush_literals(&buffer, timestamp);
}
/* Resolve an expired buffer on the next key event, not from a timer thread:
 * never inject hidden punctuation later into a different app or endpoint. */
static void expire(int64_t timestamp) {
    if (state.pending && k_uptime_get() - last_mark > MAX_PENDING_MS) flush_pending(timestamp);
}
static int handle_control(uint32_t command, int64_t timestamp) {
    if (command >= PT_OFF && command <= PT_WINDOWS) {
        select_mode((enum poly_profile)(command - PT_OFF));
        return ZMK_BEHAVIOR_OPAQUE;
    }
    expire(timestamp);
    if (zmk_hid_get_explicit_mods() & ~SHIFT_BITS) flush_pending(timestamp);
    else {
        if (state.count == POLY_HISTORY_MAX) flush_pending(timestamp);
        if (poly_buffer_add(&state, (enum poly_mark)command, 0)) last_mark = k_uptime_get();
    }
    return ZMK_BEHAVIOR_OPAQUE;
}

static int on_press(struct zmk_behavior_binding *binding, struct zmk_behavior_binding_event event) {
    const struct device *dev = zmk_behavior_get_binding(binding->behavior_dev);
    const struct poly_cfg *cfg = dev->config;
    uint32_t encoded = binding->param1;
    refresh_route(false);
    if (cfg->control) return handle_control(encoded, event.timestamp);
    struct zmk_keycode_state_changed key =
        zmk_keycode_state_changed_from_encoded(encoded, true, event.timestamp);
    if (key.usage_page == KEYBOARD_PAGE && !key.implicit_modifiers && !key.explicit_modifiers &&
        poly_cancel_backspace(&symbol_latch, &state, key.keycode, zmk_hid_get_explicit_mods())) {
        last_mark = k_uptime_get();
        return ZMK_BEHAVIOR_OPAQUE;
    }
    expire(event.timestamp);
    if (cfg->symbol && key.usage_page == KEYBOARD_PAGE &&
        !key.implicit_modifiers && !key.explicit_modifiers &&
        state.profile != POLY_PASSTHROUGH) {
        uint8_t mods = zmk_hid_get_explicit_mods();
        enum poly_mark mark = poly_symbol_mark(key.keycode, mods);
        if (mark) {
            uint8_t literal = (mods & SHIFT_BITS) ? 0 : key.keycode;
            if (poly_double_literal(&state, literal)) {
                /* The first press is already buffered. Emit it once, not
                 * twice, and swallow the matching physical release. */
                flush_pending(event.timestamp);
                symbol_latch.swallowed |= poly_symbol_bit(key.keycode);
                return ZMK_BEHAVIOR_OPAQUE;
            }
            if (state.count == POLY_HISTORY_MAX) flush_pending(event.timestamp);
            if (poly_symbol_press(&symbol_latch, &state, key.keycode, mods)) {
                last_mark = k_uptime_get();
                return ZMK_BEHAVIOR_OPAQUE;
            }
        }
    }
    if (!state.pending || state.profile == POLY_PASSTHROUGH)
        return raise_zmk_keycode_state_changed(key);

    if (key.usage_page == KEYBOARD_PAGE && (key.keycode == 0xe1 || key.keycode == 0xe5))
        return raise_zmk_keycode_state_changed(key); /* shift may follow marks */

    uint8_t mods = zmk_hid_get_explicit_mods();
    if (key.usage_page != KEYBOARD_PAGE || key.keycode < 4 || key.keycode > 29 ||
        key.implicit_modifiers || key.explicit_modifiers || (mods & ~SHIFT_BITS) ||
        ordinary_key_held()) {
        flush_pending(event.timestamp);
        return raise_zmk_keycode_state_changed(key);
    }
    struct poly_state buffer = state;
    struct poly_output out = poly_commit(&state, 'a' + key.keycode - 4, (mods & SHIFT_BITS) != 0);
    struct poly_plan plan = poly_native_plan(buffer.profile, out.marks);
    if (out.result != POLY_COMPOSE || !can_emit_plan(plan)) {
        flush_literals(&buffer, event.timestamp);
        return raise_zmk_keycode_state_changed(key);
    }
    emit_plan(plan, event.timestamp);
    return raise_zmk_keycode_state_changed(key);
}

static int on_release(struct zmk_behavior_binding *binding, struct zmk_behavior_binding_event event) {
    const struct device *dev = zmk_behavior_get_binding(binding->behavior_dev);
    const struct poly_cfg *cfg = dev->config;
    if (cfg->control) return ZMK_BEHAVIOR_OPAQUE;
    struct zmk_keycode_state_changed key =
        zmk_keycode_state_changed_from_encoded(binding->param1, false, event.timestamp);
    if (key.usage_page == KEYBOARD_PAGE && (cfg->symbol || key.keycode == PN_BACKSPACE) &&
        poly_symbol_release(&symbol_latch, key.keycode))
        return ZMK_BEHAVIOR_OPAQUE;
    return raise_zmk_keycode_state_changed(key);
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
