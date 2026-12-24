#include <cassert>
#include <cstdio>
#include <cstring>
#include <vector>

struct HsbColor {
    float H = 0;
    float S = 0;
    float B = 0;
};

#define ESP32
#define CONFIG_IDF_TARGET_ESP32
#include "WordClockState.h"

#include "ClockTypeForTests.h"
#include "EEPROMAnything.h"
#include "Frame.h"
#include "LedGeometry.h"
#include "LedPower.h"

struct RgbColor {
    uint8_t R, G, B;
    explicit RgbColor(uint8_t value) : R(value), G(value), B(value) {}
    RgbColor(uint8_t r, uint8_t g, uint8_t b) : R(r), G(g), B(b) {}
};

struct RgbwColor {
    uint8_t R, G, B, W;
};

#include "LivePreviewFrame.h"

uint32_t clockMs = 0;
bool pressed = false;
bool reconnect = true;
int wifiStatus = 0;
bool stationAvailable = true;
bool wpsAvailable = true;
bool connecting = false;
bool saved = false;
const int WL_CONNECTED = 3;

uint32_t millis() { return clockMs; }
int digitalRead(uint8_t) { return pressed ? LOW : 1; }
void pinMode(uint8_t, int) {}

#include <esp_wifi.h>
#include <esp_wps.h>

using WpsCallback = void (*)(arduino_event_id_t);
WpsCallback wpsCallback = nullptr;

struct FakeWiFi {
    void onEvent(WpsCallback callback) { wpsCallback = callback; }
    bool enableSTA(bool) { return stationAvailable; }
    bool getAutoReconnect() { return reconnect; }
    void setAutoReconnect(bool enabled) { reconnect = enabled; }
    int status() { return wifiStatus; }
} WiFi;

struct FakeWiFiManager {
    bool active = false;
    bool getConfigPortalActive() { return active; }
    void stopConfigPortal() { active = false; }
} wifiManager;

#include "WpsButton.h"

wifi_config_t station{{{'o', 'l', 'd'}}};
wifi_config_t stored = station;
wifi_storage_t storage = WIFI_STORAGE_FLASH;
esp_err_t esp_wifi_get_config(int, wifi_config_t *value) {
    *value = station;
    return ESP_OK;
}
esp_err_t esp_wifi_set_config(int, wifi_config_t *value) {
    station = *value;
    if (storage == WIFI_STORAGE_FLASH) {
        stored = *value;
        saved = true;
    }
    return ESP_OK;
}
esp_err_t esp_wifi_set_storage(wifi_storage_t value) {
    storage = value;
    return ESP_OK;
}
esp_err_t esp_wifi_disconnect() {
    wifiStatus = 0;
    connecting = false;
    return ESP_OK;
}
esp_err_t esp_wifi_connect() {
    connecting = true;
    return ESP_OK;
}
esp_err_t esp_wifi_wps_enable(esp_wps_config_t *) {
    return wpsAvailable ? ESP_OK : -1;
}
esp_err_t esp_wifi_wps_disable() { return ESP_OK; }
esp_err_t esp_wifi_wps_start(int) { return ESP_OK; }

