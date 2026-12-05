// Host unit tests for the DRUM SYNTH (v2.10): Core/Library/Global/DrumVoice.h through the synth
// voice (SynthVoice.h), as the device plays it.
//
//   g++ -std=c++17 -Wall -Wextra -Werror -I"../Drumboy-Pro-App-H723/Core/Library/Global" test_drum_voice.cpp -o test_drum_voice && ./test_drum_voice
//   Add -DDRUM_REPORT to print the level of every model (for balancing kModelGain).

#include <cmath>
#include <cstdio>
#include <cstring>
#include <vector>

#include "SynthPresets.h"
#include "SynthVoice.h"

using namespace synth;

static int failures = 0;
static int checks = 0;

#define CHECK(cond, ...)                                     \
    do {                                                     \
        checks++;                                            \
        if (!(cond)) {                                       \
            failures++;                                      \
            std::printf("FAIL %s:%d  ", __FILE__, __LINE__); \
            std::printf(__VA_ARGS__);                        \
            std::printf("\n");                               \
        }                                                    \
    } while (0)

constexpr float kFs = 44099.0f;
constexpr uint16_t kBlock = 32;

// A drum sound: the model with its own A/B/C defaults, the filter wide open.
static Params drumSound(uint8_t model) {
    Params p;
    p.wave = static_cast<uint8_t>(kDrumFirst + model);
    p.cutoff = 100;
    p.resonance = 0;
    p.envAmount = 0;
    p.drive = 0;
    p.drum.a = drum::kModels[model].def[0];
    p.drum.b = drum::kModels[model].def[1];
    p.drum.c = drum::kModels[model].def[2];
    return p;
}

static NoteOn hit(float velocity = 1.0f, float noteRatio = 1.0f) {
    NoteOn n;
    n.increment = noteRatio * kC4Hz / kFs;
    n.gain = 1.0f;
    n.velocity = velocity;
    n.gateSamples = 2000;
    return n;
}

struct Result {
    std::vector<float> s;
    bool ended = false;
    uint32_t endSample = 0;
    bool finite = true;
    float peak = 0.0f;
};

static Result play(const Params& p, const NoteOn& n, float seconds, Voice* keep = nullptr) {
    Voice local;
    Voice& v = keep ? *keep : local;
    start(v, n);
    Result r;
    float buf[kBlock];
    const uint32_t blocks = static_cast<uint32_t>(seconds * kFs / kBlock);
    for (uint32_t b = 0; b < blocks; b++) {
        const uint8_t ev = render(v, p, buf, kBlock, kFs);
        for (uint16_t i = 0; i < kBlock; i++) {
            if (!std::isfinite(buf[i])) r.finite = false;
            r.peak = std::fmax(r.peak, std::fabs(buf[i]));
            r.s.push_back(buf[i]);
        }
        if ((ev & kVoiceEnded) && !r.ended) {
            r.ended = true;
            r.endSample = (b + 1) * kBlock;
        }
    }
    return r;
}

static float rms(const std::vector<float>& s, size_t from, size_t to) {
    double sum = 0.0;
    if (to > s.size()) to = s.size();
    for (size_t i = from; i < to; i++) sum += static_cast<double>(s[i]) * s[i];
    return (to > from) ? static_cast<float>(std::sqrt(sum / static_cast<double>(to - from))) : 0.0f;
}

// How bright a sound is: level of its first difference relative to its level (higher = more treble).
static float brightness(const std::vector<float>& s, size_t to) {
    double d = 0.0, e = 0.0;
    for (size_t i = 1; i < to && i < s.size(); i++) {
        d += static_cast<double>(s[i] - s[i - 1]) * (s[i] - s[i - 1]);
        e += static_cast<double>(s[i]) * s[i];
    }
    return (e > 0.0) ? static_cast<float>(std::sqrt(d / e)) : 0.0f;
}

