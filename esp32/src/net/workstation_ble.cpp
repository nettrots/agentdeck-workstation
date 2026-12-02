#if defined(BOARD_JC3636K518)
#include "workstation_ble.h"

#include <Arduino.h>
#include <BLEDevice.h>
#include <BLESecurity.h>
#include <Preferences.h>
#include <esp_random.h>
#include <esp_heap_caps.h>
#include <esp_system.h>
#include <atomic>
#include <freertos/stream_buffer.h>
#include <host/ble_store.h>
#include <host/ble_hs.h>
#include <host/ble_hs_mbuf.h>

#include "protocol.h"
#include "serial_client.h"

namespace Net {
namespace {
constexpr char Service[] = "7c4ae420-4951-4de7-b03f-8f8c710505e0";
constexpr char Receive[] = "7c4ae421-4951-4de7-b03f-8f8c710505e0";
constexpr char Transmit[] = "7c4ae422-4951-4de7-b03f-8f8c710505e0";
constexpr uint16_t NoConnection = 0xffff;
constexpr uint32_t PairDuration = 120000;
constexpr uint32_t LinkTimeout = 25000;
constexpr size_t FrameCapacity = 4096;

BLEServer* server;
BLECharacteristic* tx;
StreamBufferHandle_t inbox;
StaticStreamBuffer_t inboxControl;
std::atomic<uint16_t> connection{NoConnection};
std::atomic<uint32_t> lastFrame{0};
enum class RadioRequest { None, Toggle, Forget, Enable, Disable };
std::atomic<RadioRequest> requested{RadioRequest::None};
std::atomic<bool> enabled{false};
std::atomic<bool> available{true};
std::atomic<bool> authenticated{false};
std::atomic<bool> advertiseAgain{false};
std::atomic<bool> resetInput{false};
std::atomic<int32_t> visiblePin{-1};
uint32_t pairingStarted;
char* frame;
uint8_t* inboxStorage;
size_t used;
bool dropUntilEnd;
std::atomic<bool> knownPeer{false};
ble_addr_t peer{};

bool rememberEnabled(bool value) {
    Preferences store;
    return store.begin("deskble", false) && store.putBool("enabled", value) != 0;
}

class ServerCallbacks final : public BLEServerCallbacks {
    void onConnect(BLEServer* item, ble_gap_conn_desc* detail) override {
        uint16_t none = NoConnection;
        if (!enabled || !connection.compare_exchange_strong(none, detail->conn_handle)) {
            item->disconnect(detail->conn_handle);
        }
    }
    void onDisconnect(BLEServer*, ble_gap_conn_desc* detail) override {
        uint16_t handle = detail->conn_handle;
        if (!connection.compare_exchange_strong(handle, NoConnection)) return;
        authenticated = false;
        lastFrame = 0;
        resetInput = true;
        advertiseAgain = true;
    }
};

class SecurityCallbacks final : public BLESecurityCallbacks {
    bool onSecurityRequest() override { return enabled && (knownPeer || visiblePin >= 0); }
    bool onConfirmPIN(uint32_t) override { return false; }
    uint32_t onPassKeyRequest() override { return 0xffffffff; }
    void onPassKeyNotify(uint32_t pin) override {
        if (visiblePin >= 0) visiblePin = pin;
    }