void testMigration() {
    const auto factory = hardwareSettings::factoryDefaults();
    assert(factory.storedValid());
    assert(factory.has(hardwareSettings::RingEnabled));
    assert(factory.has(hardwareSettings::PowerEnabled));
    assert(factory.has(hardwareSettings::WpsEnabled));
    assert(factory.wpsPin == 21);
    assert(factory.supplyMa == 2000 && factory.reserveMa == 300);
    for (uint8_t layout : {13, 18, 11}) {
        Preferences::eraseForTest();
        memset(EEPROM.bytes, 0xFF, sizeof(EEPROM.bytes));
        G = {};
        G.sernr = 440;
        G.clockTypeDef = layout;
        G.buildTypeDef = BuildTypeDef::DoubleRes;
        G.secondVariant = SecondVariant::FrameSectorToggle;
        G.minuteVariant = MinuteVariant::LED4x;
        G.mqtt.port = 1883;
        strcpy(G.mqtt.topic, "legacy/wordclock");
        strcpy(G.timezone, "CET-1CEST,M3.5.0,M10.5.0/3");
        eeprom::writeAnything(0, G);
        EEPROM.bytes[511] = 2;
        const uint8_t expectedLayout = layout == 13   ? 12
                                       : layout == 18 ? 17
                                                      : 11;
        GLOBAL expected = G;
        expected.clockTypeDef = expectedLayout;
        eeprom::read();
        assert(!hardware.storedValid());
        assert(eeprom::migrateSettings());
        assert(hardware.has(hardwareSettings::RingEnabled) == (layout != 11));
        assert(hardware.ringCount == 60 && hardware.ringOffset == 8);
        assert(hardware.wpsPin == 21);
        assert(!hardware.has(hardwareSettings::RingReverse));
        assert(eeprom::write());
        assert(memcmp(&expected, EEPROM.bytes, sizeof(G)) == 0);
        assert(EEPROM.bytes[511] == 2);
        eeprom::read();
        assert(!eeprom::migrateSettings());
        assert(hardware.storedValid());

        hardware.ringCount = 48;
        hardware.ringOffset = 5;
        G.minuteVariant = static_cast<MinuteVariant>(2);
        assert(eeprom::write());
        eeprom::read();
        assert(eeprom::migrateSettings());
        assert(G.minuteVariant == MinuteVariant::LED4x);
        assert(!eeprom::migrateSettings());
        assert(hardware.ringCount == 48 && hardware.ringOffset == 5);
        EEPROM.bytes[hardwareSettings::StorageAddress + 6] ^= 1;
        eeprom::read();
        assert(hardware.storedValid());
        assert(hardware.ringCount == 48 && hardware.ringOffset == 5);

        // Model a complete EEPROM reset while leaving the NVS namespace intact.
        memset(EEPROM.bytes, 0xFF, sizeof(EEPROM.bytes));
        eeprom::read();
        assert(hardware.storedValid());
        assert(hardware.ringCount == 48 && hardware.ringOffset == 5);
        Preferences::eraseForTest();
        eeprom::read();
        assert(!hardware.storedValid());
    }
}

void testPermanentBasicSettings() {
    Preferences::eraseForTest();
    G = {};
    G.clockTypeDef = 34;
    G.buildTypeDef = BuildTypeDef::DoubleRes;
    G.layoutVariant[MirrorHorizontal] = true;
    G.layoutVariant[ExtraLedPerRow] = true;
    G.layoutVariant[MeanderRows] = true;
    hardware = hardwareSettings::factoryDefaults();
    hardware.ringCount = 72;
    hardware.ringOffset = 19;
    hardware.flags |= hardwareSettings::RingReverse;
    hardware.wpsPin = 21;
    assert(eeprom::write());
    eeprom::read();
    assert(!basicSettingsLocked);

    // A failed NVS write must not hide the setup menu.
    Preferences::failWrite = true;
    assert(!eeprom::lockBasicSettings());
    assert(!basicSettingsLocked);
    Preferences::failWrite = false;
    assert(eeprom::lockBasicSettings());
    assert(basicSettingsLocked);
    assert(permanentBasicSettings.storedValid());
    const auto fixed = permanentBasicSettings;

    // Normal operation can change the power limit without changing the
    // permanent profile. The main-screen seconds mode is not frozen either.
    hardware.supplyMa = 3100;
    hardware.reserveMa = 400;
    hardware.flags &= ~hardwareSettings::RingEnabled;
    G.secondVariant = SecondVariant::Off;
    assert(eeprom::write());
    eeprom::read();
    assert(basicSettingsLocked);
    assert(memcmp(&fixed, &permanentBasicSettings, sizeof(fixed)) == 0);

    // Simulate the factory-reset defaults before restoring the snapshot.
    memset(EEPROM.bytes, 0xFF, sizeof(EEPROM.bytes));
    eeprom::read();
    G = {};
    G.clockTypeDef = DEFAULT_LAYOUT;
    G.buildTypeDef = DEFAULT_BUILDTYPE;
    eeprom::restoreBasicSettings();
    assert(G.clockTypeDef == 34);
    assert(G.buildTypeDef == BuildTypeDef::DoubleRes);
    assert(G.layoutVariant[MirrorHorizontal]);
    assert(G.layoutVariant[ExtraLedPerRow] && G.layoutVariant[MeanderRows]);
    assert(hardware.ringCount == 72 && hardware.ringOffset == 19);
    assert(hardware.has(hardwareSettings::RingEnabled));
    assert(hardware.has(hardwareSettings::RingReverse));
    assert(hardware.wpsPin == 21 && hardware.has(hardwareSettings::WpsEnabled));
    assert(hardware.supplyMa == 3100 && hardware.reserveMa == 400);
    assert(eeprom::write());

    // Port 81 must leave the previous record intact on a failed save.
    auto replacement = fixed;
    replacement.ringOffset = (fixed.ringOffset + 1) % fixed.ringCount;
    replacement = replacement.sealed();
    Preferences::failWrite = true;
    assert(!eeprom::storeBasicProfile(replacement));
    Preferences::failWrite = false;
    eeprom::read();
    assert(permanentBasicSettings.checksum == fixed.checksum);
    assert(eeprom::storeBasicProfile(replacement));
    eeprom::read();
    eeprom::restoreBasicSettings();
    assert(basicSettingsLocked);
    assert(hardware.ringOffset == replacement.ringOffset);
    assert(hardware.supplyMa == 3100 && hardware.reserveMa == 400);

    // Corruption of the independent profile must not lock the UI.
    Preferences::data["tg-basic/profile"][5] ^= 1;
    eeprom::read();
    assert(!basicSettingsLocked && hardware.storedValid());
    Preferences::eraseForTest();
    eeprom::read();
    assert(!basicSettingsLocked);
}