// Dominant frequency by counting rising zero crossings in a window.
static float zeroCrossHz(const std::vector<float>& s, size_t from, size_t to) {
    int crossings = 0;
    for (size_t i = from + 1; i < to && i < s.size(); i++) {
        if (s[i - 1] <= 0.0f && s[i] > 0.0f) crossings++;
    }
    return static_cast<float>(crossings) * kFs / static_cast<float>(to - from);
}

static void testEveryModelPlaysAndEnds() {
    for (uint8_t m = 0; m < drum::kModelCount; m++) {
        const Params p = drumSound(m);
        const Result r = play(p, hit(), 12.0f);
        const float loud = rms(r.s, 0, static_cast<size_t>(0.05f * kFs));
        CHECK(r.finite, "%s: not finite", drum::kModels[m].name);
        CHECK(r.peak < 2.0f, "%s: peak %.2f", drum::kModels[m].name, r.peak);
        CHECK(loud > 0.03f, "%s: too quiet (rms %.3f)", drum::kModels[m].name, loud);
        CHECK(r.ended, "%s: never ended", drum::kModels[m].name);
        CHECK(std::fabs(r.s[0]) < 0.35f, "%s: first sample jumps (%.2f)", drum::kModels[m].name, r.s[0]);
#ifdef DRUM_REPORT
        std::printf("%-8s peak %.2f  rms50ms %.3f  ends %.2f s\n", drum::kModels[m].name, r.peak, loud, r.endSample / kFs);
#endif
    }
}

static void testExtremesStayBounded() {
    // Every model at the corners of all knobs, with filter resonance and drive: never NaN or huge.
    const uint8_t corners[2] = {0, 100};
    for (uint8_t m = 0; m < drum::kModelCount; m++) {
        for (int mask = 0; mask < 128; mask += 13) {
            Params p = drumSound(m);
            p.drum.tune = corners[mask & 1];
            p.drum.decay = corners[(mask >> 1) & 1];
            p.drum.tone = corners[(mask >> 2) & 1];
            p.drum.snap = corners[(mask >> 3) & 1];
            p.drum.a = corners[(mask >> 4) & 1];
            p.drum.b = corners[(mask >> 5) & 1];
            p.drum.c = corners[(mask >> 6) & 1];
            p.drum.variance = 100;
            p.resonance = (mask & 2) ? 100 : 0;
            p.drive = (mask & 4) ? 100 : 0;
            for (float note : {0.25f, 8.0f}) {
                const Result r = play(p, hit(1.0f, note), 30.0f);
                CHECK(r.finite, "%s mask %d note %.2f: not finite", drum::kModels[m].name, mask, note);
                CHECK(r.peak < 4.0f, "%s mask %d note %.2f: peak %.2f", drum::kModels[m].name, mask, note, r.peak);
                CHECK(r.ended, "%s mask %d note %.2f: never ended", drum::kModels[m].name, mask, note);
            }
        }
    }
}

static void testTuneAndNoteMovePitch() {
    // A long, clean tom: TUNE up 25 steps (12 semitones) and an octave higher note double the pitch.
    Params p = drumSound(drum::kTom);
    p.drum.a = 0;  // no sweep
    p.drum.tone = 0;
    p.drum.snap = 0;
    p.drum.c = 0;
    p.drum.decay = 100;
    const size_t a = static_cast<size_t>(0.05f * kFs), b = static_cast<size_t>(0.35f * kFs);
    const float base = zeroCrossHz(play(p, hit(), 0.4f).s, a, b);
    CHECK(std::fabs(base - drum::kBaseHz[drum::kTom]) < 6.0f, "tom at %.1f Hz", base);
    const float octave = zeroCrossHz(play(p, hit(1.0f, 2.0f), 0.4f).s, a, b);
    CHECK(std::fabs(octave - (2.0f * base)) < 8.0f, "note octave %.1f vs %.1f", octave, base);
    p.drum.tune = 75;
    const float tuned = zeroCrossHz(play(p, hit(), 0.4f).s, a, b);
    CHECK(std::fabs(tuned - (2.0f * base)) < 8.0f, "tune +12: %.1f vs %.1f", tuned, base);
}

