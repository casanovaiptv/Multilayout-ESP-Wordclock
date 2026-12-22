#pragma once

// Snapshot the last transmitted letter matrix in front-view order.
struct LivePreviewFrame {
    char pixels[661]{};
    uint8_t layout = 0;

    static RgbColor visibleColor(const RgbColor &color) { return color; }

    static RgbColor visibleColor(const RgbwColor &color) {
        return RgbColor(min<uint16_t>(255, color.R + color.W),
                        min<uint16_t>(255, color.G + color.W),
                        min<uint16_t>(255, color.B + color.W));
    }

    template <typename Strip>
    void capture(Strip &strip, ClockType *clock, BuildTypeDef buildType,
                 uint16_t physicalCount, uint8_t layoutId) {
        if (!clock || clock->rowsWordMatrix() != 10 ||
            clock->colsWordMatrix() != 11) {
            pixels[0] = 0;
            return;
        }
        constexpr char hex[] = "0123456789abcdef";
        const uint8_t count = getLedsPerLetter(buildType);
        size_t pos = 0;
        for (uint8_t row = 0; row < 10; ++row) {
            for (uint8_t col = 0; col < 11; ++col) {
                RgbColor merged(0);
                const uint16_t start =
                    clock->getFrontMatrixIndex(row, col) * count;
                for (uint8_t i = 0; i < count; ++i) {
                    const uint16_t index = start + i;
                    if (index >= physicalCount || index >= strip.PixelCount())
                        continue;
                    const RgbColor color =
                        visibleColor(strip.GetPixelColor(index));
                    merged.R = max(merged.R, color.R);
                    merged.G = max(merged.G, color.G);
                    merged.B = max(merged.B, color.B);
                }
                const uint8_t channels[] = {merged.R, merged.G, merged.B};
                for (uint8_t channel : channels) {
                    pixels[pos++] = hex[channel >> 4];
                    pixels[pos++] = hex[channel & 15];
                }
            }
        }
        pixels[pos] = 0;
        layout = layoutId;
    }
};
