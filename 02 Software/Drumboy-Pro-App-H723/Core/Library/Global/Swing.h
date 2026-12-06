#ifndef __SWING_H
#define __SWING_H

// v2.11 SWING (idea from Randomwaves firmware V1.10, MIT): beats stay stored on the straight grid;
// only their play time moves. Inside every pair of SWING GRID steps the first half is stretched
// and the second compressed, so the second step of each pair comes later (50 % = straight,
// 66 % ~ triplet feel, 75 % = dotted). The mapping is monotonic and keeps the pair boundaries, so
// beat order never changes. Pairs start at every bar line; an incomplete last pair of a bar
// (odd MEASURE with a 1:4 grid) stays straight, so nothing is pushed over the bar line.
// Ticks: kMeasureInterval = 800 per beat.

#include <stdint.h>

namespace swing {

const uint8_t kMin = 50;          // %
const uint8_t kMax = 75;
const uint8_t kInitial = 50;
const uint8_t kGridCount = 4;     // 1:4 / 1:8 / 1:16 / 1:32
const uint8_t kInitialGrid = 2;   // 1:16
const uint16_t kGridTicks[kGridCount] = {800, 400, 200, 100};
const char kGridNames[kGridCount][11] = {"       1:4", "       1:8", "      1:16", "      1:32"};

// Delay of the second step of a pair in ticks (0 = straight).
inline uint16_t offset(uint8_t percent, uint8_t grid) {
    if ((percent < kMin) || (percent > kMax)) percent = kMin;
    const uint16_t g = kGridTicks[(grid < kGridCount) ? grid : kInitialGrid];
    return static_cast<uint16_t>((static_cast<uint32_t>(percent - kMin) * g) / kMin);
}

// Play time of the stored position t. g = grid ticks, off = offset(), bar = ticks per bar.
inline uint16_t apply(uint16_t t, uint16_t g, uint16_t off, uint16_t bar) {
    if ((off == 0) || (g == 0) || (off >= g)) return t;
    if (bar == 0) bar = 1;
    const uint16_t inBar = t % bar;
    const uint16_t r = inBar % static_cast<uint16_t>(2 * g);
    if (static_cast<uint32_t>(inBar - r) + (2u * g) > bar) return t;
    const uint16_t base = t - r;
    if (r <= g) return static_cast<uint16_t>(base + (static_cast<uint32_t>(r) * (g + off)) / g);
    return static_cast<uint16_t>(base + g + off + (static_cast<uint32_t>(r - g) * (g - off)) / g);
}

// Stored (straight) position of a hit played at t: recorded hits are stored straight, so a later
// SWING change moves them too. Rounds down, so apply(result) <= t (a hit never plays twice).
inline uint16_t unapply(uint16_t t, uint16_t g, uint16_t off, uint16_t bar) {
    if ((off == 0) || (g == 0) || (off >= g)) return t;
    if (bar == 0) bar = 1;
    const uint16_t inBar = t % bar;
    const uint16_t r = inBar % static_cast<uint16_t>(2 * g);
    if (static_cast<uint32_t>(inBar - r) + (2u * g) > bar) return t;
    const uint16_t base = t - r;
    if (r <= static_cast<uint16_t>(g + off)) return static_cast<uint16_t>(base + (static_cast<uint32_t>(r) * g) / (g + off));
    return static_cast<uint16_t>(base + g + (static_cast<uint32_t>(r - g - off) * g) / (g - off));
}

// The sequencer plays a stored position when its swung time is this tick or up to kLate ticks
// before: the compressed half (down to 0.5x) can put positions a tick apart on the same tick, and
// the later ones then play a tick or two late instead of never (a missed beat would silence the
// layer until the loop wraps). kLate is far below the shortest song (800 ticks), so a beat is never
// played again after the wrap. Straight: exactly on its tick, as before.
const uint16_t kLate = 8;
inline bool due(uint16_t swung, uint16_t tick, bool straight) {
    if (straight) return swung == tick;
    return (swung <= tick) && (static_cast<uint16_t>(tick - swung) <= kLate);
}

}  // namespace swing

#endif
