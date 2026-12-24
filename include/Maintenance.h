#pragma once

#include "MaintenancePage.h"
#include <esp_ota_ops.h>
#include <mbedtls/md.h>

namespace maintenance {
#if defined(CONFIG_IDF_TARGET_ESP32)
constexpr char boardName[] = "ESP32";
constexpr bool online = true;
#elif defined(CONFIG_IDF_TARGET_ESP32S3) && defined(TIMEGRID_MATTER)
constexpr char boardName[] = "ESP32-S3 Matter";
constexpr bool online = true;
#elif defined(CONFIG_IDF_TARGET_ESP32S3)
constexpr char boardName[] = "ESP32-S3";
constexpr bool online = false;
#else
constexpr char boardName[] = "ESP32-C3";
constexpr bool online = false;
#endif

bool authenticated() {
#if WEB_PROTECTED
    return httpServer.authenticate(WEB_USER, WEB_PASSWORD);
#else
    return true;
#endif
}

bool allowed(bool writing = false) {
    if (!authenticated()) {
        httpServer.requestAuthentication();
        return false;
    }
    httpServer.sendHeader("Cache-Control", "no-store");
    httpServer.sendHeader("X-Frame-Options", "DENY");
    if (writing && httpServer.header("X-TimeGrid") != "confirm") {
        httpServer.send(403, "text/plain", "Bestätigung fehlt.");
        return false;
    }
    return true;
}

void show() {
    if (allowed())
        httpServer.send_P(200, "text/html; charset=utf-8", page);
}

void status() {
    if (!allowed())
        return;
    StaticJsonDocument<768> data;
    data["board"] = boardName;
    data["version"] = VERSION;
    data["chip"] = CONFIG_IDF_FIRMWARE_CHIP_ID;
    data["online"] = online;
    auto partition = esp_ota_get_next_update_partition(nullptr);
    data["space"] = partition ? partition->size : 0;
    data["locked"] = basicSettingsLocked;
    if (basicSettingsLocked) {
        const auto &p = permanentBasicSettings;
        data["layout"] = p.layout;
        data["build"] = p.build;
        data["variants"] = p.variants;
        data["count"] = p.ringCount;
        data["max"] = SecondsRingMapping::MaxCount;
        data["offset"] = p.ringOffset;
        data["ring"] = bool(p.flags & hardwareSettings::RingEnabled);
        data["reverse"] = bool(p.flags & hardwareSettings::RingReverse);
        data["wps"] = bool(p.flags & hardwareSettings::WpsEnabled);
        data["pin"] = p.wpsPin;
        data["checksum"] = p.checksum;
    }
    String json;
    serializeJson(data, json);
    httpServer.send(200, "application/json", json);
}

void fail(const char *message) {
    httpServer.send(400, "text/plain; charset=utf-8", message);
}

void restart() {
    httpServer.sendHeader("Connection", "close");
    httpServer.send(200, "text/plain", "OK");
    delay(500);
    ESP.restart();
}

void save() {
    if (!allowed(true))
        return;
    StaticJsonDocument<768> d;
    const String body = httpServer.arg("plain");
    if (body.length() > 400 || deserializeJson(d, body) ||
        !d["checksum"].is<uint16_t>() || !d["layout"].is<uint8_t>() ||
        !d["build"].is<uint8_t>() || !d["variants"].is<uint8_t>() ||
        !d["count"].is<uint16_t>() || !d["offset"].is<uint16_t>() ||
        !d["pin"].is<uint8_t>() || !d["ring"].is<bool>() ||
        !d["reverse"].is<bool>() || !d["wps"].is<bool>())
        return fail("Ungültige Eingabe.");
    using namespace hardwareSettings;
    auto p = permanentBasicSettings;
    if (!basicSettingsLocked || hardwareWeb::calibrating() ||
        d["checksum"].as<uint16_t>() != p.checksum)
        return fail("Profil nicht verfügbar oder geändert. Seite neu laden.");
    p.layout = d["layout"];
    p.build = d["build"];
    p.variants = d["variants"];
    p.ringCount = d["count"];
    p.ringOffset = d["offset"];
    p.wpsPin = d["pin"];
    p.flags &= LegacyWiring;
    if (p.layout != permanentBasicSettings.layout)
        p.flags = 0;
    if (d["ring"].as<bool>())
        p.flags |= RingEnabled;
    if (d["reverse"].as<bool>())
        p.flags |= RingReverse;
    if (d["wps"].as<bool>())
        p.flags |= WpsEnabled;
    if (!p.valid() || !isValidClockTypeDef(p.layout) ||
        canonicalLayout(p.layout) != p.layout ||
        ((p.variants & 48) == 16 &&
         (permanentBasicSettings.variants & 48) != 16))
        return fail("Layout, Verkabelung oder Ringdaten ungültig.");
    if ((p.flags & WpsEnabled) && !wpsPinAllowed(p.wpsPin))
        return fail("WPS-Pin ist belegt oder unzulässig.");
    // Commit one sealed profile. Startup applies it before initializing the
    // LEDs.
    if (!eeprom::storeBasicProfile(p.sealed()))
        return fail("Profil konnte nicht gespeichert werden.");
    restart();
}

// Never select the new boot partition before the full multipart request,
// chip ID, size, release digest and ESP image validation have passed.
struct Transfer {
    mbedtls_md_context_t hash{};
    size_t expected = 0;
    size_t received = 0;
    String digest;
    bool active = false;
    bool complete = false;

