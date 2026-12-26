/*
 * SPDX-License-Identifier: MIT
 *
 * Report the lower battery level of the two halves to the host.
 *
 * ZMK's battery.c sets the reported level to the central half's own level on
 * every sample, so changing it from an event listener alone would be undone.
 * The linker's --wrap option sends those calls here instead.
 */

#include <zephyr/kernel.h>
#include <zephyr/sys/util.h>
#include <zephyr/bluetooth/services/bas.h>

#include <zmk/battery.h>
#include <zmk/event_manager.h>
#include <zmk/events/battery_state_changed.h>

int __real_bt_bas_set_battery_level(uint8_t level);
int __wrap_bt_bas_set_battery_level(uint8_t level);

/* Last level from each peripheral half. 0 means none received yet. */
static uint8_t peripheral_levels[CONFIG_ZMK_SPLIT_BLE_CENTRAL_PERIPHERALS];

int __wrap_bt_bas_set_battery_level(uint8_t level) {
    for (size_t i = 0; i < ARRAY_SIZE(peripheral_levels); i++) {
        if (peripheral_levels[i] > 0) {
            level = MIN(level, peripheral_levels[i]);
        }
    }

    if (level == bt_bas_get_battery_level()) {
        return 0;
    }
    return __real_bt_bas_set_battery_level(level);
}

static int lowest_battery_listener(const zmk_event_t *eh) {
    const struct zmk_peripheral_battery_state_changed *ev =
        as_zmk_peripheral_battery_state_changed(eh);

    /* A 0 can mean the half disconnected, so keep its last known level. */
    if (ev == NULL || ev->source >= ARRAY_SIZE(peripheral_levels) || ev->state_of_charge == 0) {
        return ZMK_EV_EVENT_BUBBLE;
    }
    peripheral_levels[ev->source] = ev->state_of_charge;

    /* 0 here means this half has not taken its first reading yet. */
    uint8_t own_level = zmk_battery_state_of_charge();
    if (own_level > 0) {
        __wrap_bt_bas_set_battery_level(own_level);
    }
    return ZMK_EV_EVENT_BUBBLE;
}

ZMK_LISTENER(lowest_battery, lowest_battery_listener);
ZMK_SUBSCRIPTION(lowest_battery, zmk_peripheral_battery_state_changed);
