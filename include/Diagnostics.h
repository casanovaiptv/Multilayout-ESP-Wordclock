#pragma once

#include "DiagnosticsPage.h"
#include <Preferences.h>
#include <atomic>
#include <esp_system.h>
#include <esp_timer.h>

namespace diagnostics {
enum Level : uint8_t { Info, Warn, Error };
struct Entry {
    uint32_t uptime;
    uint32_t epoch;
    Level level;
    char message[56];
};

static Entry live[200];
static size_t next, count;
static Entry history[12];
static Preferences storage;
static bool ready, writeFailed;
static uint32_t lastError;
static bool savedError;
static std::atomic<bool> synced{false};

static uint32_t secondsUp() { return esp_timer_get_time() / 1000000ULL; }

static bool save() {
    writeFailed =
        !ready || storage.putBytes("events1", history, sizeof(history)) !=
                      sizeof(history);
    return !writeFailed;
}

// Only the Arduino main task touches either buffer. SNTP signals via synced.
static void logEvent(Level level, const char *message, bool boot = false) {
    Entry &entry = live[next];
    next = (next + 1) % 200;
    if (count < 200)
        ++count;
    entry = {};
    entry.uptime = secondsUp();
    time_t now = time(nullptr);
    if (now >= 1577836800)
        entry.epoch = now;
    entry.level = level;
    snprintf(entry.message, sizeof(entry.message), "%s", message);
    if (!boot) {
        if (level != Error || (savedError && entry.uptime - lastError < 300))
            return;
        savedError = true;
        lastError = entry.uptime;
    }
    memmove(history + 1, history, sizeof(history) - sizeof(Entry));
    history[0] = entry;
    save();
}

static void begin() {
    ready = storage.begin("wc-diag", false);
    if (ready && storage.getBytesLength("events1") == sizeof(history))
        storage.getBytes("events1", history, sizeof(history));
    switch (esp_reset_reason()) {
    case ESP_RST_POWERON:
        logEvent(Info, "Start: Einschalten", true);
        break;
    case ESP_RST_SW:
        logEvent(Info, "Start: Software-Neustart", true);
        break;
    case ESP_RST_EXT:
        logEvent(Info, "Start: externer Reset", true);
        break;
    case ESP_RST_DEEPSLEEP:
        logEvent(Info, "Start: Deep Sleep beendet", true);
        break;
    case ESP_RST_PANIC:
        logEvent(Error, "Start: Absturz (Panic)", true);
        break;
    case ESP_RST_BROWNOUT:
        logEvent(Error, "Start: Unterspannung", true);
        break;
    case ESP_RST_TASK_WDT:
        logEvent(Error, "Start: Task-Watchdog", true);
        break;
    case ESP_RST_INT_WDT:
        logEvent(Error, "Start: Interrupt-Watchdog", true);
        break;
    case ESP_RST_WDT:
        logEvent(Error, "Start: Watchdog", true);
        break;
    default:
        logEvent(Warn, "Start: unbekannte Ursache", true);
    }
}

static void poll(bool mqttEnabled, bool mqttConnected) {
    if (synced.exchange(false))
        logEvent(Info, "NTP synchronisiert");
    static int wifi = -1, broker = -1;
    static uint32_t checked;
    const uint32_t now = secondsUp();
    if (wifi >= 0 && checked == now)
        return;
    checked = now;
    const bool online = WiFi.status() == WL_CONNECTED;
    static uint32_t offlineSince;
    static bool reported;
    if (wifi != online) {
        offlineSince = now;
        reported = false;
        wifi = online;
        logEvent(online ? Info : Warn,
                 online ? "WLAN verbunden" : "WLAN getrennt");
    }
    if (!online && !reported && now - offlineSince >= 60) {
        reported = true;
        logEvent(Error, "WLAN seit 60 Sekunden getrennt");
    }
    if (!mqttEnabled)
        broker = -1;
    else if (broker != (online && mqttConnected)) {
        broker = online && mqttConnected;
        logEvent(broker ? Info : Warn,
                 broker ? "MQTT verbunden" : "MQTT getrennt");
    }
    static bool low;
    const uint32_t heap = ESP.getFreeHeap();
    if (!low && heap < 12000) {
        low = true;
        logEvent(Error, "Weniger als 12 kB Heap frei");
    } else if (low && heap > 18000) {
        low = false;
        logEvent(Info, "Heap wieder ueber 18 kB");
    }
}

static bool allowed(WebServer &server) {
#if WEB_PROTECTED
    if (!server.authenticate(WEB_USER, WEB_PASSWORD)) {
        server.requestAuthentication();
        return false;
    }
#endif
    server.sendHeader("Cache-Control", "no-store");
    return true;
}

static void emitLine(WebServer &server, const Entry &entry, String &chunk) {
    if (!entry.message[0])
        return;
    char stamp[32], line[128];
    if (entry.epoch) {
        time_t t = entry.epoch;
        struct tm local;
        localtime_r(&t, &local);
        strftime(stamp, sizeof(stamp), "%d.%m.%Y %H:%M:%S", &local);
    } else {
        snprintf(stamp, sizeof(stamp), "+%lu s", (unsigned long)entry.uptime);
    }
    snprintf(line, sizeof(line), "%s [%s] %.55s\n", stamp,
             entry.level == Error  ? "ERROR"
             : entry.level == Warn ? "WARN"
                                   : "INFO",
             entry.message);
    chunk += line;
    if (chunk.length() >= 768) {
        server.sendContent(chunk);
        chunk = "";
    }
}

static void routes(WebServer &server) {
    const char *headers[] = {"X-WC-Clear", "X-TimeGrid"};
    server.collectHeaders(headers, 2);
    server.on("/diagnose", HTTP_GET, [&server]() {
        if (allowed(server))
            server.send_P(200, "text/html; charset=utf-8", page);
    });
    server.on("/diagnose/log", HTTP_GET, [&server]() {
        if (!allowed(server))
            return;
        server.setContentLength(CONTENT_LENGTH_UNKNOWN);
        server.send(200, "text/plain; charset=utf-8", "");
        String chunk;
        chunk.reserve(1024);
        chunk = "Laufzeit " + String(secondsUp()) + " s  |  Heap frei " +
                String(ESP.getFreeHeap()) + " B  |  WLAN ";
        chunk += WiFi.status() == WL_CONNECTED ? String(WiFi.RSSI()) + " dBm"
                                               : String("offline");
        if (writeFailed)
            chunk += "  |  Flash-Speicherung fehlgeschlagen";
        chunk += "\n\nAktueller Start (RAM)\n";
        for (size_t i = 0; i < count; ++i)
            emitLine(server, live[(next + 199 - i) % 200], chunk);
        chunk += "\nNeustarts und Fehler (Flash)\n";
        for (const auto &entry : history)
            emitLine(server, entry, chunk);
        server.sendContent(chunk);
        server.sendContent("");
    });
    server.on("/diagnose/clear", HTTP_POST, [&server]() {
        if (!allowed(server))
            return;
        if (server.header("X-WC-Clear") != "yes") {
            server.send(400, "text/plain", "Invalid request");
            return;
        }
        Entry backup[12];
        memcpy(backup, history, sizeof(history));
        memset(history, 0, sizeof(history));
        if (!save()) {
            memcpy(history, backup, sizeof(history));
            server.send(500, "text/plain", "Flash error");
            return;
        }
        next = count = 0;
        server.send(200, "text/plain", "OK");
    });
}
} // namespace diagnostics