    void onAuthenticationComplete(ble_gap_conn_desc* detail) override {
        if (detail->conn_handle != connection) return;
        const auto& identity = detail->peer_id_addr;
        const bool known = knownPeer ? identity.type == peer.type && !memcmp(identity.val, peer.val, sizeof(peer.val))
                                     : visiblePin >= 0;
        authenticated = enabled && known && detail->sec_state.encrypted && detail->sec_state.authenticated && detail->sec_state.bonded;
        if (!authenticated) {
            server->disconnect(detail->conn_handle);
            return;
        }
        if (!knownPeer) { peer = identity; knownPeer = true; }
        visiblePin = -1;
    }
};

class ReceiveCallbacks final : public BLECharacteristicCallbacks {
    void onWrite(BLECharacteristic* channel, ble_gap_conn_desc* detail) override {
        if (!authenticated || detail->conn_handle != connection || !detail->sec_state.authenticated ||
            !detail->sec_state.encrypted) return;
        const auto length = channel->getLength();
        if (xStreamBufferSend(inbox, channel->getData(), length, 0) != length) {
            resetInput = true;
            server->disconnect(detail->conn_handle);
        }
    }
};

bool initialize() {
    if (server) return true;
    frame = static_cast<char*>(heap_caps_malloc(FrameCapacity, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT));
    inboxStorage = static_cast<uint8_t*>(heap_caps_malloc(FrameCapacity + 1, MALLOC_CAP_SPIRAM | MALLOC_CAP_8BIT));
    if (frame && inboxStorage) inbox = xStreamBufferCreateStatic(FrameCapacity + 1, 1, inboxStorage, &inboxControl);
    if (!inbox) {
        free(frame);
        free(inboxStorage);
        Serial.println("[Desk Bluetooth] Could not allocate the receive buffer");
        return false;
    }
    if (!BLEDevice::init("Vince Knob")) {
        vStreamBufferDelete(inbox);
        inbox = nullptr;
        free(frame);
        free(inboxStorage);
        Serial.println("[Desk Bluetooth] Controller initialization failed");
        return false;
    }
    BLEDevice::setMTU(247);
    BLESecurity::setCapability(ESP_IO_CAP_OUT);
    BLESecurity::setAuthenticationMode(true, true, true);
    BLEDevice::setSecurityCallbacks(new SecurityCallbacks());
    server = BLEDevice::createServer();
    if (!server) {
        vStreamBufferDelete(inbox);
        inbox = nullptr;
        free(frame);
        free(inboxStorage);
        Serial.println("[Desk Bluetooth] GATT server initialization failed");
        return false;
    }
    server->setCallbacks(new ServerCallbacks());
    server->advertiseOnDisconnect(false);
    auto* service = server->createService(Service);
    auto* rx = service->createCharacteristic(Receive, BLECharacteristic::PROPERTY_WRITE |
        BLECharacteristic::PROPERTY_WRITE_ENC | BLECharacteristic::PROPERTY_WRITE_AUTHEN);
    rx->setCallbacks(new ReceiveCallbacks());
    tx = service->createCharacteristic(Transmit, BLECharacteristic::PROPERTY_NOTIFY);
    service->start();
    auto* advertising = BLEDevice::getAdvertising();
    advertising->addServiceUUID(Service);
    advertising->setScanResponse(true);
    return true;
}

void stop() {
    if (rememberEnabled(false)) ESP.restart();
}

void start() {
    if (!available) return;
    int count = 0;
    ble_addr_t addresses[8];
    if (ble_store_util_bonded_peers(addresses, &count, 8) != 0 || count > 1) return;
    if (count == 1) peer = addresses[0];
    knownPeer = count == 1;
    const auto pin = 100000 + esp_random() % 900000;
    BLESecurity::setPassKey(true, pin);
    if (!knownPeer) {
        pairingStarted = millis();
        visiblePin = pin;
    }
    BLEDevice::startAdvertising();
}

void handleFrame() {
    frame[used] = '\0';
    constexpr char rosterPrefix[] = "{\"type\":\"sessions_list\",";
    if (!strncmp(frame, rosterPrefix, sizeof(rosterPrefix) - 1)) {
        lastFrame = millis();
        if (!serialBridgeConnected()) Protocol::parseMessage(frame, used);
    } else if (!strcmp(frame, "{\"type\":\"keepalive\"}")) {
        lastFrame = millis();
        const int mtu = server->getPeerMTU(connection);
        char reply[48];
        snprintf(reply, sizeof(reply), "{\"type\":\"ble_ready\",\"chunk\":%d}", constrain(mtu - 3, 20, 240));
        workstationBleSend(reply);
    }
}
}

void workstationBleInitialize() {
    Preferences store;
    if (!store.begin("deskble", true)) return;
    const bool selected = store.getBool("enabled", false);
    store.end();
    if (!selected) return;
    if (esp_reset_reason() == ESP_RST_PANIC) {
        rememberEnabled(false);
        available = false;
        return;
    }
    available = initialize();
    enabled = available.load();
    if (available) Serial.println("[Desk Bluetooth] Controller and GATT server ready");
    else rememberEnabled(false);
}

bool workstationBleAvailable() { return available; }

void workstationBlePoll() {
    static bool started;
    if (enabled && !started) { start(); started = true; }
    const auto command = requested.exchange(RadioRequest::None);
    if (command == RadioRequest::Forget && enabled) {
        ble_addr_t addresses[8];
        int count = 0;
        if (ble_store_util_bonded_peers(addresses, &count, 8) == 0) {
            for (int i = 0; i < count; ++i) ble_store_util_delete_peer(&addresses[i]);
        }
        knownPeer = false;
        stop();
    } else if ((command == RadioRequest::Toggle || command == RadioRequest::Disable) && enabled) {
        stop();
    } else if ((command == RadioRequest::Toggle || command == RadioRequest::Enable) && !enabled) {
        if (rememberEnabled(true)) ESP.restart();
    }
    if (!server) return;
    if (resetInput.exchange(false)) {
        used = 0;
        dropUntilEnd = false;
        xStreamBufferReset(inbox);
    }
    if (visiblePin >= 0 && millis() - pairingStarted >= PairDuration) stop();
    if (advertiseAgain.exchange(false) && enabled && connection == NoConnection) BLEDevice::startAdvertising();
    if (!authenticated) return;
    uint8_t bytes[256];
    size_t count;
    while ((count = xStreamBufferReceive(inbox, bytes, sizeof(bytes), 0)) != 0) {
        for (size_t i = 0; i < count; ++i) {
            if (bytes[i] == '\n') {
                if (!dropUntilEnd && used && authenticated) handleFrame();
                used = 0;
                dropUntilEnd = false;
            } else if (!dropUntilEnd) {
                if (used < FrameCapacity - 1) frame[used++] = bytes[i];
                else dropUntilEnd = true;
            }
        }
    }
}

void workstationBleToggle() { requested = RadioRequest::Toggle; }
void workstationBleSelect(bool selected) {
    if (selected != enabled) requested = selected ? RadioRequest::Enable : RadioRequest::Disable;
}
void workstationBleForget() { requested = RadioRequest::Forget; }
bool workstationBleEnabled() { return enabled; }
int32_t workstationBlePin() { return visiblePin; }
bool workstationBleConnected() {
    const auto seen = lastFrame.load();
    return authenticated && connection != NoConnection && seen && millis() - seen < LinkTimeout;
}

void workstationBleSend(const char* json) {
    if (!workstationBleConnected()) return;
    const auto length = strlen(json);
    const auto handle = connection.load();
    for (size_t offset = 0; offset <= length && connection == handle && authenticated;) {
        uint8_t packet[20];
        size_t n = min(static_cast<size_t>(20), length - offset);
        memcpy(packet, json + offset, n);
        offset += n;
        if (offset == length && n < sizeof(packet)) { packet[n++] = '\n'; ++offset; }
        auto* payload = ble_hs_mbuf_from_flat(packet, n);
        if (!payload || ble_gatts_notify_custom(handle, tx->getHandle(), payload) != 0) break;
    }
}
}
#endif
