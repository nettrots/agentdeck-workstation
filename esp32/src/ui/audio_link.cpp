#include "audio_link.h"

#if defined(BOARD_JC3636K518)
#include "screens/work_desk_theme.h"
#include <Arduino.h>

namespace {
constexpr int kRx = 39;
constexpr int kTx = 40;

char titleText[64] = "Pair the phone";
char artistText[64] = "Headphones go in the jack";
char albumText[64] = "";
bool linked = false;
uint32_t heardAt = 0;
uint32_t askedAt = 0;

lv_obj_t* titleLabel = nullptr;
lv_obj_t* artistLabel = nullptr;
lv_obj_t* albumLabel = nullptr;
char shownTitle[64] = "";
char shownArtist[64] = "";
char shownAlbum[64] = "";

uint8_t phase = 0;
uint8_t frameCmd = 0;
uint16_t frameLen = 0;
uint16_t frameGot = 0;
bool frameSkip = false;
uint8_t frame[240];

void sendFrame(uint8_t cmd, const uint8_t* data, uint16_t len) {
    uint8_t header[4] = {0xA3, cmd, (uint8_t)len, (uint8_t)(len >> 8)};
    Serial1.write(header, 4);
    if (len) Serial1.write(data, len);
}

void copyField(char* dest, const uint8_t* data, uint8_t n) {
    size_t count = n;
    if (count && data[count - 1] == 0) count--;
    if (count >= 64) count = 63;
    memcpy(dest, data, count);
    dest[count] = 0;
}

void onMetadata(const uint8_t* data, uint16_t len) {
    if (len < 4) return;
    const uint8_t n0 = data[0];
    const uint8_t n1 = data[1];
    const uint8_t n2 = data[2];
    if ((uint16_t)4 + n0 + n1 + n2 > len) return;
    const uint8_t* p = data + 4;
    copyField(titleText, p, n0);
    p += n0;
    copyField(artistText, p, n1);
    p += n1;
    copyField(albumText, p, n2);
    if (!titleText[0]) snprintf(titleText, sizeof(titleText), "Now playing");
    linked = true;
}

void onFrame(uint8_t cmd, const uint8_t* data, uint16_t len) {
    heardAt = millis();
    linked = true;
    if (cmd == 6) onMetadata(data, len);
}

void feed(uint8_t byte) {
    switch (phase) {
        case 0:
            if (byte == 0xBD) phase = 1;
            break;
        case 1:
            frameCmd = byte;
            phase = 2;
            break;
        case 2:
            frameLen = byte;
            phase = 3;
            break;
        case 3:
            frameLen |= (uint16_t)byte << 8;
            frameGot = 0;
            frameSkip = frameLen > sizeof(frame);
            if (frameLen == 0) {
                onFrame(frameCmd, frame, 0);
                phase = 0;
            } else {
                phase = 4;
            }
            break;
        default:
            if (!frameSkip) frame[frameGot] = byte;
            if (++frameGot >= frameLen) {
                if (!frameSkip) onFrame(frameCmd, frame, frameLen);
                phase = 0;
            }
            break;
    }
}

void transport(uint8_t key) {
    sendFrame(0x03, &key, 1);
}

lv_obj_t* makeButton(lv_obj_t* root, int x, const char* text, lv_event_cb_t cb) {
    auto* control = lv_button_create(root);
    lv_obj_set_size(control, 72, 36);
    WorkDeskTheme::panel(control, 0x5b5188);
    lv_obj_set_style_bg_color(control, lv_color_hex(0x384267), LV_STATE_PRESSED);
    lv_obj_align(control, LV_ALIGN_CENTER, x, 42);
    lv_obj_add_event_cb(control, cb, LV_EVENT_CLICKED, nullptr);
    auto* label = lv_label_create(control);
    lv_label_set_text_static(label, text);
    lv_obj_set_style_text_color(label, lv_color_hex(WorkDeskTheme::Ink), 0);
    lv_obj_center(label);
    return control;
}
}

