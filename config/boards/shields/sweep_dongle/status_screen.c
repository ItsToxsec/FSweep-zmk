/* SPDX-License-Identifier: MIT */
#include <stdio.h>
#include <string.h>
#include <zephyr/sys/atomic.h>
#include <lvgl.h>
#include <zmk/event_manager.h>
#include <zmk/events/position_state_changed.h>
#include <zmk/keymap.h>
#include <zmk/split/central.h>
#include <zmk/display/widgets/output_status.h>
#include <zmk/wpm.h>

/* A source is a BLE bond slot, not a physical side. The 34-key Sweep
 * position map consists of three rows of 5+5, followed by 2+2 thumbs. */
static atomic_t left_source = ATOMIC_INIT(-1);
static lv_obj_t *left_label;
static lv_obj_t *right_label;
static lv_obj_t *layer_label;
static lv_obj_t *wpm_label;
static struct zmk_widget_output_status output_widget;

static int sweep_position_listener(const zmk_event_t *eh) {
    const struct zmk_position_state_changed *ev = as_zmk_position_state_changed(eh);
    if (ev && ev->state && ev->source < 2 && ev->position < 34) {
        bool is_left = ev->position < 30 ? ev->position % 10 < 5 : ev->position < 32;
        atomic_set(&left_source, is_left ? ev->source : 1 - ev->source);
    }
    return ZMK_EV_EVENT_BUBBLE;
}

ZMK_LISTENER(sweep_large_oled_position, sweep_position_listener);
ZMK_SUBSCRIPTION(sweep_large_oled_position, zmk_position_state_changed);

static void set_text_if_changed(lv_obj_t *label, const char *text) {
    if (strcmp(lv_label_get_text(label), text) != 0) {
        lv_label_set_text(label, text);
    }
}

static void update_battery(lv_obj_t *label, char side, int source) {
    uint8_t level = 0;
    char text[12];
    /* This ZMK fork resets the cached battery level to zero on disconnect. */
    if (source < 0 || source >= 2 ||
        zmk_split_central_get_peripheral_battery_level((uint8_t)source, &level) < 0 ||
        level == 0 || level > 100) {
        snprintf(text, sizeof(text), "%c --%%", side);
    } else {
        snprintf(text, sizeof(text), "%c %u%%", side, (unsigned int)level);
    }
    set_text_if_changed(label, text);
}

static void update_screen(lv_timer_t *timer) {
    (void)timer;
    int left = (int)atomic_get(&left_source);
    update_battery(left_label, 'L', left);
    update_battery(right_label, 'R', left < 0 ? -1 : 1 - left);

    zmk_keymap_layer_index_t index = zmk_keymap_highest_layer_active();
    const char *name = zmk_keymap_layer_name(zmk_keymap_layer_index_to_id(index));
    char text[64];
    if (name && *name) {
        snprintf(text, sizeof(text), "%s", name);
    } else {
        snprintf(text, sizeof(text), "%u", (unsigned int)index);
    }
    const lv_font_t *font = &lv_font_montserrat_20;
    if (lv_txt_get_width(text, strlen(text), font, 0, LV_TEXT_FLAG_NONE) > 126) {
        font = &lv_font_montserrat_16;
    }
    if (lv_obj_get_style_text_font(layer_label, LV_PART_MAIN) != font) {
        lv_obj_set_style_text_font(layer_label, font, LV_PART_MAIN);
    }
    set_text_if_changed(layer_label, text);

    snprintf(text, sizeof(text), "%d WPM", zmk_wpm_get_state());
    set_text_if_changed(wpm_label, text);
}

static void style_label(lv_obj_t *label, const lv_font_t *font) {
    lv_obj_set_style_text_color(label, lv_color_white(), LV_PART_MAIN);
    lv_obj_set_style_text_font(label, font, LV_PART_MAIN);
    lv_obj_set_style_text_letter_space(label, 0, LV_PART_MAIN);
    lv_obj_set_style_text_line_space(label, 0, LV_PART_MAIN);
    lv_obj_set_style_pad_all(label, 0, LV_PART_MAIN);
}

static lv_obj_t *make_label(lv_obj_t *parent, const lv_font_t *font) {
    lv_obj_t *label = lv_label_create(parent);
    style_label(label, font);
    return label;
}

lv_obj_t *zmk_display_status_screen(void) {
    lv_obj_t *screen = lv_obj_create(NULL);
    lv_obj_set_style_bg_color(screen, lv_color_black(), LV_PART_MAIN);
    lv_obj_set_style_bg_opa(screen, LV_OPA_COVER, LV_PART_MAIN);
    lv_obj_set_style_pad_all(screen, 0, LV_PART_MAIN);
    lv_obj_clear_flag(screen, LV_OBJ_FLAG_SCROLLABLE);

    zmk_widget_output_status_init(&output_widget, screen);
    lv_obj_t *output = zmk_widget_output_status_obj(&output_widget);
    style_label(output, &lv_font_montserrat_12);
    lv_obj_align(output, LV_ALIGN_TOP_LEFT, 1, 0);

    wpm_label = make_label(screen, &lv_font_montserrat_12);
    lv_obj_align(wpm_label, LV_ALIGN_TOP_RIGHT, -1, 0);

    /* Each battery fits in its half, even when both read 100%. */
    left_label = make_label(screen, &lv_font_montserrat_16);
    right_label = make_label(screen, &lv_font_montserrat_16);
    lv_obj_align(left_label, LV_ALIGN_TOP_LEFT, 1, 19);
    lv_obj_align(right_label, LV_ALIGN_TOP_RIGHT, -1, 19);

    layer_label = make_label(screen, &lv_font_montserrat_20);
    lv_obj_set_width(layer_label, 126);
    lv_label_set_long_mode(layer_label, LV_LABEL_LONG_DOT);
    lv_obj_set_style_text_align(layer_label, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN);
    lv_obj_align(layer_label, LV_ALIGN_BOTTOM_MID, 0, 0);

    update_screen(NULL);
    lv_timer_create(update_screen, 100, NULL);
    return screen;
}
