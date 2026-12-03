#pragma once

#include <lvgl.h>

namespace WorkDeskTheme {
inline constexpr uint32_t Ink = 0xf3f7ff;
inline constexpr uint32_t Muted = 0xaabbd0;
inline constexpr uint32_t Violet = 0xb9aeff;
inline constexpr uint32_t Teal = 0x78dec7;
inline constexpr uint32_t Sky = 0x8fd6ff;
inline constexpr uint32_t Amber = 0xffcb8d;
inline constexpr uint32_t Rose = 0xffb6be;
enum Page { Home, Usage, Sessions, Resources, Weather, Ports, Timer, Music, Settings, PageCount };

inline void panel(lv_obj_t* obj, uint32_t border = 0x354765) {
    lv_obj_set_style_radius(obj, 18, 0);
    lv_obj_set_style_bg_color(obj, lv_color_hex(0x202d47), 0);
    lv_obj_set_style_bg_grad_color(obj, lv_color_hex(0x101a2d), 0);
    lv_obj_set_style_bg_grad_dir(obj, LV_GRAD_DIR_VER, 0);
    lv_obj_set_style_bg_opa(obj, LV_OPA_COVER, 0);
    lv_obj_set_style_border_width(obj, 1, 0);
    lv_obj_set_style_border_color(obj, lv_color_hex(border), 0);
    lv_obj_set_style_pad_all(obj, 0, 0);
}

inline lv_obj_t* shape(lv_obj_t* parent, int width, int height, uint32_t color) {
    auto* obj = lv_obj_create(parent);
    lv_obj_remove_style_all(obj);
    lv_obj_set_clickable(obj, false);
    lv_obj_set_scrollable(obj, false);
    lv_obj_set_size(obj, width, height);
    lv_obj_set_style_radius(obj, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_bg_color(obj, lv_color_hex(color), 0);
    lv_obj_set_style_bg_opa(obj, LV_OPA_COVER, 0);
    return obj;
}

inline lv_obj_t* chrome(lv_obj_t* root, const char* title, uint32_t accent, int page) {
    lv_obj_set_scrollable(root, false);
    lv_obj_set_style_pad_all(root, 0, 0);
    lv_obj_set_style_bg_color(root, lv_color_hex(0x202c48), 0);
    lv_obj_set_style_bg_grad_color(root, lv_color_hex(0x090f1c), 0);
    lv_obj_set_style_bg_grad_dir(root, LV_GRAD_DIR_VER, 0);
    lv_obj_set_style_text_color(root, lv_color_hex(Ink), 0);

    auto* rim = shape(root, 344, 344, 0);
    lv_obj_center(rim);
    lv_obj_set_style_bg_opa(rim, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(rim, 1, 0);
    lv_obj_set_style_border_color(rim, lv_color_hex(0x354764), 0);

    auto* heading = lv_label_create(root);
    lv_label_set_text_static(heading, title);
    lv_obj_set_style_text_font(heading, &lv_font_montserrat_24, 0);
    lv_obj_align(heading, LV_ALIGN_TOP_MID, 0, 41);

    for (int i = 0; i < PageCount; ++i) {
        auto* marker = shape(root, i == page ? 16 : 5, 4, i == page ? accent : 0x5d6e88);
        lv_obj_align(marker, LV_ALIGN_TOP_MID, (2 * i + 1 - PageCount) * 9, 317);
        if (i == page) {
            lv_obj_add_event_cb(root, [](lv_event_t* event) {
                lv_obj_fade_in(static_cast<lv_obj_t*>(lv_event_get_user_data(event)), 160, 0);
            }, LV_EVENT_SCREEN_LOADED, marker);
        }
    }
    return heading;
}
}
