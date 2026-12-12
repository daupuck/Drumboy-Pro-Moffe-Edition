// Host tests for the v2.11 PLUCK string (Global/PluckVoice.h) and its place in the synth voice.
//
//   g++ -std=c++17 -Wall -Wextra -Werror -I"../Drumboy-Pro-App-H723/Core/Library/Global" test_pluck.cpp -o test_pluck && ./test_pluck
//
// Checks: in tune (autocorrelation pitch) from 41 Hz to 1.8 kHz for every BRIGHT; rings about as
// long as SUSTAIN says; never blows up or produces NaN; as loud as the saw; a SYNTH voice with
// WAVE = PLUCK plays, ends and keeps its delay line; SLIDE does not pick again; without a delay
// line it falls back to a sound; the WAVE knob order; the factory PLUCK presets.

#include <cmath>
#include <cstdio>
#include <cstring>
#include <vector>

#include "SynthPresets.h"
#include "SynthVoice.h"

static int failures = 0;
static long checks = 0;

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

constexpr float kSr = 44100.0f;
static float bufA[pluck::kBufferSize];

// Pitch by autocorrelation with parabolic refinement, searching periods near the expected one.
static float measureHz(const std::vector<float>& x, float expectHz) {
    const int n = static_cast<int>(x.size());
    const float p0 = kSr / expectHz;
    const int lo = static_cast<int>(p0 * 0.8f), hi = static_cast<int>(p0 * 1.25f) + 2;
    const int len = n - hi - 1;
    std::vector<double> r(static_cast<size_t>(hi + 2), 0.0);
    for (int lag = lo - 1; lag <= hi + 1; lag++) {
        double s = 0.0;
        for (int i = 0; i < len; i++) s += static_cast<double>(x[i]) * x[i + lag];
        r[static_cast<size_t>(lag)] = s;
    }
    int best = lo;
    for (int lag = lo; lag <= hi; lag++) {
        if (r[static_cast<size_t>(lag)] > r[static_cast<size_t>(best)]) best = lag;
    }
    const double a = r[static_cast<size_t>(best - 1)], b = r[static_cast<size_t>(best)], c = r[static_cast<size_t>(best + 1)];
    const double den = a - 2.0 * b + c;
    const double shift = (den != 0.0) ? 0.5 * (a - c) / den : 0.0;
    return static_cast<float>(kSr / (best + shift));
}

static std::vector<float> renderString(float hz, uint8_t bright, uint8_t sustain, uint8_t pickIndex, int samples) {
    std::memset(bufA, 0, sizeof(bufA));
    pluck::State st;
    st.buf = bufA;
    const float period = pluck::period(hz / kSr);
    pluck::pick(st, period, bright, pickIndex, 1.0f, 12345u);
    const float a = pluck::loopCoef(bright);
    const float g = pluck::loopGain(pluck::sustainSeconds(sustain), period, kSr);
    std::vector<float> out(static_cast<size_t>(samples));
    for (int i = 0; i < samples; i++) out[static_cast<size_t>(i)] = pluck::tick(st, period, g, a);
    return out;
}

static float rms(const std::vector<float>& x, size_t from, size_t count) {
    double s = 0.0;
    for (size_t i = from; (i < from + count) && (i < x.size()); i++) s += static_cast<double>(x[i]) * x[i];
    return static_cast<float>(std::sqrt(s / static_cast<double>(count)));
}

static float cents(float a, float b) { return 1200.0f * std::log2(a / b); }

