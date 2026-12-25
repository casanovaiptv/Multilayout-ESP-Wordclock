#include "Image81.h"
#include <cassert>
#include <cstring>

int main() {
    uint8_t bytes[64] = {0xe9};
    image81::Check check;
    assert(!check.append(bytes, 12));
    bytes[12] = image81::chip + 1;
    assert(!check.append(bytes, sizeof(bytes)));
    bytes[12] = image81::chip;
    memcpy(bytes + 24, "TG81:Other!", 11);
    assert(check.append(bytes, sizeof(bytes)) && !check.found);
    memcpy(bytes + 24, image81::target, sizeof(image81::target));
    for (size_t split = 24; split < 60; ++split) {
        image81::Check next;
        assert(next.append(bytes, split));
        assert(next.append(bytes + split, sizeof(bytes) - split));
        assert(next.found && next.total == sizeof(bytes));
    }
}
