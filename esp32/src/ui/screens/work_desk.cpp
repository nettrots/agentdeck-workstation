#if defined(BOARD_JC3636K518)
#include "work_desk.h"
#include "work_desk_theme.h"
#include <Arduino.h>
#include <algorithm>
#include <esp_timer.h>
#include <esp_random.h>
#include <time.h>
#include "../../../boards/board_config.h"
#include "../../net/ws_client.h"
#include "../../net/serial_client.h"
#include "../../net/wifi_manager.h"
#include "../../net/workstation_ble.h"
#include "../../state/agent_state.h"
#include "../../state/workstation_telemetry.h"

WorkstationTelemetry g_workstationTelemetry{};
UsageBoard g_usage{};

namespace WorkDesk {
namespace {
using namespace WorkDeskTheme;
lv_obj_t* connection;
lv_obj_t* batteryLabel;
lv_obj_t* linkLabel;
lv_obj_t* attentionLabel;
lv_obj_t* workingLabel;
lv_obj_t* totals;
lv_obj_t* sessionCard;
lv_obj_t* sessionStatus;
lv_obj_t* sessionProject;
lv_obj_t* sessionModel;
lv_obj_t* sessionPrompt;
lv_obj_t* sessionChoices;
lv_obj_t* position;
lv_obj_t* sessionHint;
lv_obj_t* statusRing[10];
lv_obj_t* cardAccent;
constexpr uint32_t statusColors[] = {Amber, Sky, Teal};
char selectedId[32];
char pressedId[32];
char openSessionId[32];
char openRequest[9];
char openKind;
uint32_t openStarted;
uint32_t feedbackAt;
const char* feedback;
bool openPending;
int browseDelta;
int entryDirection;
lv_obj_t* clockLabel;
lv_obj_t* timerNote;
lv_obj_t* startLabel;
lv_obj_t* timerArc;
uint32_t timerLength = 25 * 60 * 1000;
uint32_t remaining = timerLength;
uint32_t startMs;
bool running;
lv_obj_t* resourceLabels[3];
lv_obj_t* resourceValues[3];
lv_obj_t* resourceBars[3];
lv_obj_t* resourceNote;
lv_obj_t* weatherCity;
lv_obj_t* weatherTemp;
lv_obj_t* weatherDescription;
lv_obj_t* weatherRange;
lv_obj_t* weatherNote;
lv_obj_t* portLights[4];
lv_obj_t* usageRows[5];
lv_obj_t* usageName[5];
lv_obj_t* usageValue[5];
lv_obj_t* usageNote;
struct UsageAlarm {
    bool armed;
    bool ringing;
    char key[40];
    uint32_t dueAt;
    uint32_t syncedAt;
} usageAlarm;
uint32_t usageHintAt;
lv_obj_t* portStates[4];
lv_obj_t* portsNote;
constexpr const char* resourceNames[] = {"CPU", "Memory", "System drive"};
constexpr uint32_t resourceColors[] = {Sky, Violet, Teal};
constexpr const char* portNumbers[] = {"3000", "5173", "8000", "8080"};

struct DailyWord { const char* word; const char* meaning; const char* pronunciation; };
// Stress follows Diksiyonaryo.ph and the cited native-speaker pronunciation guides.
constexpr DailyWord dailyWords[] = {
    {"Salamat", "Thank you", "sah-LAH-maht"},
    {"Umaga", "Morning", "oo-MAH-gah"},
    {"Liwanag", "Light or brightness", "lee-WAH-nahg"},
    {"Araw", "Sun or day", "AH-rahw"},
    {"Buwan", "Moon or month", "boo-WAHN"},
    {"Bituin", "Star", "bee-too-EEN"},
    {"Ulap", "Cloud", "OO-lahp"},
    {"Tahanan", "Home", "tah-HAH-nahn"},
    {"Saya", "Joy or happiness", "sah-YAH"},
    {"Mabuhay", "Long live! / Welcome!", "mah-BOO-high"},
    {"Kaibigan", "Friend", "kah-ee-BEE-gahn"},
    {"Liwayway", "Dawn or daybreak", "lee-why-WHY"},
};
constexpr DailyWord englishWords[] = {
    {"Perspicacious", "Quick to understand", "per-spih-KAY-shus"},
    {"Equanimity", "Calm under pressure", "ee-kwuh-NIM-ih-tee"},
    {"Ephemeral", "Lasting a short time", "ih-FEM-er-ul"},
    {"Inchoate", "Only partly formed", "in-KOH-it"},
    {"Assiduous", "Showing steady effort", "uh-SIJ-oo-us"},
    {"Laconic", "Using very few words", "luh-KON-ik"},
    {"Sagacious", "Showing wise judgment", "suh-GAY-shus"},
    {"Prosaic", "Ordinary or unimaginative", "proh-ZAY-ik"},
    {"Mellifluous", "Smooth and pleasant to hear", "muh-LIF-loo-us"},
    {"Trenchant", "Sharp and effective", "TREN-chunt"},
    {"Recondite", "Known to few people", "REK-un-dyte"},
    {"Sanguine", "Optimistic", "SANG-gwin"},
};
struct Greeting { const char* text; const char* language; };
constexpr Greeting greetings[] = {
    {"Kumusta", "Filipino"}, {"Hola", "Spanish"}, {"Bonjour", "French"},
    {"Ciao", "Italian"}, {"Aloha", "Hawaiian"}, {"Hallo", "German"},
    {"Namaste", "Hindi"}, {"Merhaba", "Turkish"}, {"Jambo", "Swahili"},
    {"Shalom", "Hebrew"}, {"Hej", "Swedish"}, {"Kia ora", "Maori"}, {"Salam", "Arabic"},
};
constexpr int wordCount = sizeof(dailyWords) / sizeof(dailyWords[0]);
static_assert(wordCount == sizeof(englishWords) / sizeof(englishWords[0]));
constexpr int greetingCount = sizeof(greetings) / sizeof(greetings[0]);
constexpr long firstWordDay = 20788; // 2026-12-01 in local calendar days since Unix epoch.
lv_obj_t* homeGreeting;
lv_obj_t* homeGreetingLanguage;
lv_obj_t* homeCity;
lv_obj_t* homeConditions;
lv_obj_t* homePrecipitation;
lv_obj_t* homeForecast;
lv_obj_t* homeTemperature;
lv_obj_t* homeWordCaption;
lv_obj_t* homeWord;
lv_obj_t* homeMeaning;
lv_obj_t* homePronunciation;
lv_obj_t* petCanvas;
lv_obj_t* petNote;
uint32_t petAt;
bool petHappy;
constexpr int petWidth = 48;
constexpr int petHeight = 40;
constexpr uint32_t petBackground = 0x172237;
// 48 RGB565 pixels per row gives a 96-byte stride, aligned for this display.
alignas(32) uint16_t petPixels[petWidth * petHeight];

// GPIO8 pulses for a clockwise detent and GPIO7 for counterclockwise, but one
// physical click drives both pins a few milliseconds apart. Counting each
// falling edge steps the page and then steps it back. Sample both levels
// instead. A detent counts once: the first level that holds for 2 ms with
// exactly one pin low, after both pins were high. The rest of that click,
// including both pins low, is ignored until the knob is idle again.
portMUX_TYPE wheelLock = portMUX_INITIALIZER_UNLOCKED;
volatile int wheelDelta;
esp_timer_handle_t wheelTimer;
uint8_t wheelCandidate = 0b11;
int wheelCandidateMs = 0;
bool wheelIdle = true;

void sampleWheel(void*) {
    const uint8_t levels = (digitalRead(BOARD_PIN_KNOB_CW) ? 0b10 : 0) | (digitalRead(BOARD_PIN_KNOB_CCW) ? 0b01 : 0);
    if (levels != wheelCandidate) {
        wheelCandidate = levels;
        wheelCandidateMs = 1;
        return;
    }
    if (wheelCandidateMs < 2) {
        if (++wheelCandidateMs < 2) return;
    } else {
        return;
    }
    if (levels == 0b11) {
        wheelIdle = true;
        return;
    }
    if (!wheelIdle) return;
    wheelIdle = false;
    if (levels == 0b00) return;
    portENTER_CRITICAL(&wheelLock);
    wheelDelta += levels == 0b01 ? 1 : -1;
    portEXIT_CRITICAL(&wheelLock);
}

lv_obj_t* screen(const char* title, uint32_t accent, int page) {
    auto* root = lv_obj_create(nullptr);
    chrome(root, title, accent, page);
    return root;
}

lv_obj_t* centered(lv_obj_t* parent, int y, int width = 250) {
    auto* label = lv_label_create(parent);
    lv_obj_set_width(label, width);
    lv_label_set_long_mode(label, LV_LABEL_LONG_DOT);
    lv_obj_set_style_text_align(label, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_align(label, LV_ALIGN_TOP_MID, 0, y);
    return label;
}

void setLabel(lv_obj_t* label, const char* text) {
    if (strcmp(lv_label_get_text(label), text)) lv_label_set_text(label, text);
}

void setTextColor(lv_obj_t* label, uint32_t color) {
    const auto value = lv_color_hex(color);
    if (!lv_color_eq(lv_obj_get_style_text_color(label, LV_PART_MAIN), value))
        lv_obj_set_style_text_color(label, value, 0);
}

WorkstationTelemetry recentTelemetry(bool connected) {
    lockState();
    auto sample = g_workstationTelemetry;
    unlockState();
    if (!connected || millis() - sample.receivedAt > 25000) sample.sampledAt = 0;
    return sample;
}

const char* weatherCondition(int code) {
    if (code == 0) return "Clear";
    if (code == 1 || code == 2) return "Partly cloudy";
    if (code == 3) return "Overcast";
    if (code == 45 || code == 48) return "Fog";
    if ((code >= 71 && code <= 77) || code == 85 || code == 86) return "Snow";
    if (code >= 95) return "Thunderstorms";
    return code >= 51 && code <= 82 ? "Rain or drizzle" : "Conditions unavailable";
}

bool hasForecast(const WorkstationTelemetry& data) {
    return data.sampledAt && data.city[0] && data.weatherAge >= 0 && data.weatherAge <= 60 && data.conditions >= 0;
}

void drawPet(bool happy) {
    constexpr const char* cat[] = {
        ".F......F.", ".FP....PF.", ".FFFFF.FF.", "FFFFFFFFFF",
        "FFEFFFFEFF", "FPFFFFFFFF", "FFFFPFFFPF", ".FFFFFFFF.",
        "..FFFFFF..",
    };
    const uint16_t background = lv_color_to_u16(lv_color_hex(petBackground));
    const uint16_t fur = lv_color_to_u16(lv_color_hex(Amber));
    const uint16_t blush = lv_color_to_u16(lv_color_hex(happy ? 0xff83a5 : Rose));
    const uint16_t eye = lv_color_to_u16(lv_color_hex(happy ? Violet : petBackground));
    std::fill_n(petPixels, petWidth * petHeight, background);
    for (int y = 0; y < 9; ++y) {
        for (int x = 0; x < 10; ++x) {
            const char pixel = cat[y][x];
            if (pixel == '.') continue;
            const uint16_t color = pixel == 'F' ? fur : pixel == 'P' ? blush : eye;
            for (int dy = 0; dy < 4; ++dy) std::fill_n(petPixels + (y * 4 + dy + 2) * petWidth + x * 4 + 4, 4, color);
        }
    }
    lv_obj_invalidate(petCanvas);
}

void petTapped(lv_event_t*) {
    petAt = millis();
    petHappy = true;
    drawPet(true);
    lv_label_set_text_static(petNote, "Purr...");
    lv_obj_fade_in(petNote, 130, 0);
}

lv_obj_t* panel(lv_obj_t* root, int width, int height, int y) {
    auto* box = lv_obj_create(root);
    lv_obj_remove_style_all(box);
    lv_obj_set_size(box, width, height);
    lv_obj_align(box, LV_ALIGN_TOP_MID, 0, y);
    WorkDeskTheme::panel(box);
    lv_obj_set_clickable(box, false);
    lv_obj_set_scrollable(box, false);
    return box;
}

lv_obj_t* footer(lv_obj_t* root) {
    auto* label = centered(root, 277, 218);
    lv_obj_set_style_text_color(label, lv_color_hex(Muted), 0);
    return label;
}

void showOpenFeedback(const char* message, uint32_t now) {
    feedback = message;
    feedbackAt = now;
}

void openSelected(lv_event_t*) {
    if (openPending || !openKind || browseDelta || strcmp(pressedId, selectedId) ||
        lv_screen_active() != lv_obj_get_screen(sessionCard)) return;
    if (!Net::serialBridgeConnected() && !Net::workstationBleConnected() && !Net::wsConnected()) {
        showOpenFeedback("AgentDeck offline", millis());
        return;
    }
    // Only IDs issued by Workstation go into this JSON frame.
    if (strlen(selectedId) != 27 || strncmp(selectedId, "orca-", 5) ||
        strspn(selectedId + 5, "0123456789abcdef") != 22) return;
    snprintf(openSessionId, sizeof(openSessionId), "%s", selectedId);
    snprintf(openRequest, sizeof(openRequest), "%08lx", (unsigned long)esp_random());
    char command[Net::OUTBOUND_MAX_LEN];
    snprintf(command, sizeof(command),
             "{\"type\":\"session_command\",\"sessionId\":\"%s\","
             "\"command\":{\"type\":\"workstation_open_orca\",\"request\":\"%s\"}}",
             openSessionId, openRequest);
    openStarted = millis();
    openPending = true;
    Net::queueOutbound(command);
}

uint8_t priorityOf(const SessionInfo& session) {
    if (strncmp(session.state, "awaiting", 8) == 0) return 0;
    if (strcmp(session.state, "processing") == 0) return 1;
    return 2;
}

const char* agentLabel(const char* kind) {
    if (!strncmp(kind, "codex", 5)) return "Codex";
    if (!strncmp(kind, "claude", 6)) return "Claude";
    if (!strcmp(kind, "github-copilot")) return "Copilot";
    if (!strcmp(kind, "cursor")) return "Cursor";
    if (!strncmp(kind, "grok", 4)) return "Grok";
    if (!strcmp(kind, "opencode")) return "OpenCode";
    if (!strcmp(kind, "gemini")) return "Gemini";
    return *kind ? kind : "Agent";
}

lv_obj_t* button(lv_obj_t* root, int x, int y, int width, const char* text, lv_event_cb_t cb) {
    auto* control = lv_button_create(root);
    lv_obj_set_size(control, width, 35);
    WorkDeskTheme::panel(control, 0x5b5188);
    lv_obj_set_style_bg_color(control, lv_color_hex(0x384267), LV_STATE_PRESSED);
    lv_obj_set_style_text_color(control, lv_color_hex(Ink), 0);
    lv_obj_align(control, LV_ALIGN_CENTER, x, y);
    lv_obj_add_event_cb(control, cb, LV_EVENT_CLICKED, nullptr);
    auto* label = lv_label_create(control);
    lv_label_set_text_static(label, text);
    lv_obj_center(label);
    return label;
}

void toggleTimer(lv_event_t*) {
    if (running) {
        const uint32_t elapsed = millis() - startMs;
        remaining = elapsed < remaining ? remaining - elapsed : 0;
        running = false;
    } else {
        if (!remaining) remaining = timerLength;
        startMs = millis();
        running = true;
    }
}

void resetTimer(lv_event_t*) { running = false; remaining = timerLength; }
void changeLength(lv_event_t*) {
    timerLength = timerLength == 25 * 60 * 1000 ? 5 * 60 * 1000 : 25 * 60 * 1000;
    resetTimer(nullptr);
}
}

void initWheel() {
    pinMode(BOARD_PIN_KNOB_CW, INPUT_PULLUP);
    pinMode(BOARD_PIN_KNOB_CCW, INPUT_PULLUP);
    const esp_timer_create_args_t timer{.callback = sampleWheel, .name = "knob"};
    esp_timer_create(&timer, &wheelTimer);
    esp_timer_start_periodic(wheelTimer, 1000);
}

int readWheel() {
    portENTER_CRITICAL(&wheelLock);
    const int delta = wheelDelta;
    wheelDelta = 0;
    portEXIT_CRITICAL(&wheelLock);
    return delta;
}

lv_obj_t* statusChip(lv_obj_t* row) {
    auto* label = lv_label_create(row);
    lv_obj_set_clickable(label, false);
    lv_obj_set_style_text_font(label, &lv_font_montserrat_12, 0);
    return label;
}

void formatRemain(char* out, size_t size, uint32_t ms) {
    const uint32_t minutes = (ms + 59999) / 60000;
    if (minutes >= 48 * 60) snprintf(out, size, "%luh", (unsigned long)(minutes / 60));
    else if (minutes >= 60) snprintf(out, size, "%luh %lum", (unsigned long)(minutes / 60), (unsigned long)(minutes % 60));
    else snprintf(out, size, "%lum", (unsigned long)minutes);
}

void syncUsageAlarm(uint32_t now) {
    if (!usageAlarm.armed || usageAlarm.ringing) return;
    lockState();
    const auto board = g_usage;
    unlockState();
    const UsageLine* line = nullptr;
    for (uint8_t i = 0; i < board.count; ++i) {
        char key[40];
        snprintf(key, sizeof(key), "%s|%s", board.lines[i].provider, board.lines[i].account);
        if (!strcmp(key, usageAlarm.key)) { line = &board.lines[i]; break; }
    }
    if (!line || !line->resetSec) {
        usageAlarm = {};
        return;
    }
    if (board.receivedAt != usageAlarm.syncedAt) {
        const uint32_t nextDue = now + line->resetSec * 1000u;
        const int32_t delta = static_cast<int32_t>(nextDue - usageAlarm.dueAt);
        if (!usageAlarm.syncedAt || delta < 10 * 60 * 1000) usageAlarm.dueAt = nextDue;
        else usageAlarm.ringing = true;
        usageAlarm.syncedAt = board.receivedAt;
    }
    if (!usageAlarm.ringing && static_cast<int32_t>(now - usageAlarm.dueAt) >= 0) usageAlarm.ringing = true;
}

void showCount(lv_obj_t* label, bool visible, const char* symbol, unsigned count, uint32_t color) {
    if (!visible) {
        lv_obj_add_flag(label, LV_OBJ_FLAG_HIDDEN);
        return;
    }
    char text[16];
    snprintf(text, sizeof(text), "%s %u", symbol, count);
    setLabel(label, text);
    setTextColor(label, color);
    lv_obj_remove_flag(label, LV_OBJ_FLAG_HIDDEN);
}

void initBatteryIndicator() {
    analogSetPinAttenuation(BOARD_PIN_BATTERY, ADC_11db);
    auto* row = lv_obj_create(lv_layer_top());
    lv_obj_remove_style_all(row);
    lv_obj_set_clickable(row, false);
    lv_obj_set_size(row, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
    lv_obj_set_flex_flow(row, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(row, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_column(row, 8, 0);
    lv_obj_align(row, LV_ALIGN_TOP_MID, 0, 16);
    batteryLabel = statusChip(row);
    linkLabel = statusChip(row);
    attentionLabel = statusChip(row);
    workingLabel = statusChip(row);
    auto* timer = lv_timer_create([](lv_timer_t*) {
        int total = 0;
        for (int i = 0; i < 8; ++i) total += analogReadMilliVolts(BOARD_PIN_BATTERY);
        const int sample = total / 4;
        static int smoothMv = 0;
        smoothMv = smoothMv == 0 ? sample : (smoothMv * 7 + sample) / 8;
        const int mv = smoothMv;
        static bool logged = false;
        if (!logged) {
            Serial.printf("[Battery] power rail %d mV\n", mv);
            logged = true;
        }
        if (mv > 4300 && mv <= 5500) {
            setLabel(batteryLabel, LV_SYMBOL_BATTERY_FULL " EXT");
            setTextColor(batteryLabel, Sky);
        } else if (mv < 3000 || mv > 4300) {
            setLabel(batteryLabel, LV_SYMBOL_BATTERY_EMPTY " --");
            setTextColor(batteryLabel, Muted);
        } else {
            // Approximate single-cell charge from the rail voltage under load.
            constexpr int voltage[] = {3350, 3550, 3700, 3800, 3900, 4030, 4180};
            constexpr int charge[] = {0, 10, 25, 50, 70, 85, 100};
            int percent = 0;
            for (size_t i = 1; i < sizeof(voltage) / sizeof(voltage[0]); ++i) {
                if (mv >= voltage[i]) { percent = charge[i]; continue; }
                if (mv > voltage[i - 1]) {
                    percent += (mv - voltage[i - 1]) * (charge[i] - charge[i - 1]) /
                               (voltage[i] - voltage[i - 1]);
                }
                break;
            }
            // One shared label. Hold the shown 5% step until the cell is a
            // full step away, so ADC noise does not flip 70 and 75 by screen.
            const int rounded = (percent + 2) / 5 * 5;
            static int shown = -1;
            if (shown < 0 || percent <= shown - 5 || percent >= shown + 5) shown = rounded;
            percent = shown;
            const char* symbol = percent >= 85 ? LV_SYMBOL_BATTERY_FULL : percent >= 65 ? LV_SYMBOL_BATTERY_3 :
                                 percent >= 35 ? LV_SYMBOL_BATTERY_2 : percent >= 10 ? LV_SYMBOL_BATTERY_1 : LV_SYMBOL_BATTERY_EMPTY;
            char text[20];
            snprintf(text, sizeof(text), "%s ~%d%%", symbol, percent);
            setLabel(batteryLabel, text);
            setTextColor(batteryLabel, percent <= 15 ? Amber : Teal);
        }

        const bool usb = Net::serialBridgeConnected();
        const bool bluetooth = !usb && Net::workstationBleConnected();
        const bool wifi = !usb && !bluetooth && (Net::wifiConnected() || Net::wsConnected());
        if (usb) {
            setLabel(linkLabel, LV_SYMBOL_USB);
            setTextColor(linkLabel, Teal);
        } else if (bluetooth) {
            setLabel(linkLabel, LV_SYMBOL_BLUETOOTH);
            setTextColor(linkLabel, Violet);
        } else if (wifi) {
            setLabel(linkLabel, LV_SYMBOL_WIFI);
            setTextColor(linkLabel, Sky);
        } else {
            setLabel(linkLabel, LV_SYMBOL_WARNING);
            setTextColor(linkLabel, Amber);
        }

        unsigned waiting = 0, working = 0;
        lockState();
        for (uint8_t i = 0; i < g_state.sessionCount; ++i) {
            if (strncmp(g_state.sessions[i].state, "awaiting", 8) == 0) ++waiting;
            else if (!strcmp(g_state.sessions[i].state, "processing")) ++working;
        }
        unlockState();
        syncUsageAlarm(millis());
        if (usageAlarm.ringing && waiting == 0) {
            setLabel(attentionLabel, LV_SYMBOL_BELL);
            setTextColor(attentionLabel, Amber);
            lv_obj_remove_flag(attentionLabel, LV_OBJ_FLAG_HIDDEN);
        } else {
            showCount(attentionLabel, waiting > 0, LV_SYMBOL_BELL, waiting, Amber);
        }
        showCount(workingLabel, working > 0, LV_SYMBOL_PLAY, working, Sky);
    }, 1000, nullptr);
    lv_timer_ready(timer);
}

lv_obj_t* createHome() {
    auto* root = lv_obj_create(nullptr);
    homeGreeting = chrome(root, "Kumusta, Vince", Rose, Home);
    lv_obj_align(homeGreeting, LV_ALIGN_TOP_MID, 0, 34);
    homeGreetingLanguage = centered(root, 62, 130);
    lv_obj_set_style_text_font(homeGreetingLanguage, &lv_font_montserrat_10, 0);
    setTextColor(homeGreetingLanguage, Rose);

    auto* forecast = panel(root, 222, 65, 78);
    homeCity = lv_label_create(forecast);
    lv_obj_set_width(homeCity, 120);
    lv_label_set_long_mode(homeCity, LV_LABEL_LONG_DOT);
    lv_obj_set_style_text_font(homeCity, &lv_font_montserrat_12, 0);
    setTextColor(homeCity, Sky);
    lv_obj_align(homeCity, LV_ALIGN_TOP_LEFT, 14, 6);
    homeConditions = lv_label_create(forecast);
    lv_obj_set_width(homeConditions, 126);
    lv_label_set_long_mode(homeConditions, LV_LABEL_LONG_DOT);
    lv_obj_set_style_text_font(homeConditions, &lv_font_montserrat_12, 0);
    lv_obj_align(homeConditions, LV_ALIGN_TOP_LEFT, 14, 24);
    homePrecipitation = lv_label_create(forecast);
    lv_obj_set_style_text_font(homePrecipitation, &lv_font_montserrat_12, 0);
    setTextColor(homePrecipitation, Muted);
    lv_obj_align(homePrecipitation, LV_ALIGN_TOP_LEFT, 14, 43);
    homeForecast = lv_label_create(forecast);
    lv_obj_set_style_text_font(homeForecast, &lv_font_montserrat_12, 0);
    lv_obj_align(homeForecast, LV_ALIGN_TOP_RIGHT, -12, 43);
    homeTemperature = lv_label_create(forecast);
    lv_obj_set_style_text_font(homeTemperature, &lv_font_montserrat_24, 0);
    setTextColor(homeTemperature, Sky);
    lv_obj_align(homeTemperature, LV_ALIGN_TOP_RIGHT, -12, 5);

    auto* wordCard = panel(root, 226, 103, 149);
    auto* caption = centered(wordCard, 9, 204);
    homeWordCaption = caption;
    lv_obj_set_style_text_font(caption, &lv_font_montserrat_10, 0);
    setTextColor(caption, Violet);
    homeWord = centered(wordCard, 25, 204);
    lv_obj_set_style_text_font(homeWord, &lv_font_montserrat_24, 0);
    homeMeaning = centered(wordCard, 61, 204);
    homePronunciation = centered(wordCard, 80, 204);
    lv_obj_set_style_text_font(homePronunciation, &lv_font_montserrat_12, 0);
    setTextColor(homePronunciation, Violet);

    auto* pet = panel(root, 166, 44, 262);
    lv_obj_set_style_bg_color(pet, lv_color_hex(petBackground), 0);
    lv_obj_set_style_bg_grad_dir(pet, LV_GRAD_DIR_NONE, 0);
    lv_obj_set_clickable(pet, true);
    lv_obj_add_event_cb(pet, petTapped, LV_EVENT_SHORT_CLICKED, nullptr);
    petCanvas = lv_canvas_create(pet);
    lv_canvas_set_buffer(petCanvas, petPixels, petWidth, petHeight, LV_COLOR_FORMAT_RGB565);
    lv_obj_set_clickable(petCanvas, false);
    lv_obj_align(petCanvas, LV_ALIGN_LEFT_MID, 12, 0);
    drawPet(false);
    auto* petName = lv_label_create(pet);
    lv_label_set_text_static(petName, "Byte");
    lv_obj_align(petName, LV_ALIGN_TOP_LEFT, 69, 5);
    petNote = lv_label_create(pet);
    lv_label_set_text_static(petNote, "Tap to pet");
    lv_obj_set_style_text_font(petNote, &lv_font_montserrat_12, 0);
    setTextColor(petNote, Rose);
    lv_obj_align(petNote, LV_ALIGN_TOP_LEFT, 69, 24);
    return root;
}

void updateHome(bool connected) {
    const auto data = recentTelemetry(connected);
    const bool forecastReady = hasForecast(data);
    char temperature[22] = "--";
    char forecast[32] = "";
    char precipitation[22] = "";
    const char* conditions = "No forecast yet";
    if (forecastReady) {
        snprintf(temperature, sizeof(temperature), "%d\xc2\xb0" "F", data.temperature);
        snprintf(forecast, sizeof(forecast), "H %d\xc2\xb0   L %d\xc2\xb0", data.high, data.low);
        snprintf(precipitation, sizeof(precipitation), "Precip %d%%", data.rain);
        conditions = data.conditions == 0 && data.daylight == 1 ? "Sunny" : weatherCondition(data.conditions);
    }
    setLabel(homeCity, data.city[0] ? data.city : "Weather");
    setLabel(homeForecast, forecast);
    setLabel(homeTemperature, temperature);
    setLabel(homeConditions, conditions);
    setLabel(homePrecipitation, precipitation);

    // The paired PC supplies its local UTC offset. The board's NTP clock keeps
    // the word rotating during a connection outage once it has synced.
    constexpr time_t earliestKnownDate = 1704067200;
    const time_t clock = time(nullptr);
    const int offset = constrain(data.localUtcOffsetMinutes, -720, 840);
    const time_t seconds = data.sampledAt >= earliestKnownDate ? static_cast<time_t>(data.sampledAt) : clock;
    static long rotationDay = 0;
    if (seconds >= earliestKnownDate) {
        rotationDay = (seconds + offset * 60) / 86400 - firstWordDay;
    }
    const int rotation = ((rotationDay % (2 * wordCount)) + 2 * wordCount) % (2 * wordCount);
    const bool filipino = rotation % 2 == 0;
    const auto& word = filipino ? dailyWords[rotation / 2] : englishWords[rotation / 2];
    const auto& greeting = greetings[(rotationDay % greetingCount + greetingCount) % greetingCount];
    char greetingText[34];
    snprintf(greetingText, sizeof(greetingText), "%s, Vince", greeting.text);
    setLabel(homeGreeting, greetingText);
    setLabel(homeGreetingLanguage, greeting.language);
    setLabel(homeWordCaption, filipino ? "FILIPINO WORD OF THE DAY" : "ENGLISH WORD OF THE DAY");
    setLabel(homeWord, word.word);
    setLabel(homeMeaning, word.meaning);
    setLabel(homePronunciation, word.pronunciation);

    if (petHappy && millis() - petAt >= 1100) {
        petHappy = false;
        drawPet(false);
        lv_label_set_text_static(petNote, "Tap to pet");
    }
}

lv_obj_t* createSessions() {
    auto* root = screen("Agent sessions", Teal, Sessions);
    // Each tick follows the same clockwise order as the rotary selector.
    for (int i = 0; i < 10; ++i) {
        auto* tick = lv_arc_create(root);
        statusRing[i] = tick;
        lv_obj_remove_style_all(tick);
        lv_obj_set_size(tick, 328, 328);
        lv_obj_center(tick);
        lv_obj_set_style_bg_opa(tick, LV_OPA_TRANSP, 0);
        lv_obj_set_style_arc_width(tick, 4, LV_PART_MAIN);
        lv_obj_set_style_arc_rounded(tick, true, LV_PART_MAIN);
        lv_obj_set_style_arc_opa(tick, LV_OPA_COVER, LV_PART_MAIN);
        lv_obj_set_style_arc_opa(tick, LV_OPA_TRANSP, LV_PART_INDICATOR);
        lv_obj_set_clickable(tick, false);
        lv_obj_set_scrollable(tick, false);
        lv_arc_set_bg_angles(tick, (141 + 26 * i) % 360, (156 + 26 * i) % 360);
        lv_obj_set_style_arc_color(tick, lv_color_hex(0x263b4d), LV_PART_MAIN);
    }
    connection = centered(root, 73, 216);
    lv_obj_set_style_text_font(connection, &lv_font_montserrat_12, 0);
    totals = centered(root, 106, 238);
    lv_obj_set_style_text_font(totals, &lv_font_montserrat_18, 0);
    sessionCard = lv_button_create(root);
    lv_obj_set_size(sessionCard, 238, 110);
    lv_obj_align(sessionCard, LV_ALIGN_TOP_MID, 0, 138);
    WorkDeskTheme::panel(sessionCard);
    lv_obj_set_style_bg_color(sessionCard, lv_color_hex(0x32455e), LV_STATE_PRESSED);
    lv_obj_add_flag(sessionCard, LV_OBJ_FLAG_GESTURE_BUBBLE);
    // A tap steps one session. Turning past either end continues onto the next page.
    lv_obj_add_event_cb(sessionCard, [](lv_event_t*) { ++browseDelta; }, LV_EVENT_SHORT_CLICKED, nullptr);
    lv_obj_add_event_cb(sessionCard, [](lv_event_t*) {
        snprintf(pressedId, sizeof(pressedId), "%s", selectedId);
    }, LV_EVENT_PRESSED, nullptr);
    lv_obj_add_event_cb(sessionCard, [](lv_event_t*) { pressedId[0] = '\0'; }, LV_EVENT_GESTURE, nullptr);
    lv_obj_add_event_cb(sessionCard, openSelected, LV_EVENT_LONG_PRESSED, nullptr);
    cardAccent = lv_obj_create(sessionCard);
    lv_obj_remove_style_all(cardAccent);
    lv_obj_set_clickable(cardAccent, false);
    lv_obj_set_scrollable(cardAccent, false);
    lv_obj_set_size(cardAccent, 3, 56);
    lv_obj_align(cardAccent, LV_ALIGN_LEFT_MID, 8, 0);
    lv_obj_set_style_radius(cardAccent, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_bg_opa(cardAccent, LV_OPA_COVER, 0);
    sessionStatus = centered(sessionCard, 16, 216);
    lv_obj_set_style_text_font(sessionStatus, &lv_font_montserrat_14, 0);
    sessionProject = centered(sessionCard, 38, 206);
    lv_obj_set_style_text_font(sessionProject, &lv_font_montserrat_18, 0);
    sessionModel = centered(sessionCard, 74, 206);
    lv_obj_set_style_text_font(sessionModel, &lv_font_montserrat_12, 0);
    lv_obj_set_style_text_color(sessionModel, lv_color_hex(Muted), 0);
    // One detail line. A wrapping label painted over the title and this line.
    sessionPrompt = centered(sessionCard, 74, 206);
    lv_obj_set_style_text_font(sessionPrompt, &lv_font_montserrat_12, 0);
    lv_obj_add_flag(sessionPrompt, LV_OBJ_FLAG_HIDDEN);
    sessionChoices = sessionPrompt;
    position = centered(root, 265, 212);
    lv_obj_set_style_text_color(position, lv_color_hex(Ink), 0);
    sessionHint = centered(root, 289, 212);
    lv_obj_set_style_text_font(sessionHint, &lv_font_montserrat_12, 0);
    setTextColor(sessionHint, Muted);
    return root;
}

void enterSessionsByWheel(int direction) {
    entryDirection = direction;
}

int updateSessions(bool connected, int wheelDelta) {
    char status[56] = "No sessions";
    char project[40] = "";
    char model[32] = "";
    char question[160] = "";
    char choices[72] = "";
    unsigned working = 0, waiting = 0;
    uint8_t order[10];
    uint8_t ringModes[10];
    int count = 0, selected = 0;
    uint8_t mode = 2;
    const uint32_t now = millis();
    openKind = '\0';
    lockState();
    for (uint8_t priority = 0; priority < 3; ++priority) {
        for (uint8_t i = 0; i < g_state.sessionCount && count < 10; ++i) {
            if (priorityOf(g_state.sessions[i]) != priority) continue;
            if (!strcmp(g_state.sessions[i].id, selectedId)) selected = count;
            if (openPending && !strcmp(g_state.sessions[i].id, openSessionId)) {
                const char* activity = g_state.sessions[i].activity;
                if (!strncmp(activity, "Orca:", 5) && strlen(activity) > 18 && activity[8] == ':' &&
                    !strncmp(activity + 9, openRequest, 8) && activity[17] == ':') {
                    showOpenFeedback(!strcmp(activity + 18, "opened") ? "Opened in Orca" : "Could not open in Orca", now);
                    openPending = false;
                }
            }
            order[count] = i;
            ringModes[count++] = priority;
            working += priority == 1;
            waiting += priority == 0;
        }
    }
    const int visibleCount = connected ? count : 0;
    if (visibleCount) {
        const int last = visibleCount - 1;
        const int base = entryDirection < 0 ? last : entryDirection > 0 ? 0 : selected;
        const int afterTap = std::clamp(base + browseDelta, 0, last);
        selected = std::clamp(afterTap + wheelDelta, 0, last);
        wheelDelta -= selected - afterTap;
        const auto& session = g_state.sessions[order[selected]];
        mode = priorityOf(session);
        snprintf(selectedId, sizeof(selectedId), "%s", session.id);
        const bool orcaCard = !strncmp(session.activity, "Orca:T:", 7) || !strncmp(session.activity, "Orca:W:", 7);
        if (orcaCard) openKind = session.activity[5];
        const bool finished = !strcmp(session.activity, "Finished") || (orcaCard && session.activity[7] == 'F');
        const char* detail = mode == 0 ? "Needs you" : mode == 1 ? "Working" :
                             finished ? "Finished" : "Ready";
        snprintf(status, sizeof(status), "%s / %s", agentLabel(session.agentType), detail);
        snprintf(project, sizeof(project), "%s", session.projectName);
        snprintf(question, sizeof(question), "%s", session.question);
        if (question[0]) {
            size_t used = 0;
            for (uint8_t n = 0; n < session.optionCount && n < 2; ++n) {
                if (!session.options[n].label[0]) continue;
                const int wrote = snprintf(choices + used, sizeof(choices) - used,
                    used ? "   %s" : "%s", session.options[n].label);
                if (wrote < 0 || static_cast<size_t>(wrote) >= sizeof(choices) - used) {
                    choices[used] = '\0';
                    break;
                }
                used += static_cast<size_t>(wrote);
            }
            if (!choices[0]) snprintf(choices, sizeof(choices), "%s", question);
        } else {
            snprintf(model, sizeof(model), "%s", session.modelName);
        }
    }
    unlockState();
    entryDirection = 0;
    static uint8_t lastTickModes[10] = {};
    for (int i = 0; i < 10; ++i) {
        const uint8_t tickMode = connected && i < count ? 1 + ringModes[i] + (i == selected ? 3 : 0) : 0;
        if (tickMode == lastTickModes[i]) continue;
        lv_obj_set_style_arc_color(statusRing[i], lv_color_hex(tickMode ? statusColors[(tickMode - 1) % 3] : 0x263b4d), LV_PART_MAIN);
        lv_obj_set_style_arc_width(statusRing[i], tickMode >= 4 ? 8 : 4, LV_PART_MAIN);
        lv_obj_set_style_arc_opa(statusRing[i], tickMode >= 4 || !tickMode ? LV_OPA_COVER : LV_OPA_60, LV_PART_MAIN);
        lastTickModes[i] = tickMode;
    }
    browseDelta = 0;
    if (openPending && (!connected || now - openStarted >= 11000)) {
        openPending = false;
        showOpenFeedback("No reply from Orca", now);
    }
    char text[52];
    setLabel(connection, !connected ? "OFFLINE" : Net::serialBridgeConnected() ? "USB CONNECTED" :
        Net::workstationBleConnected() ? "BLUETOOTH CONNECTED" : "WI-FI CONNECTED");
    setTextColor(connection, connected ? Teal : Amber);
    snprintf(text, sizeof(text), "%u waiting   %u working", connected ? waiting : 0, connected ? working : 0);
    setLabel(totals, text);
    setLabel(sessionStatus, connected ? status : "Waiting for connection");
    setLabel(sessionProject, project);
    setLabel(sessionModel, model);
    if (model[0]) lv_obj_remove_flag(sessionModel, LV_OBJ_FLAG_HIDDEN);
    else lv_obj_add_flag(sessionModel, LV_OBJ_FLAG_HIDDEN);
    setLabel(sessionPrompt, choices);
    if (choices[0]) lv_obj_remove_flag(sessionPrompt, LV_OBJ_FLAG_HIDDEN);
    else lv_obj_add_flag(sessionPrompt, LV_OBJ_FLAG_HIDDEN);
    setTextColor(sessionPrompt, question[0] && !model[0] ? Amber : Muted);
    if (openPending) snprintf(text, sizeof(text), "Opening in Orca...");
    else if (feedback && now - feedbackAt < 3500) snprintf(text, sizeof(text), "%s", feedback);
    else if (count && connected) snprintf(text, sizeof(text), "%d / %d   %s", selected + 1, count,
        openKind == 'T' ? "Hold to open" : openKind == 'W' ? "Hold for worktree" : "Turn or tap");
    else text[0] = '\0';
    setLabel(position, text);
    setLabel(sessionHint, "Keep turning to change pages");
    static uint8_t lastMode = 255;
    if (mode != lastMode) {
        const auto accent = lv_color_hex(statusColors[mode]);
        lv_obj_set_style_text_color(sessionStatus, accent, 0);
        lv_obj_set_style_border_color(sessionCard, accent, 0);
        lv_obj_set_style_bg_color(cardAccent, accent, 0);
        lastMode = mode;
    }
    return wheelDelta;
}

lv_obj_t* createTimer() {
    auto* root = screen("Focus timer", Violet, Timer);
    timerArc = lv_arc_create(root);
    lv_obj_remove_style_all(timerArc);
    lv_obj_set_clickable(timerArc, false);
    lv_obj_set_size(timerArc, 170, 170);
    lv_obj_align(timerArc, LV_ALIGN_TOP_MID, 0, 75);
    lv_arc_set_rotation(timerArc, 141);
    lv_arc_set_bg_angles(timerArc, 0, 258);
    lv_arc_set_range(timerArc, 0, 1500);
    lv_obj_set_style_arc_width(timerArc, 6, LV_PART_MAIN);
    lv_obj_set_style_arc_width(timerArc, 6, LV_PART_INDICATOR);
    lv_obj_set_style_arc_rounded(timerArc, true, LV_PART_INDICATOR);
    lv_obj_set_style_arc_color(timerArc, lv_color_hex(0x3d4160), LV_PART_MAIN);
    lv_obj_set_style_arc_color(timerArc, lv_color_hex(Violet), LV_PART_INDICATOR);
    clockLabel = centered(root, 120, 180);
    lv_obj_set_style_text_font(clockLabel, &lv_font_montserrat_40, 0);
    timerNote = centered(root, 169, 150);
    setTextColor(timerNote, Muted);
    startLabel = button(root, -46, 49, 82, "Start", toggleTimer);
    button(root, 46, 49, 82, "Reset", resetTimer);
    button(root, 0, 94, 126, "5 / 25 min", changeLength);
    return root;
}

lv_obj_t* createResources() {
    auto* root = screen("PC resources", Sky, Resources);
    for (int i = 0; i < 3; ++i) {
        auto* box = panel(root, 218, 54, 83 + 62 * i);
        resourceLabels[i] = lv_label_create(box);
        lv_label_set_text_static(resourceLabels[i], resourceNames[i]);
        lv_obj_align(resourceLabels[i], LV_ALIGN_TOP_LEFT, 15, 9);
        resourceValues[i] = lv_label_create(box);
        lv_obj_set_style_text_font(resourceValues[i], &lv_font_montserrat_18, 0);
        lv_obj_align(resourceValues[i], LV_ALIGN_TOP_RIGHT, -15, 7);
        auto* bar = lv_bar_create(box);
        resourceBars[i] = bar;
        lv_obj_set_size(bar, 188, 5);
        lv_obj_align(bar, LV_ALIGN_BOTTOM_MID, 0, -8);
        lv_obj_set_style_bg_color(bar, lv_color_hex(0x3b4967), LV_PART_MAIN);
        lv_obj_set_style_bg_color(bar, lv_color_hex(resourceColors[i]), LV_PART_INDICATOR);
        lv_obj_set_style_anim_duration(bar, 150, LV_PART_MAIN);
    }
    resourceNote = footer(root);
    return root;
}

void updateResources(bool connected) {
    const auto data = recentTelemetry(connected);
    const int values[] = {data.cpu, data.memory, data.disk};
    static int previous[] = {-2, -2, -2};
    char text[48];
    for (int i = 0; i < 3; ++i) {
        const int value = data.sampledAt ? values[i] : -1;
        if (value == previous[i]) continue;
        if (value >= 0 && value <= 100) snprintf(text, sizeof(text), "%d%%", value);
        else snprintf(text, sizeof(text), "--");
        setLabel(resourceValues[i], text);
        lv_bar_set_value(resourceBars[i], constrain(value, 0, 100), value < 0 ? LV_ANIM_OFF : LV_ANIM_ON);
        setTextColor(resourceValues[i], value >= 85 ? Amber : resourceColors[i]);
        previous[i] = value;
    }
    if (data.sampledAt && data.freeGiB >= 0) snprintf(text, sizeof(text), "%d GiB free on system drive", data.freeGiB);
    else snprintf(text, sizeof(text), "%s", data.sampledAt ? "Disk data unavailable" : "Waiting for Windows data");
    setLabel(resourceNote, text);
}

lv_obj_t* createWeather() {
    auto* root = screen("Weather", Amber, Weather);
    weatherCity = centered(root, 77, 198);
    setTextColor(weatherCity, Amber);
    auto* box = panel(root, 222, 149, 104);
    auto* divider = shape(box, 142, 1, 0x465674);
    lv_obj_align(divider, LV_ALIGN_TOP_MID, 0, 102);
    weatherTemp = centered(box, 14, 194);
    lv_obj_set_style_text_font(weatherTemp, &lv_font_montserrat_40, 0);
    weatherDescription = centered(box, 72, 190);
    weatherRange = centered(box, 116, 204);
    setTextColor(weatherRange, Muted);
    weatherNote = footer(root);
    return root;
}

void updateWeather(bool connected) {
    const auto data = recentTelemetry(connected);
    const bool valid = hasForecast(data);
    setLabel(weatherCity, data.city[0] ? data.city : "Local forecast");
    char temp[27] = "--";
    char range[44] = "";
    char rain[40] = "";
    if (valid) {
        snprintf(temp, sizeof(temp), "%d\xc2\xb0" "F", data.temperature);
        snprintf(range, sizeof(range), "High %d\xc2\xb0   Low %d\xc2\xb0", data.high, data.low);
        snprintf(rain, sizeof(rain), "%d%% precip today%s", data.rain, data.weatherAge >= 20 ? " (cached)" : "");
    }
    setLabel(weatherTemp, temp);
    setTextColor(weatherTemp, valid && data.temperature >= 60 ? 0xffbd82 : 0x72cdff);
    setLabel(weatherDescription, valid ? weatherCondition(data.conditions) : (data.city[0] ? "Forecast unavailable" : "Set a city on the PC"));
    setLabel(weatherRange, range);
    setLabel(weatherNote, valid ? rain : !connected ? "Waiting for Windows data" : "Open-Meteo");
}

lv_obj_t* createPorts() {
    auto* root = screen("Dev ports", Teal, Ports);
    auto* box = panel(root, 222, 170, 88);
    for (int i = 0; i < 4; ++i) {
        auto* port = lv_label_create(box);
        lv_label_set_text_static(port, portNumbers[i]);
        lv_obj_set_style_text_font(port, &lv_font_montserrat_18, 0);
        lv_obj_align(port, LV_ALIGN_TOP_LEFT, 36, 15 + 40 * i);
        auto* light = shape(box, 8, 8, Muted);
        portLights[i] = light;
        lv_obj_align(light, LV_ALIGN_TOP_LEFT, 17, 22 + 40 * i);
        portStates[i] = lv_label_create(box);
        lv_obj_align(portStates[i], LV_ALIGN_TOP_RIGHT, -18, 17 + 40 * i);
        if (i < 3) {
            auto* divider = shape(box, 190, 1, 0x384765);
            lv_obj_align(divider, LV_ALIGN_TOP_MID, 0, 44 + 40 * i);
        }
    }
    portsNote = footer(root);
    return root;
}

void updatePorts(bool connected) {
    const auto data = recentTelemetry(connected);
    for (int i = 0; i < 4; ++i) {
        const bool listening = data.sampledAt && (data.ports & (1 << i));
        const auto color = listening ? 0x8dddbd : 0x9eafc4;
        const auto lightColor = lv_color_hex(color);
        if (!lv_color_eq(lv_obj_get_style_bg_color(portLights[i], LV_PART_MAIN), lightColor))
            lv_obj_set_style_bg_color(portLights[i], lightColor, 0);
        setTextColor(portStates[i], color);
        setLabel(portStates[i], data.sampledAt ? (listening ? "Listening" : "Closed") : "--");
    }
    setLabel(portsNote, data.sampledAt ? "TCP on this Windows PC" : "Waiting for Windows data");
}

void onUsageTap(lv_event_t* event) {
    const int index = static_cast<int>(reinterpret_cast<intptr_t>(lv_event_get_user_data(event)));
    lockState();
    const auto board = g_usage;
    unlockState();
    if (index < 0 || index >= board.count) return;
    const auto& line = board.lines[index];
    char key[40];
    snprintf(key, sizeof(key), "%s|%s", line.provider, line.account);
    if (usageAlarm.armed && !strcmp(usageAlarm.key, key)) {
        usageAlarm = {};
        return;
    }
    if (!line.resetSec) {
        usageHintAt = millis();
        return;
    }
    usageAlarm = {};
    usageAlarm.armed = true;
    snprintf(usageAlarm.key, sizeof(usageAlarm.key), "%s", key);
    usageAlarm.dueAt = millis() + line.resetSec * 1000u;
    usageAlarm.syncedAt = board.receivedAt;
}

lv_obj_t* createUsage() {
    auto* root = screen("Model usage", Violet, Usage);
    auto* box = panel(root, 230, 176, 78);
    for (int i = 0; i < 5; ++i) {
        usageRows[i] = lv_obj_create(box);
        lv_obj_remove_style_all(usageRows[i]);
        lv_obj_set_size(usageRows[i], 230, 32);
        lv_obj_align(usageRows[i], LV_ALIGN_TOP_MID, 0, 2 + 33 * i);
        lv_obj_add_flag(usageRows[i], LV_OBJ_FLAG_CLICKABLE);
        lv_obj_add_event_cb(usageRows[i], onUsageTap, LV_EVENT_CLICKED, reinterpret_cast<void*>(static_cast<intptr_t>(i)));
        usageName[i] = lv_label_create(usageRows[i]);
        lv_obj_set_width(usageName[i], 118);
        lv_label_set_long_mode(usageName[i], LV_LABEL_LONG_DOT);
        lv_obj_set_style_text_font(usageName[i], &lv_font_montserrat_14, 0);
        lv_obj_align(usageName[i], LV_ALIGN_LEFT_MID, 12, 0);
        usageValue[i] = lv_label_create(usageRows[i]);
        lv_obj_set_width(usageValue[i], 92);
        lv_label_set_long_mode(usageValue[i], LV_LABEL_LONG_DOT);
        lv_obj_set_style_text_font(usageValue[i], &lv_font_montserrat_12, 0);
        lv_obj_set_style_text_align(usageValue[i], LV_TEXT_ALIGN_RIGHT, 0);
        lv_obj_align(usageValue[i], LV_ALIGN_RIGHT_MID, -8, 0);
    }
    usageNote = footer(root);
    return root;
}

void updateUsage(bool connected) {
    const uint32_t now = millis();
    syncUsageAlarm(now);
    lockState();
    const auto board = g_usage;
    unlockState();
    const bool fresh = connected && board.receivedAt && now - board.receivedAt <= 180000;
    char name[48];
    char value[28];
    for (int i = 0; i < 5; ++i) {
        name[0] = value[0] = '\0';
        int color = Muted;
        bool marked = false;
        if (fresh && i < board.count) {
            const auto& line = board.lines[i];
            char key[40];
            snprintf(key, sizeof(key), "%s|%s", line.provider, line.account);
            marked = usageAlarm.armed && !strcmp(usageAlarm.key, key);
            snprintf(name, sizeof(name), "%s%s %s", marked ? LV_SYMBOL_BELL " " : "", line.provider, line.account);
            value[0] = '\0';
            if (line.session >= 0) snprintf(value, sizeof(value), "%s %d%%", line.sessionName[0] ? line.sessionName : "now", line.session);
            if (line.span >= 0) {
                char span[16];
                snprintf(span, sizeof(span), "%s%s %d%%", value[0] ? "  " : "", line.spanName[0] ? line.spanName : "span", line.span);
                strncat(value, span, sizeof(value) - strlen(value) - 1);
            }
            if (!value[0]) snprintf(value, sizeof(value), "no %%");
            const int hottest = line.span >= line.session ? line.span : line.session;
            color = usageAlarm.ringing && marked ? Rose : marked || hottest >= 85 ? Amber : Teal;
        }
        const lv_opa_t shade = marked ? LV_OPA_20 : LV_OPA_TRANSP;
        if (lv_obj_get_style_bg_opa(usageRows[i], LV_PART_MAIN) != shade) {
            lv_obj_set_style_bg_opa(usageRows[i], shade, 0);
            lv_obj_set_style_bg_color(usageRows[i], lv_color_hex(Amber), 0);
            lv_obj_set_style_radius(usageRows[i], 10, 0);
        }
        setLabel(usageName[i], name);
        setLabel(usageValue[i], value);
        setTextColor(usageName[i], marked ? Amber : Ink);
        setTextColor(usageValue[i], color);
    }
    char note[64];
    const char* text = !connected ? "Waiting for Windows data" : "No provider usage yet";
    if (fresh) {
        if (usageAlarm.ringing) text = "Limit reset. Tap the row to clear";
        else if (usageAlarm.armed) {
            const uint32_t left = static_cast<int32_t>(usageAlarm.dueAt - now) > 0 ? usageAlarm.dueAt - now : 0;
            char remain[16];
            formatRemain(remain, sizeof(remain), left);
            snprintf(note, sizeof(note), "%s left. Tap row to cancel", remain);
            text = note;
        } else if (usageHintAt && now - usageHintAt < 3000) text = "No reset time on that row";
        else text = "Tap a row to alarm its reset";
    }
    setLabel(usageNote, text);
}

void updateTimer(uint32_t now) {
    const uint32_t elapsed = running ? now - startMs : 0;
    if (running && elapsed >= remaining) { running = false; remaining = 0; }
    const uint32_t seconds = remaining > elapsed ? (remaining - elapsed + 999) / 1000 : 0;
    const int progress = seconds * 1500 / (timerLength / 1000);
    if (lv_arc_get_value(timerArc) != progress) lv_arc_set_value(timerArc, progress);
    char time[16];
    snprintf(time, sizeof(time), "%02lu:%02lu", (unsigned long)(seconds / 60), (unsigned long)(seconds % 60));
    if (strcmp(lv_label_get_text(clockLabel), time)) lv_label_set_text(clockLabel, time);
    const char* note = !remaining ? "Time is up" : running ? "Focusing" : seconds == timerLength / 1000 ? "Ready to focus" : "Paused";
    setTextColor(timerNote, !remaining ? Teal : Muted);
    const char* action = running ? "Pause" : "Start";
    if (strcmp(lv_label_get_text(timerNote), note)) lv_label_set_text_static(timerNote, note);
    if (strcmp(lv_label_get_text(startLabel), action)) lv_label_set_text_static(startLabel, action);
}
}
#endif
