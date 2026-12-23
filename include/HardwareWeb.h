#pragma once

namespace hardwareWeb {
constexpr uint8_t NoClient = UINT8_MAX;
uint8_t calibrationOwner = NoClient;
uint16_t calibrationOffset = 0;
uint32_t calibrationTouched = 0;

bool calibrating() { return calibrationOwner != NoClient; }

void restoreDisplay() {
    activeLedStrip->clearAll();
    G.progInit = true;
    if (G.prog == COMMAND_IDLE)
        G.prog = COMMAND_MODE_WORD_CLOCK;
    parametersChanged = true;
    secondsFrame.reset();
}

void disconnected(uint8_t client) {
    if (calibrationOwner == client && calibrating()) {
        calibrationOwner = NoClient;
        restoreDisplay();
    }
}

void preview() {
    activeLedStrip->clearAll();
    led.setPixel(ringStart + calibrationOffset, HsbColor(0.48f, 1.f, 0.25f));
    led.show();
}

bool persist(const hardwareSettings::Settings &settings) {
    const auto previous = hardware;
    hardware = settings;
    if (eeprom::write())
        return true;
    hardware = previous;
    if (!eeprom::storeHardware(previous))
        Serial.println("Could not restore hardware profile in NVS");
    eeprom::writeAnything(hardwareSettings::StorageAddress, previous.sealed());
    return false;
}

bool applySettings(const hardwareSettings::Settings &settings) {
    const auto previousMode = G.secondVariant;
    if (settings.has(hardwareSettings::RingEnabled) && !ringCount() &&
        G.secondVariant == SecondVariant::Off) {
        G.secondVariant = SecondVariant::FrameDot;
    }
    if (!persist(settings)) {
        G.secondVariant = previousMode;
        eeprom::writeAnything(0, G);
        return false;
    }
    clockWork.initLedStrip(G.Colortype);
    restoreDisplay();
    return true;
}

bool applyBasicSettings(const hardwareSettings::Settings &settings,
                        uint8_t layout, uint8_t build, uint8_t variants) {
    const auto previous = G;
    G.clockTypeDef = layout;
    G.buildTypeDef = static_cast<BuildTypeDef>(build);
    for (uint8_t i = 0; i < 6; ++i)
        G.layoutVariant[i] = (variants & (1U << i)) != 0;
    if (settings.has(hardwareSettings::RingEnabled) && !ringCount() &&
        G.secondVariant == SecondVariant::Off)
        G.secondVariant = SecondVariant::FrameDot;
    if (!persist(settings)) {
        G = previous;
        eeprom::writeAnything(0, G);
        return false;
    }
    clockWork.refreshActiveLayout();
    // Refresh may normalize minute/language settings for the selected layout.
    return eeprom::write();
}

void reply(uint8_t client, const char *error, bool telemetry = false) {
    StaticJsonDocument<512> output;
    output["command"] = "hardware";
    output["error"] = error;
    output["telemetry"] = telemetry;
    output["basicLocked"] = basicSettingsLocked;
    output["enabled"] = ringCount() != 0;
    output["count"] = hardware.ringCount;
    output["offset"] = hardware.ringOffset;
    output["animation"] = static_cast<uint8_t>(G.secondVariant);
    output["reverse"] = hardware.has(hardwareSettings::RingReverse);
    output["limit"] = hardware.has(hardwareSettings::PowerEnabled);
    output["supply"] = hardware.supplyMa;
    output["reserve"] = hardware.reserveMa;
    output["ledMa"] = estimatedLedMa;
    output["limiting"] = powerLimiting;
    output["wps"] = hardware.has(hardwareSettings::WpsEnabled) &&
                    wpsPinAllowed(hardware.wpsPin);
    output["pin"] = hardware.wpsPin;
    output["calibrating"] = calibrationOwner == client;
    output["preview"] = calibrationOffset;
    char buffer[384];
    const size_t length = serializeJson(output, buffer, sizeof(buffer));
    webSocket.sendTXT(client, buffer, length);
}

void handle(uint8_t client, const uint8_t *payload, size_t length) {
    StaticJsonDocument<448> command;
    if (length > 256 || deserializeJson(command, payload, length)) {
        reply(client, "invalid");
        return;
    }

    using namespace hardwareSettings;
    const char *action = command["hardware"] | "";
    auto settings = hardware;
    const char *error = nullptr;
    if (!strcmp(action, "status")) {
        reply(client, nullptr, true);
        return;
    }

    if (calibrating() && calibrationOwner != client) {
        reply(client, "busy");
        return;
    }

    const bool lockBasic = !strcmp(action, "lock-basic");
    const bool applyBasic = lockBasic || !strcmp(action, "apply-basic");
    const bool applyAll = !strcmp(action, "apply");
    const bool applyRing =
        applyBasic || applyAll || !strcmp(action, "apply-ring");
    const bool applyHardware = applyAll || !strcmp(action, "apply-hardware");
    const bool applyPower = applyHardware || !strcmp(action, "apply-power");
    const bool applyWps =
        applyBasic || applyHardware || !strcmp(action, "apply-wps");
    if (basicSettingsLocked &&
        (applyRing || applyWps || !strcmp(action, "start") ||
         !strcmp(action, "save") || !strcmp(action, "plus") ||
         !strcmp(action, "minus"))) {
        reply(client, "locked");
        return;
    }
    if (applyRing || applyPower || applyWps) {
        if (calibrating()) {
            reply(client, "busy");
            return;
        }
        if (applyRing) {
            if (!command["enabled"].is<bool>() ||
                !command["count"].is<uint16_t>() ||
                !command["offset"].is<uint16_t>() ||
                !command["reverse"].is<bool>()) {
                reply(client, "invalid");
                return;
            }
            settings.flags &= ~(RingEnabled | RingReverse);
            if (command["enabled"].as<bool>())
                settings.flags |= RingEnabled;
            if (command["reverse"].as<bool>())
                settings.flags |= RingReverse;
            settings.ringCount = command["count"];
            settings.ringOffset = command["offset"];
        }
        if (applyPower) {
            if (!command["limit"].is<bool>() ||
                !command["supply"].is<uint16_t>() ||
                !command["reserve"].is<uint16_t>()) {
                reply(client, "invalid");
                return;
            }
            settings.flags &= ~PowerEnabled;
            if (command["limit"].as<bool>())
                settings.flags |= PowerEnabled;
            settings.supplyMa = command["supply"];
            settings.reserveMa = command["reserve"];
        }
        if (applyWps) {
            if (!command["wps"].is<bool>() || !command["pin"].is<uint8_t>()) {
                reply(client, "invalid");
                return;
            }
            settings.flags &= ~WpsEnabled;
            if (command["wps"].as<bool>())
                settings.flags |= WpsEnabled;
            settings.wpsPin = command["pin"];
        }
        uint8_t layout = G.clockTypeDef;
        uint8_t build = static_cast<uint8_t>(G.buildTypeDef);
        uint8_t variants = 0;
        if (applyBasic) {
            if (!command["layout"].is<uint8_t>() ||
                !command["build"].is<uint8_t>() ||
                !command["variants"].is<uint8_t>()) {
                reply(client, "invalid");
                return;
            }
            layout = command["layout"];
            build = command["build"];
            variants = command["variants"];
            if (!isValidClockTypeDef(layout) ||
                canonicalLayout(layout) != layout || build > 4 ||
                (variants & ~63)) {
                reply(client, "invalid");
                return;
            }
            if (layout != G.clockTypeDef)
                settings.flags &= ~LegacyWiring;
        }
        if (!settings.valid()) {
            error = "invalid";
        } else if (applyWps && settings.has(WpsEnabled) &&
                   !wpsPinAllowed(settings.wpsPin)) {
            error = "gpio";
        } else if (applyBasic) {
            if (!applyBasicSettings(settings, layout, build, variants) ||
                (lockBasic && !eeprom::lockBasicSettings()))
                error = "storage";
        } else if (!applySettings(settings)) {
            error = "storage";
        }
    } else if (!strcmp(action, "start") && ringCount()) {
        calibrationOwner = client;
        calibrationTouched = millis();
        calibrationOffset = hardware.ringOffset;
        preview();
    } else if ((!strcmp(action, "minus") || !strcmp(action, "plus")) &&
               calibrating() && ringCount()) {
        calibrationOffset = SecondsRingMapping::stepOffset(
            calibrationOffset, ringCount(), !strcmp(action, "plus"));
        calibrationTouched = millis();
        preview();
    } else if (!strcmp(action, "save") && calibrating() && ringCount()) {
        settings.ringOffset = calibrationOffset;
        if (persist(settings)) {
            disconnected(client);
        } else {
            error = "storage";
        }
    } else if (!strcmp(action, "cancel") && calibrating()) {
        disconnected(client);
    } else {
        error = "invalid";
    }
    reply(client, error);
}
} // namespace hardwareWeb
