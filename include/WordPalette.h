#pragma once
#include "HueSequence.h"
#include "WordClockState.h"
#include <math.h>

// Adapted from ESPWortuhr Render/ColorContext.h and Colorizers.h.
namespace palette {
inline HsbColor gradientColorAt(const HsbColor &from, const HsbColor &to,
                                uint8_t row, uint8_t rows) {
    if ((row == 0) || (rows <= 1)) {
        return from;
    }
    if (row >= (rows - 1)) {
        return to;
    }

    const float t = static_cast<float>(row) / (rows - 1);

    float deltaHue = to.H - from.H;
    if (deltaHue > 0.5f) {
        deltaHue -= 1.f;
    } else if (deltaHue < -0.5f) {
        deltaHue += 1.f;
    }

    HsbColor result;
    result.H = fmodf(from.H + deltaHue * t + 1.f, 1.f);
    result.S = from.S + (to.S - from.S) * t;
    result.B = from.B + (to.B - from.B) * t;
    return result;
}

// Cache hues separately from RGB so switching off and dimming cannot erase
// them.
static uint16_t hues[256] = {};
static HueSequence sequence;
inline void newFace() {
    memset(hues, 0, sizeof(hues));
    sequence.reset();
}
inline HsbColor at(HsbColor primary, uint8_t row, uint8_t col, uint8_t rows,
                   uint8_t cols) {
    if (wordPalette.mode == 1) {
        // Both endpoints follow the same dimmer, including Matter and MQTT.
        HsbColor end(wordPalette.hue / 360.f, wordPalette.saturation / 100.f,
                     primary.B * wordPalette.gain / 100.f);
        return gradientColorAt(primary, end, row, rows);
    }
    if (wordPalette.mode == 2 && rows <= MAX_ROW_SIZE && cols <= wordColumns) {
        const uint8_t r =
            G.layoutVariant[MirrorHorizontal] ? rows - 1 - row : row;
        const uint8_t c =
            G.layoutVariant[MirrorVertical] ? cols - 1 - col : col;
        auto &hue = hues[wordTags[r][c]];
        if (!hue)
            hue = 1 + static_cast<uint16_t>(sequence.next() * 1000.f);
        primary.H = (hue - 1) / 1000.f;
    }
    return primary;
}
} // namespace palette
