/* SPDX-License-Identifier: MIT */
#include <stdio.h>
#include <string.h>
#include <zephyr/sys/atomic.h>
#include <lvgl.h>
#include <zmk/event_manager.h>
#include <zmk/events/position_state_changed.h>
#include <zmk/keymap.h>
#include <zmk/split/central.h>

/* Source IDs are bond slots, not physical sides. Discover the left slot from
 * the existing 34-key cradio matrix: three rows of 5+5 and two thumbs per side.
 * Until a physical key has been pressed, do not guess the battery labels.
 */
static atomic_t left_source = ATOMIC_INIT(-1);
static lv_obj_t *left_label;
static lv_obj_t *right_label;
static lv_obj_t *layer_label;

static int sweep_position_listener(const zmk_event_t *eh) {
    const struct zmk_position_state_changed *ev = as_zmk_position_state_changed(eh);
    if (!ev || !ev->state || ev->source >= 2 || ev->position >= 34) {
        return ZMK_EV_EVENT_BUBBLE;
    }
    bool is_left = ev->position < 30 ? ev->position % 10 < 5 : ev->position < 32;
    atomic_set(&left_source, is_left ? ev->source : 1 - ev->source);
    return ZMK_EV_EVENT_BUBBLE;
}

ZMK_LISTENER(sweep_oled_position, sweep_position_listener);
ZMK_SUBSCRIPTION(sweep_oled_position, zmk_position_state_changed);

static void set_text_if_changed(lv_obj_t *label, const char *text) {
    if (strcmp(lv_label_get_text(label), text) != 0) {
        lv_label_set_text(label, text);
    }
}

static void update_battery(lv_obj_t *label, int source) {
    uint8_t level = 0;
    char text[12];
    /* This version of ZMK uses a cached level of zero for disconnections. */
    if (source < 0 || source >= 2 ||
        zmk_split_central_get_peripheral_battery_level((uint8_t)source, &level) < 0 ||
        level == 0 || level > 100) {
        snprintf(text, sizeof(text), "--%%");
    } else {
        snprintf(text, sizeof(text), "%u%%", (unsigned int)level);
    }
    set_text_if_changed(label, text);
}

static void update_screen(lv_timer_t *timer) {
    (void)timer;
    int left = (int)atomic_get(&left_source);
    update_battery(left_label, left);
    update_battery(right_label, left < 0 ? -1 : 1 - left);

    zmk_keymap_layer_index_t index = zmk_keymap_highest_layer_active();
    const char *name = zmk_keymap_layer_name(zmk_keymap_layer_index_to_id(index));
    char text[64];
    if (name && *name) {
        snprintf(text, sizeof(text), "%s", name);
    } else {
        snprintf(text, sizeof(text), "%u", (unsigned int)index);
    }
    set_text_if_changed(layer_label, text);
}

static lv_obj_t *make_label(lv_obj_t *parent) {
    lv_obj_t *label = lv_label_create(parent);
    lv_obj_set_style_text_color(label, lv_color_white(), LV_PART_MAIN);
    lv_obj_set_style_text_font(label, &lv_font_montserrat_12, LV_PART_MAIN);
    return label;
}

lv_obj_t *zmk_display_status_screen(void) {
    lv_obj_t *screen = lv_obj_create(NULL);
    lv_obj_set_style_bg_color(screen, lv_color_black(), LV_PART_MAIN);
    lv_obj_set_style_bg_opa(screen, LV_OPA_COVER, LV_PART_MAIN);
    lv_obj_set_style_pad_all(screen, 0, LV_PART_MAIN);
    lv_obj_clear_flag(screen, LV_OBJ_FLAG_SCROLLABLE);

    left_label = make_label(screen);
    right_label = make_label(screen);
    layer_label = make_label(screen);
    lv_obj_align(left_label, LV_ALIGN_LEFT_MID, 1, 0);
    lv_obj_align(right_label, LV_ALIGN_RIGHT_MID, -1, 0);
    /* 60px center leaves 34px per side; Montserrat 12 fits 100% and QWERTY. */
    lv_obj_set_width(layer_label, 60);
    lv_label_set_long_mode(layer_label, LV_LABEL_LONG_DOT);
    lv_obj_set_style_text_align(layer_label, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN);
    lv_obj_align(layer_label, LV_ALIGN_CENTER, 0, 0);

    /* Both updates and label mutations happen in LVGL's own display context. */
    update_screen(NULL);
    lv_timer_create(update_screen, 100, NULL);
    return screen;
}
