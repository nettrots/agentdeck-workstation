#include "settings.h"
#include "../theme.h"
#include "../../net/wifi_manager.h"
#include "../../state/agent_state.h"
#include "../display.h"
#include "config.h"
#include <cstdio>
#include <cstring>
#include <Arduino.h>
#if defined(BOARD_JC3636K518)
#include "work_desk_theme.h"
#include "../../net/serial_client.h"
#include "../../net/workstation_ble.h"
#endif

static lv_obj_t* screen = nullptr;
static lv_obj_t* lblWifi = nullptr;
static lv_obj_t* lblBridge = nullptr;
static lv_obj_t* slider = nullptr;
static lv_obj_t* lblBrightVal = nullptr;
#if defined(BOARD_JC3636K518)
static lv_obj_t* lblBluetooth = nullptr;
#endif

static void onWifiReset(lv_event_t* e) {
    Net::wifiReset();
}

static void onReboot(lv_event_t* e) {
    ESP.restart();
}

static void onBrightnessChange(lv_event_t* e) {
    int val = lv_slider_get_value(slider);
    UI::setBrightness(val);
    lockState();
    g_state.userBrightness = (uint8_t)val;
    unlockState();
    char buf[8];
    snprintf(buf, sizeof(buf), "%d%%", val * 100 / 255);
    lv_label_set_text(lblBrightVal, buf);
}

