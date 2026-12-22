#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/../.."
test_dir="$(mktemp -d)"
trap 'rm -rf "$test_dir"' EXIT
cat > "$test_dir/Arduino.h" <<'HEADER'
#pragma once
#include <stdint.h>
#include <stddef.h>
#include <algorithm>
#include <initializer_list>
using byte = uint8_t;
using std::min;
using std::max;
#define LOW 0
#define INPUT_PULLUP 2
void pinMode(uint8_t, int);
int digitalRead(uint8_t);
uint32_t millis();
inline void delay(uint32_t) {}
struct SerialStub {
    template <typename ...Args> void printf(const char *, Args...) {}
    template <typename T> void print(T) {}
    template <typename T> void println(T) {}
} Serial;
HEADER
printf '#define VERSION "test"\n' > "$test_dir/version.gen.h"
for layout in include/WordClockTypes/*.hpp; do
    printf '#include "%s"\n' "${layout#include/}"
done > "$test_dir/ClockTypeForTests.h"
cat > "$test_dir/EEPROM.h" <<'HEADER'
#pragma once
struct EEPROMStub {
    uint8_t bytes[512]{};
    uint8_t read(int offset) { return bytes[offset]; }
    void write(int offset, uint8_t value) { bytes[offset] = value; }
    bool commit() { return true; }
} EEPROM;
HEADER
cat > "$test_dir/Preferences.h" <<'HEADER'
#pragma once
#include <vector>
#include <cstring>
struct Preferences {
    static std::vector<uint8_t> data;
    static void eraseForTest() { data.clear(); }
    bool begin(const char *, bool) { return true; }
    void end() {}
    size_t getBytesLength(const char *) { return data.size(); }
    size_t getBytes(const char *, void *output, size_t count) {
        if (count != data.size()) return 0;
        memcpy(output, data.data(), count);
        return count;
    }
    size_t putBytes(const char *, const void *input, size_t count) {
        auto bytes = static_cast<const uint8_t *>(input);
        data.assign(bytes, bytes + count);
        return count;
    }
};
std::vector<uint8_t> Preferences::data;
HEADER
cat > "$test_dir/esp_wifi.h" <<'HEADER'
#pragma once
using esp_err_t = int;
constexpr esp_err_t ESP_OK = 0;
constexpr int WIFI_IF_STA = 0;
struct wifi_config_t { struct { uint8_t ssid[32]; } sta; };
enum wifi_storage_t { WIFI_STORAGE_FLASH, WIFI_STORAGE_RAM };
esp_err_t esp_wifi_get_config(int, wifi_config_t *);
esp_err_t esp_wifi_set_config(int, wifi_config_t *);
esp_err_t esp_wifi_set_storage(wifi_storage_t);
esp_err_t esp_wifi_disconnect();
esp_err_t esp_wifi_connect();
HEADER
cat > "$test_dir/esp_wps.h" <<'HEADER'
#pragma once
#include <esp_wifi.h>
enum arduino_event_id_t { ARDUINO_EVENT_WPS_ER_SUCCESS, ARDUINO_EVENT_WPS_ER_FAILED,
    ARDUINO_EVENT_WPS_ER_TIMEOUT, ARDUINO_EVENT_WPS_ER_PBC_OVERLAP };
struct esp_wps_config_t {};
#define WPS_CONFIG_INIT_DEFAULT(type) esp_wps_config_t{}
esp_err_t esp_wifi_wps_enable(esp_wps_config_t *);
esp_err_t esp_wifi_wps_disable();
esp_err_t esp_wifi_wps_start(int);
HEADER
"${CXX:-g++}" -std=c++11 -g -fsanitize=undefined -I "$test_dir" -I include \
    tools/development/test_hardware.cpp -o "$test_dir/test"
"$test_dir/test"
