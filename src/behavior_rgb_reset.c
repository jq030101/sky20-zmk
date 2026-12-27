/*
 * SKY20 custom behavior: &rgb_reset
 *
 * Restores the RGB underglow state to the values configured by the
 * CONFIG_ZMK_RGB_UNDERGLOW_*_START Kconfig options:
 *   - always turns the underglow on (even though ON_START is n for fast boot)
 *   - effect  = CONFIG_ZMK_RGB_UNDERGLOW_EFF_START  (1 = Breathe for SKY20)
 *   - hue     = CONFIG_ZMK_RGB_UNDERGLOW_HUE_START  (0)
 *   - sat     = CONFIG_ZMK_RGB_UNDERGLOW_SAT_START  (100)
 *   - brh     = CONFIG_ZMK_RGB_UNDERGLOW_BRT_START  (15)
 *   - speed   = CONFIG_ZMK_RGB_UNDERGLOW_SPD_START  (3)
 * and asks ZMK to persist the state.
 *
 * ZMK's public RGB API only offers relative speed changes, so speed is reset
 * by stepping down to the minimum (1) and then stepping up to SPD_START.
 */

#define DT_DRV_COMPAT zmk_behavior_rgb_reset

#include <zephyr/device.h>
#include <zephyr/logging/log.h>

#include <drivers/behavior.h>
#include <zmk/behavior.h>
#include <zmk/rgb_underglow.h>

LOG_MODULE_DECLARE(zmk, CONFIG_ZMK_LOG_LEVEL);

/* Declared in app/src/rgb_underglow.c but not exported in zmk/rgb_underglow.h */
extern int zmk_rgb_underglow_save_state(void);

#if DT_HAS_COMPAT_STATUS_OKAY(DT_DRV_COMPAT)

static int on_keymap_binding_pressed(struct zmk_behavior_binding *binding,
                                     struct zmk_behavior_binding_event event) {
    int err;

    const struct zmk_led_hsb initial_color = {
        .h = CONFIG_ZMK_RGB_UNDERGLOW_HUE_START,
        .s = CONFIG_ZMK_RGB_UNDERGLOW_SAT_START,
        .b = CONFIG_ZMK_RGB_UNDERGLOW_BRT_START,
    };

    /* 1. Back to the configured initial effect (also clears animation_step). */
    err = zmk_rgb_underglow_select_effect(CONFIG_ZMK_RGB_UNDERGLOW_EFF_START);
    if (err) {
        LOG_ERR("rgb_reset: select_effect failed (%d)", err);
    }

    /* 2. Animation speed: step down to the minimum of 1, then up to SPD_START. */
    for (int i = 0; i < 8; i++) {
        zmk_rgb_underglow_change_spd(-1);
    }
    for (int i = 1; i < CONFIG_ZMK_RGB_UNDERGLOW_SPD_START; i++) {
        zmk_rgb_underglow_change_spd(1);
    }

    /* 3. Hue, saturation and brightness back to their start values. */
    err = zmk_rgb_underglow_set_hsb(initial_color);
    if (err) {
        LOG_ERR("rgb_reset: set_hsb failed (%d)", err);
    }

    /*
     * 4. Always turn the underglow on and restart the animation from step 0.
     * CONFIG_ZMK_RGB_UNDERGLOW_ON_START is intentionally n (fast boot without a
     * default-colour flash), so the reset behavior must enable it explicitly.
     */
    err = zmk_rgb_underglow_on();
    if (err) {
        LOG_ERR("rgb_reset: on/off failed (%d)", err);
    }

    /* 5. Persist the state (set_hsb does not save by itself). */
    err = zmk_rgb_underglow_save_state();
    if (err) {
        LOG_ERR("rgb_reset: save_state failed (%d)", err);
    }

    return ZMK_BEHAVIOR_OPAQUE;
}

static int on_keymap_binding_released(struct zmk_behavior_binding *binding,
                                      struct zmk_behavior_binding_event event) {
    return ZMK_BEHAVIOR_OPAQUE;
}

static const struct behavior_driver_api behavior_rgb_reset_driver_api = {
    .binding_pressed = on_keymap_binding_pressed,
    .binding_released = on_keymap_binding_released,
    .locality = BEHAVIOR_LOCALITY_GLOBAL,
#if IS_ENABLED(CONFIG_ZMK_BEHAVIOR_METADATA)
    .get_parameter_metadata = zmk_behavior_get_empty_param_metadata,
#endif
};

BEHAVIOR_DT_INST_DEFINE(0, NULL, NULL, NULL, NULL, POST_KERNEL,
                        CONFIG_KERNEL_INIT_PRIORITY_DEFAULT,
                        &behavior_rgb_reset_driver_api);

#endif /* DT_HAS_COMPAT_STATUS_OKAY(DT_DRV_COMPAT) */