namespace Screens {

lv_obj_t* settingsCreate() {
    screen = lv_obj_create(NULL);
    lv_obj_set_style_bg_color(screen, lv_color_hex(Theme::DeepSea), 0);
#if defined(BOARD_TTGO) || defined(BOARD_ESP32_C6_147)
    lv_obj_add_flag(screen, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_scroll_dir(screen, LV_DIR_VER);
#else
    lv_obj_clear_flag(screen, LV_OBJ_FLAG_SCROLLABLE);
#endif
#if defined(BOARD_JC3636K518)
    constexpr int sliderRowWidth = 208;
    constexpr int sliderWidth = 158;
    constexpr int resetWidth = 128;
    constexpr int rebootWidth = 96;
    WorkDeskTheme::chrome(screen, "Settings", WorkDeskTheme::Rose, WorkDeskTheme::Settings);
    auto* networkPanel = lv_obj_create(screen);
    lv_obj_remove_style_all(networkPanel);
    lv_obj_set_clickable(networkPanel, false);
    lv_obj_set_scrollable(networkPanel, false);
    lv_obj_set_size(networkPanel, 222, 65);
    lv_obj_align(networkPanel, LV_ALIGN_TOP_MID, 0, 85);
    WorkDeskTheme::panel(networkPanel);
#else
    const int sliderRowWidth = g_screenW - 40;
    const int sliderWidth = g_screenW - 100;
    const int resetWidth = g_screenW - 40;
    const int rebootWidth = g_screenW - 40;
    lv_obj_set_flex_flow(screen, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_style_pad_top(screen, 16, 0);
    lv_obj_set_style_pad_bottom(screen, 12, 0);
    lv_obj_set_style_pad_left(screen, 20, 0);
    lv_obj_set_style_pad_right(screen, 20, 0);
    lv_obj_set_style_pad_row(screen, 10, 0);
    lv_obj_t* title = lv_label_create(screen);
    lv_obj_set_style_text_color(title, lv_color_hex(Theme::HUDText), 0);
    lv_obj_set_style_text_font(title, &lv_font_montserrat_20, 0);
    lv_label_set_text(title, "Settings");
#endif

    // --- Connection info ---
    lblWifi = lv_label_create(screen);
    lv_obj_set_style_text_color(lblWifi, lv_color_hex(Theme::HUDDim), 0);
    lv_obj_set_style_text_font(lblWifi, &lv_font_montserrat_12, 0);
    lv_label_set_text(lblWifi, "WiFi: --");

    lblBridge = lv_label_create(screen);
    lv_obj_set_style_text_color(lblBridge, lv_color_hex(Theme::HUDDim), 0);
    lv_obj_set_style_text_font(lblBridge, &lv_font_montserrat_12, 0);
    lv_label_set_text(lblBridge, "Bridge: --");

    // --- Brightness ---
    lv_obj_t* lblBright = lv_label_create(screen);
    lv_obj_set_style_text_color(lblBright, lv_color_hex(Theme::HUDDim), 0);
    lv_obj_set_style_text_font(lblBright, &lv_font_montserrat_12, 0);
    lv_label_set_text(lblBright, "Brightness");

    // Slider row
    lv_obj_t* sliderRow = lv_obj_create(screen);
    lv_obj_set_size(sliderRow, sliderRowWidth, 30);
    lv_obj_set_style_bg_opa(sliderRow, LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_width(sliderRow, 0, 0);
    lv_obj_set_style_pad_all(sliderRow, 0, 0);
    lv_obj_clear_flag(sliderRow, LV_OBJ_FLAG_SCROLLABLE);

    slider = lv_slider_create(sliderRow);
#if defined(BOARD_JC3636K518)
    // A drag on the slider must stay here. Gestures otherwise bubble to the page swipe.
    lv_obj_remove_flag(slider, LV_OBJ_FLAG_GESTURE_BUBBLE);
    lv_obj_remove_flag(sliderRow, LV_OBJ_FLAG_GESTURE_BUBBLE);
    lv_obj_set_height(slider, 22);
#endif
    lv_obj_set_width(slider, sliderWidth);
    lv_obj_align(slider, LV_ALIGN_LEFT_MID, 0, 0);
    lv_slider_set_range(slider, 10, 255);
    lv_slider_set_value(slider, 255, LV_ANIM_OFF);
    lv_obj_set_style_bg_color(slider, lv_color_hex(0x1E293B), 0);
    lv_obj_set_style_bg_color(slider, lv_color_hex(Theme::StatusCyan), LV_PART_INDICATOR);
    lv_obj_set_style_bg_color(slider, lv_color_hex(Theme::HUDText), LV_PART_KNOB);
    lv_obj_add_event_cb(slider, onBrightnessChange, LV_EVENT_VALUE_CHANGED, NULL);

    lblBrightVal = lv_label_create(sliderRow);
    lv_obj_set_style_text_color(lblBrightVal, lv_color_hex(Theme::HUDText), 0);
    lv_obj_set_style_text_font(lblBrightVal, &lv_font_montserrat_12, 0);
    lv_obj_align(lblBrightVal, LV_ALIGN_RIGHT_MID, 0, 0);
    lv_label_set_text(lblBrightVal, "100%");

    // --- Buttons ---
    // WiFi reset
    lv_obj_t* btnReset = lv_btn_create(screen);
    lv_obj_set_size(btnReset, resetWidth, 38);
    lv_obj_set_style_bg_color(btnReset, lv_color_hex(0x7F1D1D), 0);
    lv_obj_set_style_radius(btnReset, 6, 0);
    lv_obj_add_event_cb(btnReset, onWifiReset, LV_EVENT_CLICKED, NULL);
    lv_obj_t* lblReset = lv_label_create(btnReset);
    lv_obj_set_style_text_color(lblReset, lv_color_hex(Theme::HUDText), 0);
    lv_obj_center(lblReset);
    lv_label_set_text(lblReset, "Reset WiFi & Restart");

    // Reboot
    lv_obj_t* btnReboot = lv_btn_create(screen);
    lv_obj_set_size(btnReboot, rebootWidth, 38);
    lv_obj_set_style_bg_color(btnReboot, lv_color_hex(0x1E293B), 0);
    lv_obj_set_style_radius(btnReboot, 6, 0);
    lv_obj_add_event_cb(btnReboot, onReboot, LV_EVENT_CLICKED, NULL);
    lv_obj_t* lblReboot = lv_label_create(btnReboot);
    lv_obj_set_style_text_color(lblReboot, lv_color_hex(Theme::HUDText), 0);
    lv_obj_center(lblReboot);
    lv_label_set_text(lblReboot, "Reboot");

    // Orientation control
#if defined(BOARD_TTGO) || defined(BOARD_ESP32_C6_147)
    // Small panels: 90° step rotation (same behavior as the physical button)
    lv_obj_t* btnOrient = lv_btn_create(screen);
    lv_obj_set_size(btnOrient, g_screenW - 40, 38);
    lv_obj_set_style_bg_color(btnOrient, lv_color_hex(0x1E3A5F), 0);
    lv_obj_set_style_radius(btnOrient, 6, 0);
    lv_obj_add_event_cb(btnOrient, [](lv_event_t* e) {
        lockState();
        g_state.pendingRotation = (int8_t)((UI::getRotationIndex() + 1) & 3);
        g_state.orientationChanged = true;
        unlockState();
    }, LV_EVENT_CLICKED, NULL);
    lv_obj_t* lblOrient = lv_label_create(btnOrient);
    lv_obj_set_style_text_color(lblOrient, lv_color_hex(Theme::HUDText), 0);
    lv_obj_center(lblOrient);
    lv_label_set_text(lblOrient, "Rotate 90");
#elif defined(BOARD_IPS35)
    lv_obj_t* btnOrient = lv_btn_create(screen);
    lv_obj_set_size(btnOrient, g_screenW - 40, 38);
    lv_obj_set_style_bg_color(btnOrient, lv_color_hex(0x1E3A5F), 0);
    lv_obj_set_style_radius(btnOrient, 6, 0);
    lv_obj_add_event_cb(btnOrient, [](lv_event_t* e) {
        lockState();
        g_state.pendingLandscape = !UI::isLandscape();
        g_state.orientationChanged = true;
        unlockState();
    }, LV_EVENT_CLICKED, NULL);
    lv_obj_t* lblOrient = lv_label_create(btnOrient);
    lv_obj_set_style_text_color(lblOrient, lv_color_hex(Theme::HUDText), 0);
    lv_obj_center(lblOrient);
    lv_label_set_text(lblOrient, UI::isLandscape() ? "Switch to Portrait" : "Switch to Landscape");
#endif

    // Version
    lv_obj_t* lblVer = lv_label_create(screen);
    lv_obj_set_style_text_color(lblVer, lv_color_hex(Theme::HUDDim), 0);
    lv_obj_set_style_text_font(lblVer, &lv_font_montserrat_10, 0);
    lv_label_set_text_fmt(lblVer, "AgentDeck Display v%s", FIRMWARE_VERSION);

#if defined(BOARD_JC3636K518)
    lv_obj_align(lblWifi, LV_ALIGN_TOP_MID, 0, 96);
    lv_obj_align(lblBridge, LV_ALIGN_TOP_MID, 0, 121);
    lv_obj_align(lblBright, LV_ALIGN_TOP_MID, 0, 169);
    lv_obj_align(sliderRow, LV_ALIGN_TOP_MID, 0, 191);
    lv_obj_align(btnReset, LV_ALIGN_TOP_MID, -52, 235);
    lv_obj_align(btnReboot, LV_ALIGN_TOP_MID, 68, 235);
    lv_obj_set_hidden(lblVer, true);
    auto* bluetooth = lv_button_create(screen);
    lv_obj_set_size(bluetooth, 168, 32);
    lv_obj_align(bluetooth, LV_ALIGN_TOP_MID, 0, 276);
    WorkDeskTheme::panel(bluetooth, 0x665697);
    lblBluetooth = lv_label_create(bluetooth);
    lv_obj_set_style_text_font(lblBluetooth, &lv_font_montserrat_12, 0);
    lv_obj_set_style_text_color(lblBluetooth, lv_color_hex(WorkDeskTheme::Violet), 0);
    lv_obj_center(lblBluetooth);
    lv_obj_add_event_cb(bluetooth, [](lv_event_t*) { Net::workstationBleToggle(); }, LV_EVENT_SHORT_CLICKED, nullptr);
    lv_obj_add_event_cb(bluetooth, [](lv_event_t*) { Net::workstationBleForget(); }, LV_EVENT_LONG_PRESSED, nullptr);
    lv_obj_set_style_text_font(lblBright, &lv_font_montserrat_16, 0);
    lv_obj_set_style_bg_color(slider, lv_color_hex(WorkDeskTheme::Violet), LV_PART_INDICATOR);
    WorkDeskTheme::panel(btnReset, 0x9d607a);
    lv_obj_set_style_bg_color(btnReset, lv_color_hex(0x432c48), 0);
    WorkDeskTheme::panel(btnReboot);
    lv_obj_set_style_bg_color(btnReset, lv_color_hex(0x62425b), LV_STATE_PRESSED);
    lv_obj_set_style_bg_color(btnReboot, lv_color_hex(0x394b68), LV_STATE_PRESSED);
    lv_label_set_text_static(lblReset, "Reset Wi-Fi");
    lv_obj_set_style_text_color(lblReset, lv_color_hex(WorkDeskTheme::Rose), 0);

    lv_obj_t* const connectionLabels[] = {lblWifi, lblBridge};
    for (auto* label : connectionLabels) {
        lv_obj_set_width(label, 202);
        lv_obj_set_style_text_font(label, &lv_font_montserrat_14, 0);
        lv_obj_set_style_text_color(label, lv_color_hex(WorkDeskTheme::Muted), 0);
        lv_label_set_long_mode(label, LV_LABEL_LONG_DOT);
        lv_obj_set_style_text_align(label, LV_TEXT_ALIGN_CENTER, 0);
    }
#endif

    return screen;
}

void settingsUpdate() {
    if (!lblWifi) return;

    char buf[64];
    if (Net::wifiConnected()) {
        snprintf(buf, sizeof(buf), "WiFi: %s", Net::wifiLocalIP());
    } else {
        snprintf(buf, sizeof(buf), "WiFi: Not connected");
    }
    if (std::strcmp(lv_label_get_text(lblWifi), buf) != 0) lv_label_set_text(lblWifi, buf);

    lockState();
#if defined(BOARD_JC3636K518)
    if (Net::serialBridgeConnected()) {
        snprintf(buf, sizeof(buf), "Bridge: USB-C");
    } else if (Net::workstationBleConnected()) {
        snprintf(buf, sizeof(buf), "Bridge: Bluetooth");
    } else
#endif
    if (g_state.wsConnected) {
        if (g_state.bridgeIp[0]) {
            snprintf(buf, sizeof(buf), "Bridge: %s:%d", g_state.bridgeIp, g_state.bridgePort);
        } else {
            snprintf(buf, sizeof(buf), "Bridge: USB Serial");
        }
    } else {
        snprintf(buf, sizeof(buf), "Bridge: Disconnected");
    }
    unlockState();
    if (std::strcmp(lv_label_get_text(lblBridge), buf) != 0) lv_label_set_text(lblBridge, buf);
#if defined(BOARD_JC3636K518)
    const auto pin = Net::workstationBlePin();
    if (!Net::workstationBleAvailable()) snprintf(buf, sizeof(buf), "Bluetooth unavailable");
    else if (pin >= 0) snprintf(buf, sizeof(buf), "Pairing PIN %06ld", static_cast<long>(pin));
    else snprintf(buf, sizeof(buf), "%s", Net::workstationBleEnabled() ? "Bluetooth on" : "Enable Bluetooth");
    if (std::strcmp(lv_label_get_text(lblBluetooth), buf) != 0) lv_label_set_text(lblBluetooth, buf);
#endif
}

}  // namespace Screens
