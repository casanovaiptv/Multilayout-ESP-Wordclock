#include "MatterClock.h"

#ifdef TIMEGRID_MATTER
#include <ArduinoJson.h>
#include <Matter.h>
#include <Preferences.h>
#include <WiFi.h>
#include <algorithm>
#include <app/server/Server.h>
#include <atomic>
#include <esp_random.h>
#include <freertos/queue.h>
#include <platform/PlatformManager.h>
#include <qrcode.h>
#include <setup_payload/OnboardingCodesUtil.h>
#include <setup_payload/SetupPayload.h>

namespace matterClock {
namespace {

MatterColorLight light;
MatterOnOffLight ringLight;
StaticQueue_t queueStorage;
uint8_t queueBuffer[sizeof(LightState)];
QueueHandle_t incoming;
StaticQueue_t ringQueueStorage;
uint8_t ringQueueBuffer[sizeof(bool)];
QueueHandle_t incomingRing;
bool publishing = false; // Accessed only while the CHIP stack is locked.
bool attempted = false;
bool startFailed = false;
bool resetPending = false;
uint32_t resetStarted;
std::atomic<bool> ready{false};

constexpr int PairingQrMaxVersion = 4;
constexpr int PairingQrMaxSize = 17 + 4 * PairingQrMaxVersion;
char pairingQrModules[PairingQrMaxSize * PairingQrMaxSize + 1];

void capturePairingQr(esp_qrcode_handle_t qr) {
    const int size = esp_qrcode_get_size(qr);
    if (size < 21 || size > PairingQrMaxSize)
        return;
    for (int y = 0; y < size; ++y) {
        for (int x = 0; x < size; ++x) {
            pairingQrModules[y * size + x] =
                esp_qrcode_get_module(qr, x, y) ? '1' : '0';
        }
    }
    pairingQrModules[size * size] = '\0';
}

// Called from the clock's WebSocket handler with the Matter stack locked.
void addPairingQr(JsonDocument &message) {
    char payloadBuffer[128];
    chip::MutableCharSpan payload(payloadBuffer, sizeof(payloadBuffer));
    const chip::RendezvousInformationFlags flags(
        chip::RendezvousInformationFlag::kOnNetwork);
    if (GetQRCode(payload, flags) != CHIP_NO_ERROR)
        return;

    esp_qrcode_config_t config{capturePairingQr, PairingQrMaxVersion,
                               ESP_QRCODE_ECC_MED};
    pairingQrModules[0] = '\0';
    if (esp_qrcode_generate(&config, payloadBuffer) == ESP_OK &&
        pairingQrModules[0]) {
        message["qr"] = static_cast<const char *>(pairingQrModules);
    }
}

class StackLock {
public:
    StackLock() { chip::DeviceLayer::PlatformMgr().LockChipStack(); }
    ~StackLock() { chip::DeviceLayer::PlatformMgr().UnlockChipStack(); }
};

bool configurePairingCode() {
    Preferences storage;
    if (!storage.begin("timegrid-matter")) {
        return false;
    }

    uint32_t passcode = storage.getUInt("passcode");
    if (passcode && Matter.setSetupPasscode(passcode)) {
        return true;
    }

    do {
        passcode = 10000000 + esp_random() % 90000000;
    } while (!Matter.setSetupPasscode(passcode));
    return storage.putUInt("passcode", passcode) == sizeof(passcode);
}

const char *clearPairings() {
    if (resetPending)
        return "resetting";
    if (!ready.load())
        return "resetFailed";

    StackLock lock;
    auto &server = chip::Server::GetInstance();
    if (!server.GetFailSafeContext().IsFailSafeFullyDisarmed())
        return "resetBusy";

    Preferences storage;
    if (!storage.begin("timegrid-matter"))
        return "resetFailed";
    const uint32_t previous = storage.getUInt("passcode");
    uint32_t passcode;
    do {
        passcode = 10000000 + esp_random() % 90000000;
    } while (passcode == previous ||
             !chip::SetupPayload::IsValidSetupPIN(passcode));

    if (storage.putUInt("passcode", passcode) != sizeof(passcode))
        return "resetFailed";

    server.GetCommissioningWindowManager().CloseCommissioningWindow();
    auto &fabrics = server.GetFabricTable();
    fabrics.DeleteAllFabrics();
    if (fabrics.FabricCount() != 0) {
        if (storage.putUInt("passcode", previous) != sizeof(previous))
            Serial.println(
                "Time Grid: could not restore Matter setup passcode");
        return "resetFailed";
    }

    resetStarted = millis();
    resetPending = true;
    return "resetting";
}

} // namespace

void begin(LightState state, bool ringOn) {
    if (attempted || WiFi.status() != WL_CONNECTED) {
        return;
    }
    attempted = true;
    // The existing Wi-Fi setup supplies the credentials. Pair over the LAN.
    WiFi.STA.enableIPv6();
    if (!Matter.selectNetwork(MATTER_NETWORK_WIFI, true) ||
        !configurePairingCode() ||
        !Matter.setSetupDiscriminator(ESP.getEfuseMac() & 0x0fff) ||
        !Matter.setProductName("Time Grid") ||
        !Matter.setDeviceName("Time Grid") ||
        !light.begin(state.on,
                     {state.hue, state.saturation, state.brightness})) {
        startFailed = true;
        Serial.println("Time Grid: Matter initialization failed");
        return;
    }

    incoming = xQueueCreateStatic(1, sizeof(state), queueBuffer, &queueStorage);
    light.onChange([](bool on, espHsvColor_t color) {
        if (!publishing) {
            const LightState update{on,
                                    uint8_t(std::min<uint16_t>(color.h, 254)),
                                    color.s, color.v};
            xQueueOverwrite(incoming, &update);
        }
        return true;
    });
    if (ringLight.begin(ringOn)) {
        incomingRing = xQueueCreateStatic(1, sizeof(bool), ringQueueBuffer,
                                          &ringQueueStorage);
        ringLight.onChangeOnOff([](bool on) {
            if (!publishing)
                xQueueOverwrite(incomingRing, &on);
            return true;
        });
    } else {
        Serial.println("Time Grid: Matter seconds ring initialization failed");
    }
    Matter.onEvent(
        [](matterEvent_t event, const chip::DeviceLayer::ChipDeviceEvent *) {
            if (event == MATTER_SERVER_READY) {
                ready.store(true);
            }
        });
    Matter.begin();
    startFailed = !Matter.isStackStarted();
}

bool receive(LightState &state) {
    return incoming && xQueueReceive(incoming, &state, 0) == pdTRUE;
}

bool publish(LightState state) {
    if (!ready.load()) {
        return false;
    }
    StackLock lock;
    publishing = true;
    light.setOnOff(state.on);
    light.setColorHSV({state.hue, state.saturation, state.brightness});
    publishing = false;
    return true;
}

bool receiveRing(bool &on) {
    return incomingRing && xQueueReceive(incomingRing, &on, 0) == pdTRUE;
}

bool publishRing(bool on) {
    if (!incomingRing || !ready.load())
        return false;
    StackLock lock;
    publishing = true;
    bool updated = ringLight.setOnOff(on);
    publishing = false;
    return updated;
}

String resetPairings() {
    StaticJsonDocument<96> message;
    message["command"] = "matter";
    message["status"] = clearPairings();
    String json;
    serializeJson(message, json);
    return json;
}

void restartAfterReset() {
    if (resetPending && millis() - resetStarted >= 750)
        ESP.restart();
}

String statusMessage(bool pair) {
    StaticJsonDocument<256> message;
    message["command"] = "matter";
    if (resetPending) {
        message["status"] = "resetting";
    } else if (WiFi.status() != WL_CONNECTED) {
        message["status"] = "offline";
    } else if (startFailed) {
        message["status"] = "failed";
    } else if (!ready.load()) {
        message["status"] = "waiting";
    } else {
        StackLock lock;
        if (Matter.isDeviceCommissioned()) {
            message["status"] = "paired";
        } else if (pair) {
            auto &window =
                chip::Server::GetInstance().GetCommissioningWindowManager();
            auto result = CHIP_NO_ERROR;
            if (!window.IsCommissioningWindowOpen()) {
                result = window.OpenBasicCommissioningWindow(
                    chip::System::Clock::Seconds32(180),
                    chip::CommissioningWindowAdvertisement::kDnssdOnly);
            }
            const String code = Matter.getManualPairingCode();
            if (result == CHIP_NO_ERROR && code.length()) {
                message["status"] = "pairing";
                message["code"] = code;
                addPairingQr(message);
            } else {
                message["status"] = "unavailable";
            }
        } else {
            message["status"] = "ready";
        }
    }
    String json;
    serializeJson(message, json);
    return json;
}

} // namespace matterClock
#endif