static void testKickSweepFalls() {
    Params p = drumSound(drum::kKick);
    p.drum.a = 100;
    p.drum.b = 40;
    p.drum.snap = 0;
    p.drum.tone = 0;
    p.drum.c = 0;
    p.drum.decay = 80;
    const Result r = play(p, hit(), 0.6f);
    const float early = zeroCrossHz(r.s, 0, static_cast<size_t>(0.01f * kFs));
    const float late = zeroCrossHz(r.s, static_cast<size_t>(0.3f * kFs), static_cast<size_t>(0.55f * kFs));
    CHECK(early > 3.0f * late, "kick sweep: early %.0f Hz, late %.0f Hz", early, late);
    CHECK(std::fabs(late - drum::kBaseHz[drum::kKick]) < 8.0f, "kick settles at %.1f Hz", late);
}

static void testDecayLengthens() {
    for (uint8_t m = 0; m < drum::kModelCount; m++) {
        Params p = drumSound(m);
        p.drum.decay = 10;
        const Result shortHit = play(p, hit(), 30.0f);
        p.drum.decay = 90;
        const Result longHit = play(p, hit(), 30.0f);
        CHECK(longHit.endSample > shortHit.endSample, "%s: decay 90 (%u) not longer than 10 (%u)", drum::kModels[m].name,
              static_cast<unsigned>(longHit.endSample), static_cast<unsigned>(shortHit.endSample));
    }
}

static void testVarianceAndAccent() {
    // VARIANCE 0: every hit the same; VARIANCE 100: they differ.
    Params p = drumSound(drum::kSnare);
    Voice v;
    const Result a1 = play(p, hit(), 0.2f, &v);
    const Result a2 = play(p, hit(), 0.2f, &v);
    const float d0 = std::fabs(rms(a1.s, 0, 4000) - rms(a2.s, 0, 4000));
    p.drum.variance = 100;
    float spread = 0.0f;
    float last = -1.0f;
    for (int i = 0; i < 8; i++) {
        const float r = rms(play(p, hit(), 0.2f, &v).s, 0, 4000);
        if (last >= 0.0f) spread = std::fmax(spread, std::fabs(r - last));
        last = r;
    }
    CHECK(spread > d0 + 0.005f, "variance: spread %.4f vs %.4f", spread, d0);

    // ACCENT 100: a GHOST hit (same gain) is darker than a FLAT one; ACCENT 0: the same.
    Params h = drumSound(drum::kSnare);
    h.drum.accent = 100;
    const float flat = brightness(play(h, hit(1.0f), 0.1f).s, 3000);
    const float ghost = brightness(play(h, hit(0.5f), 0.1f).s, 3000);
    CHECK(ghost < flat * 0.9f, "accent: ghost %.3f flat %.3f", ghost, flat);
    h.drum.accent = 0;
    const float flat0 = brightness(play(h, hit(1.0f), 0.1f).s, 3000);
    const float ghost0 = brightness(play(h, hit(0.5f), 0.1f).s, 3000);
    CHECK(std::fabs(ghost0 - flat0) < flat0 * 0.15f, "accent 0: ghost %.3f flat %.3f", ghost0, flat0);
}

static void testChokeSilences() {
    Params p = drumSound(drum::kHat);
    p.drum.decay = 100;  // open hat
    Voice v;
    start(v, hit());
    float buf[kBlock];
    for (int b = 0; b < 100; b++) render(v, p, buf, kBlock, kFs);
    v.drum.choked = true;
    bool ended = false;
    for (int b = 0; b < 400 && !ended; b++) ended = (render(v, p, buf, kBlock, kFs) & kVoiceEnded) != 0;
    CHECK(ended, "choked hat should end within ~0.3 s");
}

static void testRetriggerHasNoJump() {
    // A new hit while the last one rings: no step bigger than the signal itself makes.
    Params p = drumSound(drum::kKick);
    p.drum.snap = 0;
    Voice v;
    start(v, hit());
    float buf[kBlock];
    float prev = 0.0f;
    float maxStep = 0.0f;
    for (int b = 0; b < 300; b++) {
        if (b == 137) start(v, hit());
        render(v, p, buf, kBlock, kFs);
        for (float x : buf) {
            if (b >= 136 && b <= 139) maxStep = std::fmax(maxStep, std::fabs(x - prev));
            prev = x;
        }
    }
    CHECK(maxStep < 0.2f, "retrigger step %.3f", maxStep);
}