namespace AudioLink {
void init() {
    Serial1.setRxBufferSize(1024);
    Serial1.begin(921600, SERIAL_8N1, kRx, kTx);
    uint8_t idle = 0x00;
    sendFrame(0x09, &idle, 1);
    Serial.println("[Audio] talking to the Bluetooth chip");
}

void poll() {
    while (Serial1.available() > 0) feed((uint8_t)Serial1.read());
    const uint32_t now = millis();
    if (now - askedAt >= 2000) {
        askedAt = now;
        sendFrame(0x08, nullptr, 0);
        // The other chip can map this same knob to the phone's volume.
        // Keep that off. Turning the knob changes pages.
        uint8_t idle = 0x00;
        sendFrame(0x09, &idle, 1);
    }
}

lv_obj_t* createScreen() {
    auto* root = lv_obj_create(nullptr);
    WorkDeskTheme::chrome(root, "Music", WorkDeskTheme::Sky, WorkDeskTheme::Music);

    titleLabel = lv_label_create(root);
    lv_obj_set_width(titleLabel, 240);
    lv_label_set_long_mode(titleLabel, LV_LABEL_LONG_DOT);
    lv_obj_set_style_text_font(titleLabel, &lv_font_montserrat_20, 0);
    lv_obj_set_style_text_align(titleLabel, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_align(titleLabel, LV_ALIGN_CENTER, 0, -58);

    artistLabel = lv_label_create(root);
    lv_obj_set_width(artistLabel, 240);
    lv_label_set_long_mode(artistLabel, LV_LABEL_LONG_DOT);
    lv_obj_set_style_text_font(artistLabel, &lv_font_montserrat_14, 0);
    lv_obj_set_style_text_color(artistLabel, lv_color_hex(WorkDeskTheme::Muted), 0);
    lv_obj_set_style_text_align(artistLabel, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_align(artistLabel, LV_ALIGN_CENTER, 0, -28);

    albumLabel = lv_label_create(root);
    lv_obj_set_width(albumLabel, 240);
    lv_label_set_long_mode(albumLabel, LV_LABEL_LONG_DOT);
    lv_obj_set_style_text_font(albumLabel, &lv_font_montserrat_12, 0);
    lv_obj_set_style_text_color(albumLabel, lv_color_hex(WorkDeskTheme::Sky), 0);
    lv_obj_set_style_text_align(albumLabel, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_align(albumLabel, LV_ALIGN_CENTER, 0, -8);

    makeButton(root, -80, "Prev", [](lv_event_t*) { transport(4); });
    makeButton(root, 0, "Play", [](lv_event_t*) { transport(5); });
    makeButton(root, 80, "Next", [](lv_event_t*) { transport(3); });

    auto* hint = lv_label_create(root);
    lv_label_set_text_static(hint, "Plug headphones into the jack");
    lv_obj_set_style_text_font(hint, &lv_font_montserrat_12, 0);
    lv_obj_set_style_text_color(hint, lv_color_hex(WorkDeskTheme::Muted), 0);
    lv_obj_align(hint, LV_ALIGN_CENTER, 0, 86);
    return root;
}

void update() {
    if (!titleLabel) return;
    if (linked && millis() - heardAt > 8000) {
        linked = false;
        snprintf(titleText, sizeof(titleText), "Phone not linked");
        snprintf(artistText, sizeof(artistText), "Pair it in Bluetooth");
        albumText[0] = 0;
    }
    if (strcmp(shownTitle, titleText)) {
        snprintf(shownTitle, sizeof(shownTitle), "%s", titleText);
        lv_label_set_text(titleLabel, shownTitle);
    }
    if (strcmp(shownArtist, artistText)) {
        snprintf(shownArtist, sizeof(shownArtist), "%s", artistText);
        lv_label_set_text(artistLabel, shownArtist);
    }
    if (strcmp(shownAlbum, albumText)) {
        snprintf(shownAlbum, sizeof(shownAlbum), "%s", albumText);
        lv_label_set_text(albumLabel, albumText);
    }
}
}
#else
namespace AudioLink {
void init() {}
void poll() {}
lv_obj_t* createScreen() { return nullptr; }
void update() {}
}
#endif
