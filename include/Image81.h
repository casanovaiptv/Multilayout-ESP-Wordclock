#pragma once
#include <stddef.h>
#include <stdint.h>
namespace image81 {
#if defined(TIMEGRID_MATTER)
constexpr char target[] = "TG81:ESP32-S3-Matter!";
constexpr unsigned chip = 9;
#elif defined(CONFIG_IDF_TARGET_ESP32S3)
constexpr char target[] = "TG81:ESP32-S3-Standard!";
constexpr unsigned chip = 9;
#elif defined(CONFIG_IDF_TARGET_ESP32C3)
constexpr char target[] = "TG81:ESP32-C3-Standard!";
constexpr unsigned chip = 5;
#else
constexpr char target[] = "TG81:ESP32-Standard!";
constexpr unsigned chip = 0;
#endif
// This identifies accidental cross-flashes. It is not a digital signature.
struct Check {
    size_t matched = 0, total = 0;
    bool found = false;
    bool append(const uint8_t *bytes, size_t n) {
        if (!total &&
            (n < 24 || bytes[0] != 0xe9 || bytes[12] != chip || bytes[13] != 0))
            return false;
        total += n;
        for (size_t i = 0; i < n && !found; ++i) {
            if (bytes[i] == target[matched])
                ++matched;
            else
                matched = bytes[i] == target[0] ? 1 : 0;
            found = matched == sizeof(target) - 1;
        }
        return true;
    }
};
} // namespace image81
