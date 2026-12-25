#include "SensitiveData.h"
#include <Arduino.h>
#include <EEPROM.h>
#include <Preferences.h>
#include <string.h>

namespace eeprom {

/*
 * Keep the original byte layout at address zero. New settings occupy a
 * separately versioned record below the power-cycle byte.
 */

namespace detail {

template <size_t destSize, size_t sourceSize>
void copyBoundedString(char (&dest)[destSize],
                       const char (&source)[sourceSize]) {
    static_assert(destSize > 0, "destination buffer must not be empty");
    size_t copyLen = min(destSize - 1, sourceSize);
    memcpy(dest, source, copyLen);
    dest[copyLen] = '\0';
}

template <size_t sourceSize>
void printSafeString(const char *label, const char (&source)[sourceSize]) {
    char buffer[sourceSize + 1] = {0};
    copyBoundedString(buffer, source);
    Serial.printf("%s%s\n", label, buffer);
}

void printMaskedPassword() {
    char passMasked[PAYLOAD_LENGTH + 1] = {0};
    copyBoundedString(passMasked, G.mqtt.password);

    size_t passLen = strlen(passMasked);
    if (passLen > 3) {
        memset(passMasked, '*', passLen - 3);
    }
    Serial.printf("MQTT_Pass (masked): %s\n", passMasked);
}

void printMaskedOpenWeatherMapApiKey() {
    char apiKeyMasked[sizeof(G.openWeatherMap.apikey) + 1] = {0};
    sensitive::maskPreservingSuffix(apiKeyMasked, G.openWeatherMap.apikey);
    Serial.printf("OWM_apikey (masked): %s\n", apiKeyMasked);
}

void printConfig() {
    Serial.printf("Version   : %s\n", VERSION);
    Serial.printf("Sernr     : %u\n", G.sernr);
    Serial.printf("Programm  : %u\n", G.prog);
    Serial.printf("Conf      : %u\n", G.conf);
    Serial.printf("FgCol.H   : %f\n", G.color[Foreground].H);
    Serial.printf("FgCol.S   : %f\n", G.color[Foreground].S);
    Serial.printf("FgCol.V   : %f\n", G.color[Foreground].B);
    Serial.printf("BgCol.H   : %f\n", G.color[Background].H);
    Serial.printf("BgCol.S   : %f\n", G.color[Background].S);
    Serial.printf("BgCol.V   : %f\n", G.color[Background].B);
    Serial.printf("FrCol.H   : %f\n", G.color[Frame].H);
    Serial.printf("FrCol.S   : %f\n", G.color[Frame].S);
    Serial.printf("FrCol.V   : %f\n", G.color[Frame].B);
    printSafeString("Zeitserver: ", G.timeserver);
    printSafeString("Zeitzone  : ", G.timezone);
    printSafeString("Lauftext  : ", G.scrollingText);
    Serial.printf("H6        : %u\n", G.h6);
    Serial.printf("H8        : %u\n", G.h8);
    Serial.printf("H12       : %u\n", G.h12);
    Serial.printf("H16       : %u\n", G.h16);
    Serial.printf("H18       : %u\n", G.h18);
    Serial.printf("H22       : %u\n", G.h22);
    Serial.printf("H24       : %u\n", G.h24);
    Serial.printf("ClockType    : %u\n", G.clockTypeDef);

    Serial.printf("MQTT_State    : %u\n", G.mqtt.state);
    printSafeString("MQTT_Server    : ", G.mqtt.serverAdress);
    printSafeString("MQTT_User    : ", G.mqtt.user);
    printMaskedPassword();
    printSafeString("MQTT_ClientId    : ", G.mqtt.clientId);
    printSafeString("MQTT_Topic    : ", G.mqtt.topic);
    Serial.printf("MQTT_Port    : %u\n", G.mqtt.port);

    Serial.printf("autoBrightEnabled    : %u\n", G.autoBrightEnabled);
    Serial.printf("autoBrightMin    : %u\n", G.autoBrightMin);
    Serial.printf("autoBrightMax    : %u\n", G.autoBrightMax);
    Serial.printf("autoBrightPeak    : %u\n", G.autoBrightPeak);
    Serial.printf("transitionDuration    : %u\n", G.transitionDuration);
    Serial.printf("transitionType    : %u\n", G.transitionType);
    Serial.printf("transitionSpeed    : %u\n", G.transitionSpeed);
    Serial.printf("transitionColorize    : %u\n", G.transitionColorize);
    Serial.printf("transitionDemo    : %u\n", G.transitionDemo);

    Serial.printf("bootLedBlink    : %u\n", G.bootLedBlink);
    Serial.printf("bootLedSweep    : %u\n", G.bootLedSweep);
    Serial.printf("bootShowWifi    : %u\n", G.bootShowWifi);
    Serial.printf("bootShowIP    : %u\n", G.bootShowIP);
    Serial.printf("ledPin    : %u\n", G.hardwarePins.led);
    Serial.printf("powerButtonPin    : %u\n", G.hardwarePins.powerButton);
    Serial.printf("modeButtonPin    : %u\n", G.hardwarePins.modeButton);
    Serial.printf("speedButtonPin    : %u\n", G.hardwarePins.speedButton);
    Serial.printf("i2cSdaPin    : %u\n", G.i2cSdaPin);
    Serial.printf("i2cSclPin    : %u\n", G.i2cSclPin);
    Serial.printf("Colortype    : %u\n", G.Colortype);
    printMaskedOpenWeatherMapApiKey();
    printSafeString("OWM_city  : ", G.openWeatherMap.cityid);

    for (uint8_t i = 0; i < MAX_BIRTHDAY_COUNT; i++) {
        Serial.printf("Birthday%1u: %02u.%02u\n", i, G.birthday[i].day,
                      G.birthday[i].month);
    }
}

} // namespace detail

//------------------------------------------------------------------------------

template <class T> int writeAnything(int ee, const T &value) {
    const byte *p = (const byte *)(const void *)&value;
    uint32_t i;
    for (i = 0; i < sizeof(value); i++)
        EEPROM.write(ee++, *p++);
    return i;
}

//------------------------------------------------------------------------------

template <class T> int readAnything(int ee, T &value) {
    byte *p = (byte *)(void *)&value;
    unsigned int i;
    for (i = 0; i < sizeof(value); i++)
        *p++ = EEPROM.read(ee++);
    return i;
}

//------------------------------------------------------------------------------

// Hardware settings are authoritative in their own NVS namespace. The legacy
// EEPROM record is retained as a migration and downgrade backup.
bool readHardware(hardwareSettings::Settings &settings) {
    Preferences prefs;
    if (!prefs.begin("tg-hardware", true))
        return false;
    hardwareSettings::Settings candidate;
    const bool ok = prefs.getBytesLength("profile") == sizeof(candidate) &&
                    prefs.getBytes("profile", &candidate, sizeof(candidate)) ==
                        sizeof(candidate) &&
                    candidate.storedValid();
    prefs.end();
    if (ok)
        settings = candidate;
    return ok;
}

bool storeHardware(const hardwareSettings::Settings &settings) {
    if (!settings.valid())
        return false;
    const auto record = settings.sealed();
    hardwareSettings::Settings existing;
    if (readHardware(existing) &&
        memcmp(&existing, &record, sizeof(record)) == 0)
        return true;
    Preferences prefs;
    if (!prefs.begin("tg-hardware", false))
        return false;
    const bool ok =
        prefs.putBytes("profile", &record, sizeof(record)) == sizeof(record);
    prefs.end();
    return ok;
}

bool readBasicSettings(basicSettings::Profile &profile) {
    Preferences prefs;
    if (!prefs.begin("tg-basic", true))
        return false;
    basicSettings::Profile candidate;
    const bool ok =
        prefs.getBytesLength("profile") == sizeof(candidate) &&
        prefs.getBytes("profile", &candidate, sizeof(candidate)) ==
            sizeof(candidate) &&
        candidate.storedValid() && isValidClockTypeDef(candidate.layout) &&
        hardwareSettings::canonicalLayout(candidate.layout) == candidate.layout;
    prefs.end();
    if (ok)
        profile = candidate;
    return ok;
}

basicSettings::Profile captureBasicSettings() {
    basicSettings::Profile profile;
    profile.layout = G.clockTypeDef;
    profile.build = static_cast<uint8_t>(G.buildTypeDef);
    for (uint8_t i = 0; i < 6; ++i) {
        if (G.layoutVariant[i])
            profile.variants |= 1U << i;
    }
    profile.ringCount = hardware.ringCount;
    profile.ringOffset = hardware.ringOffset;
    profile.flags = hardware.flags & basicSettings::HardwareFlags;
    profile.wpsPin = hardware.wpsPin;
    return profile.sealed();
}

bool saveBasicSettings(const basicSettings::Profile &record) {
    if (!record.storedValid() || !isValidClockTypeDef(record.layout) ||
        hardwareSettings::canonicalLayout(record.layout) != record.layout)
        return false;
    Preferences prefs;
    if (!prefs.begin("tg-basic", false))
        return false;
    const bool ok =
        prefs.putBytes("profile", &record, sizeof(record)) == sizeof(record);
    prefs.end();
    if (ok) {
        permanentBasicSettings = record;
        basicSettingsLocked = true;
    }
    return ok;
}

bool lockBasicSettings() {
    return basicSettingsLocked || saveBasicSettings(captureBasicSettings());
}

void restoreBasicSettings() {
    if (!basicSettingsLocked)
        return;
    G.clockTypeDef = permanentBasicSettings.layout;
    G.buildTypeDef = static_cast<BuildTypeDef>(permanentBasicSettings.build);
    for (uint8_t i = 0; i < 6; ++i)
        G.layoutVariant[i] = (permanentBasicSettings.variants & (1U << i)) != 0;
    permanentBasicSettings.restoreHardware(hardware);
}

bool write() {
    // Invalid legacy data must not replace a valid NVS record during startup.
    if (hardware.valid() && !storeHardware(hardware))
        return false;
    writeAnything(0, G);
    if (hardware.valid())
        writeAnything(hardwareSettings::StorageAddress, hardware.sealed());
    writeAnything(fireSettingsAddress, fireSettings);
    writeAnything(paletteAddress, wordPalette);
    return EEPROM.commit();
}

bool migrateSettings() {
    const uint8_t canonical = hardwareSettings::canonicalLayout(G.clockTypeDef);
    const bool hardwareChanged =
        !hardware.storedValid() || canonical != G.clockTypeDef;
    if (hardwareChanged) {
        if (!hardware.storedValid())
            hardware = hardwareSettings::migrate(G.clockTypeDef).sealed();
        else if (canonical != G.clockTypeDef) {
            hardware.flags |=
                hardwareSettings::RingEnabled | hardwareSettings::LegacyWiring;
            hardware = hardware.sealed();
        }
        G.clockTypeDef = canonical;
    }

    const MinuteVariant minuteVariant =
        decodeMinuteVariant(static_cast<uint8_t>(G.minuteVariant));
    const bool minuteVariantChanged = minuteVariant != G.minuteVariant;
    G.minuteVariant = minuteVariant;
    return hardwareChanged || minuteVariantChanged;
}

//------------------------------------------------------------------------------

void read() {
    readAnything(0, G);
    // Prefer the independent hardware record. On older installations import
    // the checksummed EEPROM extension without altering its values.
    if (!readHardware(hardware)) {
        readAnything(hardwareSettings::StorageAddress, hardware);
        if (hardware.storedValid() && !storeHardware(hardware))
            Serial.println("Could not migrate hardware profile to NVS");
    }
    basicSettingsLocked = readBasicSettings(permanentBasicSettings);
    readAnything(fireSettingsAddress, fireSettings);
    if (!fireSettings.valid())
        fireSettings = FireSettings{};
    readAnything(paletteAddress, wordPalette);
    if (!wordPalette.valid())
        wordPalette = WordPalette{};

#if GENERAL_VERBOSE
    if (G.sernr == SERNR)
        detail::printConfig();
#endif

    delay(100);
}
} // namespace eeprom
