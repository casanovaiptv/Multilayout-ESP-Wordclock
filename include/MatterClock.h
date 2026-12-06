#pragma once

#ifdef TIMEGRID_MATTER
#include <Arduino.h>

namespace matterClock {

struct LightState {
    bool on;
    uint8_t hue;
    uint8_t saturation;
    uint8_t brightness;
};

void begin(LightState state);
bool receive(LightState &state);
bool publish(LightState state);
String statusMessage(bool pair);
}
#endif