    void clear() {
        if (active)
            Update.abort();
        mbedtls_md_free(&hash);
        mbedtls_md_init(&hash);
        active = complete = false;
        received = expected = 0;
        digest = "";
    }

    void begin() {
        clear();
        if (!authenticated() || httpServer.header("X-TimeGrid") != "confirm")
            return;
        digest = httpServer.header("X-Digest");
        expected = httpServer.header("X-Size").toInt();
        const auto partition = esp_ota_get_next_update_partition(nullptr);
        if (!partition || expected < 32 || expected > partition->size)
            return;
        if (digest != "local") {
            if (!online || digest.length() != 64 ||
                mbedtls_md_setup(
                    &hash, mbedtls_md_info_from_type(MBEDTLS_MD_SHA256), 0) ||
                mbedtls_md_starts(&hash))
                return;
        }
        active = Update.begin(expected, U_FLASH);
    }

    void write(uint8_t *bytes, size_t n) {
        if (!active || n == 0)
            return;
        if (complete || n > expected - received ||
            (!received &&
             (n < 24 || bytes[0] != 0xe9 ||
              (bytes[12] | (bytes[13] << 8)) != CONFIG_IDF_FIRMWARE_CHIP_ID)) ||
            (digest != "local" && mbedtls_md_update(&hash, bytes, n)) ||
            Update.write(bytes, n) != n)
            return clear();
        received += n;
    }

    bool finish() {
        if (!active || !complete || received != expected)
            return false;
        if (digest != "local") {
            uint8_t sum[32];
            if (mbedtls_md_finish(&hash, sum))
                return false;
            const char hex[] = "0123456789abcdef";
            for (size_t i = 0; i < sizeof(sum); ++i)
                if (digest[2 * i] != hex[sum[i] >> 4] ||
                    digest[2 * i + 1] != hex[sum[i] & 15])
                    return false;
        }
        active = false;
        return Update.end();
    }
};
static Transfer transfer;

void upload() {
    auto &file = httpServer.upload();
    if (file.status == UPLOAD_FILE_START)
        transfer.begin();
    else if (file.status == UPLOAD_FILE_WRITE)
        transfer.write(file.buf, file.currentSize);
    else if (file.status == UPLOAD_FILE_END)
        transfer.complete = true;
    else if (file.status == UPLOAD_FILE_ABORTED)
        transfer.clear();
}

void finishUpload() {
    if (!allowed(true)) {
        transfer.clear();
        return;
    }
    const bool success = transfer.finish();
    transfer.clear();
    if (!success)
        return fail(
            "Update abgelehnt. Chip, Größe, Prüfsumme oder Flash prüfen.");
    restart();
}

void routes() {
    const char *headers[] = {"X-WC-Clear", "X-TimeGrid", "X-Size", "X-Digest"};
    httpServer.collectHeaders(headers, 4);
    httpServer.on("/", HTTP_GET, show);
    httpServer.on("/update", HTTP_GET, show);
    httpServer.on("/update", HTTP_POST, finishUpload, upload);
    httpServer.on("/grundeinstellungen", HTTP_GET, show);
    httpServer.on("/grundeinstellungen", HTTP_POST, save);
    httpServer.on("/wartung/status", HTTP_GET, status);
}
} // namespace maintenance