void testLayouts() {
    ClockType *layouts[] = {
#define X(name, id, var) &var,
        CLOCK_TYPES_LIST
#undef X
    };
    for (ClockType *layout : layouts) {
        for (uint8_t resolution = 0; resolution <= 4; ++resolution) {
            G.buildTypeDef = static_cast<BuildTypeDef>(resolution);
            const uint8_t scale = getLedsPerLetter(G.buildTypeDef);
            for (uint8_t variants = 0; variants < 8; ++variants) {
                G.layoutVariant[FlipHorzVert] = variants & 1;
                G.layoutVariant[ExtraLedPerRow] = variants & 2;
                G.layoutVariant[MeanderRows] = variants & 4;
                const auto disabled = ledGeometry(*layout, 0, false);
                const auto enabled = ledGeometry(*layout, 200, false);
                assert(disabled.installed == enabled.ringStart);
                assert(enabled.installed == enabled.ringStart + 200);
                assert(enabled.transmitted == enabled.installed);
                std::vector<bool> matrix(enabled.ringStart);
                for (uint8_t row = 0; row < layout->rowsWordMatrix(); ++row) {
                    for (uint8_t col = 0; col < layout->colsWordMatrix();
                         ++col) {
                        const uint16_t index =
                            layout->getFrontMatrixIndex(row, col);
                        assert((index + 1) * scale <= enabled.ringStart);
                        assert(!matrix[index]);
                        matrix[index] = true;
                    }
                }
                for (uint8_t slot = 0; slot < 3; ++slot) {
                    if (!layout->supportsMinuteVariant(
                            static_cast<MinuteVariant>(slot + 1)))
                        continue;
                    uint16_t indices[4]{};
                    layout->getMinuteArray(indices, slot);
                    for (uint16_t index : indices)
                        assert(index < enabled.ringStart);
                }
            }
        }
    }
    G = {};
    G.minuteVariant = MinuteVariant::LED4x;
    unsigned testedLayouts = 0;
    for (uint8_t id = 0; id < ClockTypeDefMax; ++id) {
        if (!isValidClockTypeDef(id))
            continue;
        G.clockTypeDef = hardwareSettings::canonicalLayout(id);
        ClockType *layout = nullptr;
        switch (G.clockTypeDef) {
#define X(name, id, var)                                                       \
    case id:                                                                   \
        layout = &var;                                                         \
        break;
            CLOCK_TYPES_LIST
#undef X
        }
        assert(layout);
        assert(layout->rowsWordMatrix() == 10 &&
               layout->colsWordMatrix() == 11);

        ++testedLayouts;
        const auto ring = ledGeometry(*layout, 60, false);
        assert(ring.ringStart == 114 && ring.installed == 174);
        assert(ring.ringStart +
                   SecondsRingMapping::physicalIndex(0, 60, SECONDS_RING_OFFSET,
                                                     SECONDS_RING_REVERSE) ==
               122);

        uint16_t minutes[4]{};
        assert(layout->supportsMinuteVariant(MinuteVariant::LED4x));
        assert((layout->supportedMinuteVariantMask() & (1U << 2)) == 0);
        layout->getMinuteArray(minutes, 0);
        for (uint16_t index : minutes)
            assert(index < ring.ringStart);
    }
    assert(testedLayouts == 20);
    assert(!isValidClockTypeDef(0) && !isValidClockTypeDef(28) &&
           !isValidClockTypeDef(256));
    printf("Verified LED 115 across %u 10x11 layout entries.\n", testedLayouts);

    for (ClockType *layout : std::initializer_list<ClockType *>{
             &_de10x11Alternative, &_de10x11Nero}) {
        const auto legacy = ledGeometry(*layout, 60, true);
        assert(legacy.ringStart == 114 && legacy.legacyMinutes);
        assert(legacy.installed == 174 && legacy.transmitted == 234);
    }
    G.buildTypeDef = BuildTypeDef::DoubleRes;
    assert(ledGeometry(_de10x11Alternative, 60, true).ringStart >= 220);
}

