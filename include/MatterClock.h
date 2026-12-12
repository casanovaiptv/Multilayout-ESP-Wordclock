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

void begin(LightState state, bool ringOn);
bool receive(LightState &state);
bool publish(LightState state);
bool receiveRing(bool &on);
bool publishRing(bool on);
String statusMessage(bool pair);
String resetPairings();
void restartAfterReset();
} // namespace matterClock
#endif