int main() {
    // 1. IN TUNE
    const float notes[] = {41.2f, 55.0f, 110.0f, 196.0f, 261.6f, 440.0f, 659.3f, 880.0f, 1318.5f, 1760.0f};
    const uint8_t brights[] = {0, 30, 60, 100};
    float worst = 0.0f;
    for (float hz : notes) {
        for (uint8_t br : brights) {
            const auto x = renderString(hz, br, 80, 1, 12000);
            std::vector<float> tail(x.begin() + 3000, x.end());
            const float got = measureHz(tail, hz);
            const float c = cents(got, hz);
            if (std::fabs(c) > std::fabs(worst)) worst = c;
            const float limit = (hz > 1000.0f) ? 15.0f : 6.0f;  // linear interpolation flattens the top a little
            CHECK(std::fabs(c) < limit, "%.1f Hz BRIGHT %u: measured %.2f Hz (%.1f cents)", hz, br, got, c);
        }
    }
    std::printf("worst tuning error %.2f cents\n", worst);

    // 2. RING TIME: about -60 dB after SUSTAIN seconds (BRIGHT 100: no extra loop damping)
    for (uint8_t sus : {10, 40, 70}) {
        const float secs = pluck::sustainSeconds(sus);
        const int n = static_cast<int>(secs * kSr) + 4000;
        const auto x = renderString(220.0f, 100, sus, 1, n);
        const float start = rms(x, 400, 2000);
        const float end = rms(x, static_cast<size_t>(secs * kSr) - 1000, 2000);
        const float db = 20.0f * std::log10(end / start);
        CHECK((db < -45.0f) && (db > -75.0f), "SUSTAIN %u (%.2f s): %.1f dB at the ring time", sus, secs, db);
    }
    CHECK(pluck::sustainSeconds(0) > 0.14f && pluck::sustainSeconds(100) > 11.0f, "SUSTAIN range 0.15 .. 12 s");
    // BRIGHT 0 is duller than BRIGHT 100, more so as the note rings (the loop damps the overtones)
    {
        auto brightness = [](const std::vector<float>& x, size_t from) {
            double d = 0.0, e = 0.0;
            for (size_t i = from; i < from + 3000; i++) {
                d += static_cast<double>(x[i] - x[i - 1]) * (x[i] - x[i - 1]);
                e += static_cast<double>(x[i]) * x[i];
            }
            return static_cast<float>(std::sqrt(d / (e + 1e-12)));
        };
        const auto dark = renderString(220.0f, 0, 60, 1, 30000), bright = renderString(220.0f, 100, 60, 1, 30000);
        CHECK(brightness(dark, 400) < brightness(bright, 400) * 0.7f, "BRIGHT 0 starts duller");
        CHECK(brightness(dark, 20000) < brightness(dark, 400) * 0.7f, "a dark string mellows as it rings");
    }

    // 3. BOUNDED, FINITE for every BRIGHT / SUSTAIN / PICK at extreme notes
    for (float hz : {21.0f, 30.0f, 4000.0f, 12000.0f}) {
        for (uint8_t br = 0; br <= 100; br += 25) {
            for (uint8_t sus = 0; sus <= 100; sus += 50) {
                for (uint8_t pk = 0; pk < 16; pk += 5) {
                    const auto x = renderString(hz, br, sus, pk, 6000);
                    float peak = 0.0f;
                    bool finite = true;
                    for (float v : x) {
                        if (!std::isfinite(v)) finite = false;
                        peak = std::fmax(peak, std::fabs(v));
                    }
                    CHECK(finite && (peak < 2.5f), "%.0f Hz B%u S%u P%u: peak %.2f", hz, br, sus, pk, peak);
                }
            }
        }
    }

    // 4. SYNTH VOICE: plays, about as loud as the saw, ends, keeps its delay line
    {
        synth::Params p = synth::kFactoryPresets[0].params;
        p = synth::Params{};
        p.cutoff = 100;
        p.envAmount = 0;
        p.resonance = 0;
        p.drive = 0;
        p.attack = 0;
        p.sustain = 100;
        p.release = 30;
        p.gate = 100;
        auto play = [&](uint8_t wave, float* buf, float& level, bool& ended) {
            synth::Voice v;
            v.pluck.buf = buf;
            synth::Params q = p;
            q.wave = wave;
            q.fmAmount = 70;
            q.fmDecay = 50;
            synth::NoteOn n;
            n.increment = 220.0f / kSr;
            n.gain = 1.0f;
            n.gateSamples = 8000;
            synth::start(v, n);
            float block[32];
            double s = 0.0;
            int count = 0;
            ended = false;
            for (int b = 0; b < 3000; b++) {
                const uint8_t ev = synth::render(v, q, block, 32, kSr);
                for (float y : block) {
                    if (b < 200) {
                        s += static_cast<double>(y) * y;
                        count++;
                    }
                    CHECK(std::isfinite(y), "voice output finite");
                }
                if (ev & synth::kVoiceEnded) {
                    ended = true;
                    break;
                }
            }
            level = static_cast<float>(std::sqrt(s / count));
            if (buf != nullptr) CHECK(v.pluck.buf == buf, "the delay line stays attached after the note");
        };
        std::memset(bufA, 0, sizeof(bufA));
        float lp = 0.0f, ls = 0.0f, lf = 0.0f;
        bool ep = false, es = false, ef = false;
        play(synth::kPluck, bufA, lp, ep);
        play(synth::kSaw, nullptr, ls, es);
        play(synth::kPluck, nullptr, lf, ef);
        std::printf("level: pluck %.3f, saw %.3f\n", lp, ls);
        CHECK((lp > ls * 0.5f) && (lp < ls * 2.0f), "PLUCK about as loud as the saw (%.3f vs %.3f)", lp, ls);
        CHECK(ep && es, "the notes end");
        CHECK(lf > 0.01f, "without a delay line PLUCK still sounds (saw)");

        // stop() keeps the line
        synth::Voice v;
        v.pluck.buf = bufA;
        synth::stop(v);
        CHECK(v.pluck.buf == bufA, "stop() keeps the delay line");

        // SLIDE: a legato note glides the string, no new pick
        synth::Voice w;
        w.pluck.buf = bufA;
        synth::Params q = p;
        q.wave = synth::kPluck;
        synth::NoteOn n;
        n.increment = 220.0f / kSr;
        n.gain = 1.0f;
        n.gateSamples = 20000;
        synth::start(w, n);
        float block[32];
        for (int b = 0; b < 300; b++) synth::render(w, q, block, 32, kSr);
        CHECK(w.pluck.burstLeft == 0, "the pick burst is over after a period");
        n.legato = true;
        n.increment = 330.0f / kSr;
        synth::start(w, n);
        synth::render(w, q, block, 32, kSr);
        CHECK(w.pluck.burstLeft == 0, "SLIDE does not pick again");
        n.legato = false;
        synth::start(w, n);
        synth::render(w, q, block, 32, kSr);
        CHECK(w.pluck.burstLeft > 0, "a new note picks again");
    }

    // 5. WAVE KNOB ORDER, FAMILIES
    CHECK(!synth::isDrum(synth::kPluck), "PLUCK is not a drum");
    CHECK(synth::isDrum(synth::kDrumFirst) && synth::isDrum(synth::kPluck - 1), "the drums stay drums");
    CHECK(synth::waveStep(synth::kFold, true) == synth::kPluck, "FOLD -> PLUCK");
    CHECK(synth::waveStep(synth::kPluck, true) == synth::kDrumFirst, "PLUCK -> KICK");
    CHECK(synth::waveStep(synth::kDrumFirst, false) == synth::kPluck, "KICK -> PLUCK");
    CHECK(synth::waveStep(synth::kSaw, false) == synth::kSaw, "SAW stays at the bottom");
    CHECK(synth::waveStep(synth::kDrumFirst + 9, true) == synth::kDrumFirst + 9, "ZAP stays at the top");
    {
        // every wave is reached exactly once going up from SAW
        uint8_t w = synth::kSaw, seen = 1;
        bool hit[synth::kWaveCount] = {};
        hit[w] = true;
        for (int i = 0; i < 40; i++) {
            const uint8_t n = synth::waveStep(w, true);
            if (n == w) break;
            CHECK(!hit[n], "wave %u reached twice", n);
            hit[n] = true;
            seen++;
            w = n;
        }
        CHECK(seen == synth::kWaveCount, "the knob reaches every wave (%u of %u)", seen, synth::kWaveCount);
    }
    CHECK(std::strcmp(synth::kWaveNames[synth::kPluck], "PLUCK") == 0, "name");

    // 6. PRESETS
    int plucks = 0;
    for (const auto& pr : synth::kFactoryPresets) {
        if (pr.params.wave != synth::kPluck) continue;
        plucks++;
        CHECK(std::strlen(pr.name) <= 10, "%s: name too long", pr.name);
        const synth::Params s = synth::sanitize(pr.params);
        CHECK(std::memcmp(&s, &pr.params, sizeof(s)) == 0, "%s sanitizes to itself", pr.name);
        CHECK(pr.params.sustain == 100 && pr.params.release >= 50, "%s rings (AMP)", pr.name);
    }
    CHECK(plucks >= 5, "PLUCK presets: %d", plucks);
    // random plucks sometimes become strings
    int strings = 0;
    for (uint32_t seed = 1; seed < 400; seed++) {
        uint32_t s = seed;
        const synth::Params r = synth::randomSound(s);
        if (r.wave == synth::kPluck) strings++;
    }
    CHECK(strings > 0, "random sounds include PLUCK strings (%d of 399)", strings);

    // 7. RING and FOLD (v2.11): shapes, bounded, no DC, about as loud as the saw
    {
        CHECK(std::fabs(synth::ringShape(0.13f, 3, 0.0f) - synth::oscillator(synth::kSine, 0.13f, 0.0f)) < 1e-6f, "RING depth 0 = sine");
        float maxDiff = 0.0f;
        for (int i = 0; i < 100; i++) {
            const float t = i / 100.0f;
            maxDiff = std::fmax(maxDiff, std::fabs(synth::foldShape(t, 0, 1.0f) - std::sin(1.5707963f * synth::oscillator(synth::kSine, t, 0.0f))));
        }
        CHECK(maxDiff < 0.01f, "FOLD 0 = sin(pi/2 sin): %.4f", maxDiff);
        for (uint8_t wave : {synth::kRing, synth::kFold}) {
            for (uint8_t amount : {0, 50, 100}) {
                for (uint8_t ratio : {0, 6, 15}) {
                    synth::Params q{};
                    q.wave = wave;
                    q.cutoff = 100;
                    q.envAmount = 0;
                    q.resonance = 0;
                    q.drive = 0;
                    q.attack = 0;
                    q.sustain = 100;
                    q.gate = 100;
                    q.fmAmount = amount;
                    q.fmRatio = ratio;
                    q.fmDecay = 100;
                    synth::Voice v;
                    synth::NoteOn n;
                    n.increment = 110.0f / kSr;
                    n.gain = 1.0f;
                    n.gateSamples = 40000;
                    synth::start(v, n);
                    float block[32];
                    double sum = 0.0, sq = 0.0;
                    int cnt = 0;
                    float peak = 0.0f;
                    bool finite = true;
                    for (int b = 0; b < 1000; b++) {
                        synth::render(v, q, block, 32, kSr);
                        for (float y : block) {
                            if (!std::isfinite(y)) finite = false;
                            peak = std::fmax(peak, std::fabs(y));
                            if (b >= 200) {
                                sum += y;
                                sq += static_cast<double>(y) * y;
                                cnt++;
                            }
                        }
                    }
                    // (the ladder input soft clip adds a little DC to tilted waves, as for any synth wave)
                    const double mean = sum / cnt, level = std::sqrt(sq / cnt);
                    CHECK(finite && peak < 2.0f, "%s A%u R%u: peak %.2f", synth::kWaveNames[wave], amount, ratio, peak);
                    CHECK(std::fabs(mean) < 0.06, "%s A%u R%u: DC %.3f", synth::kWaveNames[wave], amount, ratio, mean);
                    CHECK(level > 0.08 && level < 0.8, "%s A%u R%u: level %.3f", synth::kWaveNames[wave], amount, ratio, level);
                }
            }
        }
        auto bright = [](float drive) {
            double d = 0.0, e = 0.0;
            float prev = synth::foldShape(0.0f, 0, drive);
            for (int i = 1; i <= 2000; i++) {
                const float y = synth::foldShape(i / 2000.0f, 0, drive);
                d += (y - prev) * (y - prev);
                e += y * y;
                prev = y;
            }
            return d / e;
        };
        CHECK(bright(synth::foldDriveFor(100)) > bright(synth::foldDriveFor(0)) * 4.0, "FOLD adds overtones");
        CHECK(synth::usesModKnobs(synth::kRing) && synth::usesModKnobs(synth::kFold) && !synth::usesModKnobs(synth::kSaw), "MOD knobs");
        CHECK(synth::waveStep(synth::kFm, true) == synth::kRing && synth::waveStep(synth::kRing, true) == synth::kFold &&
                  synth::waveStep(synth::kFold, true) == synth::kPluck, "FM -> RING -> FOLD -> PLUCK");
    }

    std::printf("%s: %ld checks, %d failures\n", failures ? "FAILED" : "OK", checks, failures);
    return failures ? 1 : 0;
}