void testRingAndPower() {
    using namespace SecondsRingMapping;
    assert(physicalIndex(200, 0, 100, true) == 0);
    assert(sectorAt(1, 0) == 0);
    assert(stepOffset(0, 0, false) == 0);
    for (uint16_t count = 1; count <= MaxCount; ++count) {
        const uint16_t offset = DefaultOffset % count;
        assert(physicalIndex(0, count, offset, false) == offset);
        assert(physicalIndex(0, count, offset, true) == offset);
        assert(stepOffset(0, count, false) == count - 1);
        assert(stepOffset(count - 1, count, true) == 0);
        for (bool reverse : {false, true}) {
            std::vector<bool> hit(count);
            for (uint16_t sector = 0; sector < count; ++sector) {
                const uint16_t index =
                    physicalIndex(sector, count, offset, reverse);
                const uint16_t expected =
                    (offset + count + (reverse ? -sector : sector)) % count;
                assert(index == expected && !hit[index]);
                hit[index] = true;
            }
        }
        assert(sectorAt(59999, count) == count - 1);
        assert(sectorAt(60000, count) == 0);
    }

    for (uint16_t pixels : {48, 60, 110, 1400}) {
        for (uint16_t budget : {0, 150, 300, 3000, 60000}) {
            for (uint16_t frame = 0; frame < 256; ++frame) {
                const uint8_t colors[] = {uint8_t(frame), uint8_t(frame / 3),
                                          uint8_t(255 - frame),
                                          uint8_t(frame / 2)};
                const uint32_t sum = uint32_t(pixels) * (colors[0] + colors[1] +
                                                         colors[2] + colors[3]);
                const uint8_t gain = ledPower::target(pixels, sum, budget);
                uint32_t scaled = 0;
                for (uint8_t value : colors)
                    scaled += ledPower::scale(value, gain);
                assert(ledPower::estimate(pixels, scaled * pixels) <=
                       std::max(pixels, budget));
            }
        }
    }
}

void testAnimations() {
    SecondsFrame frame;
    hardware.flags = hardwareSettings::RingEnabled;
    for (uint16_t count : {1, 48, 60, 120, 200}) {
        hardware.ringCount = count;
        for (SecondVariant animation :
             {SecondVariant::FrameDot, SecondVariant::FrameSector,
              SecondVariant::FrameSectorToggle}) {
            G.secondVariant = animation;
            for (uint8_t minute : {0, 1}) {
                _minute = minute;
                for (uint32_t time : {0, 12345, 30000, 59999, 60000}) {
                    G.prog = COMMAND_IDLE;
                    parametersChanged = false;
                    frame.reset();
                    frame.loop(time);
                    assert(G.prog == COMMAND_MODE_WORD_CLOCK &&
                           parametersChanged);
                    const uint16_t sector =
                        SecondsRingMapping::sectorAt(time, count);
                    for (uint16_t i = 0; i < count; ++i) {
                        const bool expected =
                            animation == SecondVariant::FrameDot
                                ? i == sector
                                : (i <= sector) !=
                                      (animation ==
                                           SecondVariant::FrameSectorToggle &&
                                       minute);
                        assert(frameArray[i] == expected);
                    }
                }
            }
        }
    }
    hardware.flags = 0;
    G.prog = COMMAND_IDLE;
    parametersChanged = false;
    frame.loop(3000);
    assert(G.prog == COMMAND_IDLE && !parametersChanged);
}

