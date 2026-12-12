// Host tests for Global/Swing.h (v2.11 SWING).
//
//   g++ -std=c++17 -Wall -Wextra -Werror -I"../Drumboy-Pro-App-H723/Core/Library/Global" test_swing.cpp -o test_swing && ./test_swing
//
// Checks: straight is the identity; the mapping is monotonic and keeps pair and bar boundaries;
// unapply is a left inverse that never lands after the hit; known values (66 % 1:16 = +64 ticks);
// a simulated sequencer (pointer + due()) plays every stored beat exactly once, in order, at most
// few ticks after its swung time, for every swing / grid / measure, also with bursts of hits 1 tick apart.

#include <cstdio>
#include <vector>

#include "Swing.h"

static int failures = 0;
static long checks = 0;

#define CHECK(cond, ...)                                     \
    do {                                                     \
        checks++;                                            \
        if (!(cond)) {                                       \
            failures++;                                      \
            if (failures < 30) {                             \
                std::printf("FAIL %s:%d  ", __FILE__, __LINE__); \
                std::printf(__VA_ARGS__);                    \
                std::printf("\n");                           \
            }                                                \
        }                                                    \
    } while (0)

// The sequencer loop of ControllerInterrupt (one beat per layer and tick, pointer advances on play).
static void simulate(const std::vector<uint16_t>& beats, uint16_t song, uint16_t g, uint16_t off, uint16_t bar, const char* what) {
    size_t ptr = 0;
    std::vector<int> playedAt(beats.size(), -1);
    for (uint16_t tick = 0; tick < song; tick++) {
        if (ptr < beats.size()) {
            const uint16_t s = swing::apply(beats[ptr], g, off, bar);
            if (swing::due(s, tick, off == 0)) {
                playedAt[ptr] = tick;
                ptr++;
            }
        }
    }
    CHECK(ptr == beats.size(), "%s: %zu of %zu beats played", what, ptr, beats.size());
    for (size_t i = 0; i < beats.size(); i++) {
        const int s = swing::apply(beats[i], g, off, bar);
        CHECK((playedAt[i] >= s) && (playedAt[i] <= s + 4), "%s: beat %u swung %d played %d", what, beats[i], s, playedAt[i]);
        CHECK(playedAt[i] < song, "%s: beat %u played past the song end", what, beats[i]);
    }
}

int main() {
    // known values
    CHECK(swing::offset(50, 2) == 0, "50 %% is straight");
    CHECK(swing::offset(66, 2) == 64, "66 %% 1:16 = 64 ticks, got %u", swing::offset(66, 2));
    CHECK(swing::offset(75, 1) == 200, "75 %% 1:8 = 200 ticks");
    CHECK(swing::offset(99, 2) == 0, "out of range = straight");
    CHECK(swing::apply(200, 200, 64, 3200) == 264, "second 16th moves to 264");
    CHECK(swing::apply(400, 200, 64, 3200) == 400, "pair boundary stays");
    CHECK(swing::apply(0, 200, 64, 3200) == 0, "downbeat stays");

    for (uint8_t measure = 1; measure <= 7; measure++) {
        const uint16_t bar = static_cast<uint16_t>(800 * measure);
        const uint16_t song = static_cast<uint16_t>(bar * 4);
        for (uint8_t grid = 0; grid < swing::kGridCount; grid++) {
            const uint16_t g = swing::kGridTicks[grid];
            for (uint8_t pc = swing::kMin; pc <= swing::kMax; pc++) {
                const uint16_t off = swing::offset(pc, grid);
                uint16_t prev = 0;
                for (uint32_t t = 0; t < song; t++) {
                    const uint16_t s = swing::apply(static_cast<uint16_t>(t), g, off, bar);
                    if (off == 0) CHECK(s == t, "straight identity");
                    if (t > 0) CHECK(s >= prev, "monotonic m%u g%u %u%% t%u", measure, grid, pc, t);
                    prev = s;
                    CHECK(s / bar == t / bar, "stays in its bar m%u g%u %u%% t%u -> %u", measure, grid, pc, t, s);
                    if ((t % bar) % (2 * g) == 0) CHECK(s == t, "pair start fixed");
                    const uint16_t u = swing::unapply(s, g, off, bar);
                    CHECK((u <= t) && (static_cast<uint32_t>(u) + 2u >= t), "unapply(apply(t)) m%u g%u %u%% t%u -> %u -> %u", measure, grid, pc, t, s, u);
                    const uint16_t back = swing::unapply(static_cast<uint16_t>(t), g, off, bar);
                    CHECK(swing::apply(back, g, off, bar) <= t, "apply(unapply(t)) <= t");
                }

                if ((pc % 5) != 1) continue;  // the sequencer runs are slower: every 5th amount
                char what[64];
                std::snprintf(what, sizeof(what), "m%u g%u %u%%", measure, grid, pc);
                std::vector<uint16_t> grid16, bursts, random;
                for (uint16_t t = 0; t < song; t += 200) grid16.push_back(t);
                for (uint16_t t = 0; t + 4 < song; t += 97) for (uint16_t k = 0; k < 4; k++) bursts.push_back(static_cast<uint16_t>(t + k));  // flams: 4 hits a tick apart
                uint32_t rng = 12345u + pc + 31u * grid + 977u * measure;
                for (uint16_t t = 0; t < song; t++) {
                    rng = rng * 1664525u + 1013904223u;
                    if ((rng >> 28) == 0) random.push_back(t);
                }
                simulate(grid16, song, g, off, bar, what);
                simulate(random, song, g, off, bar, what);
                simulate(bursts, song, g, off, bar, what);
            }
        }
    }
    std::printf("%s: %ld checks, %d failures\n", failures ? "FAILED" : "OK", checks, failures);
    return failures ? 1 : 0;
}
