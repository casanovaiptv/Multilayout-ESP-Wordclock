#include "ClockNetwork.h"

#include <WiFiManager.h>

WiFiManager wifiManager(Serial);

void ClockNetwork::info() {
#if WIFI_VERBOSE
    WiFi.printDiag(Serial);
#endif
}

int ClockNetwork::getQuality() {
    int rssi = WiFi.RSSI();
    return wifiManager.getRSSIasQuality(rssi);
}

void ClockNetwork::rtcMode() { wifiManager.setConfigPortalTimeout(120); }

void ClockNetwork::disable() { wifiManager.disconnect(); }

void ClockNetwork::reboot() { wifiManager.reboot(); }

void ClockNetwork::resetSettings() {
    wifiManager.resetSettings();
    wifiManager.reboot();
}

String ClockNetwork::getSSID() { return wifiManager.getWiFiSSID(); }

void ClockNetwork::setup(const char *hostname) {
    wifiManager.setHostname(hostname);
#if MANUAL_WIFI_SETTINGS
    wifiManager.preloadWiFi(WIFI_SSID, WIFI_PASSWORD);
#endif
    wifiManager.setConnectTimeout(20);
#if CP_PROTECTED
    wifiManager.autoConnect(CP_SSID, CP_PASSWORD);
#else
    wifiManager.autoConnect(CP_SSID);
#endif
    // explicitly disable AP, esp defaults to STA+AP
    if (!wifiManager.getConfigPortalActive())
        WiFi.enableAP(false);
    ClockNetwork::info();
}

void ClockNetwork::loop() { wifiManager.process(); }