void testWps() {
    hardware.flags = hardwareSettings::WpsEnabled;
    hardware.wpsPin = 21;
    G.hardwarePins = {3, 255, 255, 255};
    G.i2cSdaPin = 4;
    G.i2cSclPin = 5;
    assert(!wpsPinAllowed(4) && !wpsPinAllowed(3) && !wpsPinAllowed(6));
    assert(wpsPinAllowed(21));
    using State = WpsButton::State;

    for (int scenario = 0; scenario < 5; ++scenario) {
        WpsButton button;
        button.begin();
        saved = false;
        wifiManager.active = true;
        wpsAvailable = scenario != 4;
        pressed = true;
        assert(button.update() == State::Idle);
        clockMs += 2999;
        assert(button.update() == State::Idle);
        ++clockMs;
        assert(button.update() ==
               (scenario == 4 ? State::Failed : State::Pairing));
        assert(!wifiManager.active);
        if (scenario == 0 || scenario == 3) {
            station = {{{'n', 'e', 'w'}}};
            wpsCallback(ARDUINO_EVENT_WPS_ER_SUCCESS);
            assert(button.update() == State::Connecting && connecting);
            if (scenario == 0) {
                wifiStatus = WL_CONNECTED;
                assert(button.update() == State::Success);
                assert(saved && stored.sta.ssid[0] == 'n');
                assert(!button.needsPortal());
            } else {
                clockMs += 20000;
                assert(button.update() == State::Failed);
                assert(button.needsPortal() && !button.needsPortal());
            }
        } else if (scenario < 4) {
            if (scenario == 1)
                wpsCallback(ARDUINO_EVENT_WPS_ER_FAILED);
            else
                clockMs += 120000;
            assert(button.update() == State::Failed);
            assert(button.needsPortal() && !button.needsPortal());
        }
        assert(reconnect);
        clockMs += 2000;
        assert(button.update() == State::Idle);
        assert(button.update() ==
               State::Idle); // Holding cannot start a second attempt.
        pressed = false;
        button.update();
    }
}

template <typename Color> struct PreviewTestStrip {
    std::vector<Color> colors;
    size_t PixelCount() const { return colors.size(); }
    Color GetPixelColor(size_t index) const { return colors.at(index); }
};

void testLivePreview() {
    G = {};
    G.clockTypeDef = Ger10x11;
    G.buildTypeDef = BuildTypeDef::Normal;
    G.layoutVariant[MeanderRows] = true;
    const auto geometry = ledGeometry(_de10x11, 60, false);
    PreviewTestStrip<RgbColor> rgb{
        std::vector<RgbColor>(geometry.installed, RgbColor(0))};
    const uint16_t index = _de10x11.getFrontMatrixIndex(1, 0);
    rgb.colors[index] = RgbColor(3, 15, 255);
    rgb.colors[geometry.ringStart] = RgbColor(255);
    LivePreviewFrame frame;
    frame.capture(rgb, &_de10x11, G.buildTypeDef, geometry.installed,
                  G.clockTypeDef);
    assert(strlen(frame.pixels) == 660 && frame.layout == Ger10x11);
    for (size_t i = 0; i < 110; ++i) {
        assert(strncmp(frame.pixels + i * 6, i == 11 ? "030fff" : "000000",
                       6) == 0);
    }

    G.buildTypeDef = BuildTypeDef::DoubleRes;
    const auto doubleGeometry = ledGeometry(_de10x11, 0, false);
    PreviewTestStrip<RgbwColor> rgbw{
        std::vector<RgbwColor>(doubleGeometry.installed, {0, 0, 0, 0})};
    const uint16_t first = _de10x11.getFrontMatrixIndex(0, 0) * 2;
    rgbw.colors[first] = {250, 1, 0, 10};
    rgbw.colors[first + 1] = {0, 0, 0, 40};
    frame.capture(rgbw, &_de10x11, G.buildTypeDef, doubleGeometry.installed,
                  G.clockTypeDef);
    assert(strncmp(frame.pixels, "ff2828", 6) == 0);
    frame.capture(rgbw, &_de10x11, G.buildTypeDef, 0, G.clockTypeDef);
    assert(strspn(frame.pixels, "0") == 660);
    G = {};
}

int main() {
    testMigration();
    testPermanentBasicSettings();
    testLayouts();
    testRingAndPower();
    testAnimations();
    testLivePreview();
    testWps();
    puts("Legacy EEPROM, independent NVS, 20 layouts, ring bounds/directions, "
         "power frames and "
         "mock WPS passed.");
}