static void testStorage() {
    Params p = drumSound(drum::kCowbell);
    p.drum = {11, 22, 33, 44, 55, 66, 77, 88, 3, 99};
    uint8_t d[kDrumSize];
    packDrum(p, d);
    const Params q = unpackDrum(Params{}, d);
    CHECK(std::memcmp(&q.drum, &p.drum, sizeof(p.drum)) == 0, "drum block round trip");
    uint8_t bad[kDrumSize] = {200, 200, 200, 200, 200, 200, 200, 200, 200, 200};
    const Params s = unpackDrum(Params{}, bad);
    CHECK(s.drum.tune == 100 && s.drum.choke == 0, "damaged drum block sanitized");
    // A drum WAVE survives the main block; an unknown wave becomes SAW.
    uint8_t main[kPackedSize];
    pack(p, main);
    CHECK(unpack(main, kPackedSize).wave == p.wave, "drum wave stored");
    main[0] = kWaveCount;
    CHECK(unpack(main, kPackedSize).wave == kSaw, "unknown wave -> SAW");
    // The drum values make a different sound.
    Params a = drumSound(drum::kKick), b = a;
    b.drum.tune = 60;
    CHECK(!sameSound(a, b), "drum tune counts in sameSound");
}

static void testPresetsAndRandom() {
    int drums = 0;
    const char* previous = nullptr;
    for (uint8_t i = 0; i < kFactoryPresetCount; i++) {
        const Params& p = kFactoryPresets[i].params;
        if (!isDrum(p.wave)) {
            CHECK(drums == 0, "drum presets come after all synth presets (%s)", kFactoryPresets[i].name);
            continue;
        }
        drums++;
        if (previous != nullptr) CHECK(std::strcmp(previous, kFactoryPresets[i].name) < 0, "drum presets sorted: %s", kFactoryPresets[i].name);
        previous = kFactoryPresets[i].name;
        CHECK(std::strlen(kFactoryPresets[i].name) <= 10, "name too long: %s", kFactoryPresets[i].name);
        const Result r = play(p, hit(), 25.0f);
        CHECK(r.finite && r.ended && r.peak < 2.5f, "preset %s: finite %d ended %d peak %.2f", kFactoryPresets[i].name, r.finite, r.ended, r.peak);
        CHECK(rms(r.s, 0, 2000) > 0.02f, "preset %s too quiet", kFactoryPresets[i].name);
    }
    CHECK(drums >= 20, "drum presets: %d", drums);
    uint32_t seed = 1234;
    for (int i = 0; i < 60; i++) {
        Params p = randomDrum(seed, static_cast<uint8_t>(i % drum::kModelCount));
        CHECK(isDrum(p.wave), "random drum is a drum");
        const Result r = play(p, hit(), 25.0f);
        CHECK(r.finite && r.ended && r.peak < 2.5f && rms(r.s, 0, 2000) > 0.01f, "random drum %d (%s): ended %d peak %.2f", i,
              drum::kModels[drumModel(p.wave)].name, r.ended, r.peak);
        Params m = p;
        mutateSound(m, seed);
        CHECK(isDrum(m.wave), "a drum variation stays a drum");
        CHECK(!isDrum(randomSound(seed).wave), "random synth sound is never a drum");
    }
}

int main() {
    testEveryModelPlaysAndEnds();
    testExtremesStayBounded();
    testTuneAndNoteMovePitch();
    testKickSweepFalls();
    testDecayLengthens();
    testVarianceAndAccent();
    testChokeSilences();
    testRetriggerHasNoJump();
    testStorage();
    testPresetsAndRandom();
    std::printf("%s: %d checks, %d failures\n", failures ? "FAILED" : "OK", checks, failures);
    return failures ? 1 : 0;
}
