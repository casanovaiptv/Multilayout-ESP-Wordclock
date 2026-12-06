#pragma once

class ClockNetwork {
public:
    ClockNetwork(/* args */) = default;
    ~ClockNetwork() = default;

    void info();
    int getQuality();
    void disable();
    void reboot();
    void resetSettings();
    String getSSID();
    void rtcMode();
    void changeHostname(const char *hostname);

    void setup(const char *hostname);
    void loop();
};
