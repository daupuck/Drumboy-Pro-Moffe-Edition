#ifndef __DRUM_VOICE_H
#define __DRUM_VOICE_H

// DRUM SYNTH (v2.10): ten synthesized drum models for SYNTH layers, chosen with WAVE (after FM).
// No hardware, HAL or Controller dependencies: the same code runs in the audio interrupt and in
// the host unit test (02 Software/Tests/test_drum_voice.cpp).
//
// Every model has the same four main knobs (DRUM page) and three of its own (SHAPE page):
//   TUNE   pitch around the model's natural tuning (+-24 semitones); the beat's NOTE moves it too,
//          so the NOTE page plays tom and conga melodies
//   DECAY  length of the hit
//   TONE   brightness (harmonics of the body, colour of the noise)
//   SNAP   the click / crack at the start
//   A B C  the model's own character (names in kModels)
// plus, for all models: VARIANCE (every hit slightly different: human, alive hats), CHOKE (a hit
// silences the other layers of the same group: open hat cut by the closed hat) and ACCENT (how
// much a FLAT beat or a hard MIDI key is brighter and snappier than a GHOST beat).
//
// The voice then goes through the synth's filter, DRIVE and layer LFO (SynthVoice.h), so a
// drum can also be filtered, distorted and wobbled.
//
// Everything that depends on the knobs is computed once per hit (trigger); per sample it is a few
// oscillators, envelopes (one multiply each) and at most two state-variable filters.

#include <math.h>
#include <stdint.h>

namespace drum {

enum Model : uint8_t { kKick = 0, kSnare, kTom, kClap, kHat, kCymbal, kRim, kCowbell, kConga, kZap, kModelCount };

struct ModelInfo {
    const char* name;     // WAVE value (10 characters at most)
    const char* knob[3];  // headers of A, B, C on the SHAPE page
    uint8_t def[3];       // A, B, C of a fresh sound
};

inline constexpr ModelInfo kModels[kModelCount] = {
    {"KICK", {"PUNCH", "SWEEP TIME", "DIRT"}, {55, 30, 10}},
    {"SNARE", {"BODY", "WIRES", "RING"}, {55, 60, 30}},
    {"TOM", {"SWEEP", "SWEEP TIME", "SKIN"}, {40, 35, 15}},
    {"CLAP", {"SPREAD", "HANDS", "ROOM"}, {45, 50, 40}},
    {"HAT", {"METAL", "RING", "SPREAD"}, {65, 30, 0}},
    {"CYMBAL", {"METAL", "BELL", "SPREAD"}, {60, 25, 20}},
    {"RIM", {"WOOD", "RATTLE", "DIRT"}, {35, 20, 0}},
    {"COWBELL", {"CLANK", "RING", "INTERVAL"}, {50, 45, 50}},
    {"CONGA", {"BEND", "SLAP", "OVERTONE"}, {30, 35, 25}},
    {"ZAP", {"DEPTH", "SPEED", "GROWL"}, {70, 30, 0}},
};

constexpr uint8_t kChokeGroups = 4;  // CHOKE 0 = off, 1..4

// Natural pitch of each model (Hz) at TUNE 50 and note C4.
inline constexpr float kBaseHz[kModelCount] = {50.0f, 185.0f, 120.0f, 1100.0f, 330.0f, 270.0f, 1700.0f, 540.0f, 210.0f, 65.0f};

// Loudness trim so all models come out about equally loud.
inline constexpr float kModelGain[kModelCount] = {1.0f, 0.95f, 1.0f, 1.6f, 1.65f, 1.1f, 0.9f, 0.6f, 0.95f, 0.85f};

// The six square oscillators of a metal sound (classic analog hi-hat / cymbal ratios).
inline constexpr float kMetalRatios[6] = {1.0f, 1.4827f, 1.8003f, 2.5464f, 2.6303f, 3.8971f};
// How far SPREAD pushes each of them (an uneven pattern, so the chord gets dirtier, not shifted).
inline constexpr float kMetalSpread[6] = {0.0f, 0.11f, -0.07f, 0.19f, -0.13f, 0.27f};

// The drum part of a sound (Params::drum* in SynthVoice.h), 0..100 except choke.
struct Settings {
    uint8_t tune = 50;
    uint8_t decay = 50;
    uint8_t tone = 50;
    uint8_t snap = 40;
    uint8_t a = 50;
    uint8_t b = 50;
    uint8_t c = 50;
    uint8_t variance = 0;
    uint8_t choke = 0;
    uint8_t accent = 50;
};

// State-variable filter (topological, stable for any setting below Nyquist).
struct Svf {
    float s1 = 0.0f, s2 = 0.0f;
    float g = 0.0f, r2 = 1.0f, h = 1.0f;  // coefficients
};

inline void svfSet(Svf& f, float hz, float q, float sampleRate) {
    const float maxHz = sampleRate * 0.45f;
    if (!(hz > 10.0f)) hz = 10.0f;
    if (hz > maxHz) hz = maxHz;
    if (!(q > 0.3f)) q = 0.3f;
    f.g = tanf(3.14159265f * hz / sampleRate);
    f.r2 = 1.0f / q;  // 2R
    f.h = 1.0f / (1.0f + (f.r2 * f.g) + (f.g * f.g));
}

// One sample: returns band-pass; lp/hp out if wanted.
inline float svfTick(Svf& f, float x, float* lp = nullptr, float* hp = nullptr) {
    const float high = (x - ((f.r2 + f.g) * f.s1) - f.s2) * f.h;
    const float band = (f.g * high) + f.s1;
    f.s1 = (f.g * high) + band;
    const float low = (f.g * band) + f.s2;
    f.s2 = (f.g * band) + low;
    if (lp != nullptr) *lp = low;
    if (hp != nullptr) *hp = high;
    return band;
}

// sin(2 pi t) for a phase 0..1 (parabolic approximation as synth::oscillator(kSine), which is
// -cos; a quarter cycle later it is the sine, so a hit starts at zero and never clicks).
inline float sine(float t) {
    t += 0.25f;
    if (t >= 1.0f) t -= 1.0f;
    const float x = (t < 0.5f) ? ((4.0f * t) - 1.0f) : (3.0f - (4.0f * t));
    const float y = x * (2.0f - fabsf(x));
    return y * (0.775f + (0.225f * fabsf(y)));
}

inline float wrap(float t) { return t - floorf(t); }

inline float rnd(uint32_t& s) {  // [-1, 1)
    if (s == 0) s = 0x2545F491u;    // xorshift never leaves 0
    s ^= s << 13;
    s ^= s >> 17;
    s ^= s << 5;
    return (static_cast<float>(s >> 8) * (2.0f / 16777216.0f)) - 1.0f;
}

// Per-sample decay factor for a time constant in seconds.
inline float coef(float seconds, float sampleRate) {
    if (!(seconds > 0.00005f)) seconds = 0.00005f;
    return expf(-1.0f / (seconds * sampleRate));
}

// Gentle saturation, |y| < 1.
inline float sat(float x) { return x / sqrtf(1.0f + (x * x)); }

struct State {
    bool active = false;
    bool choked = false;
    uint8_t model = kKick;
    uint32_t rng = 0x2545F491u;
    // envelopes (current level, per-sample factor)
    float body = 0.0f, bodyK = 0.0f;
    float noise = 0.0f, noiseK = 0.0f;
    float click = 0.0f, clickK = 0.0f;
    float sweep = 0.0f, sweepK = 0.0f;  // pitch envelope 1 -> 0
    float tail = 0.0f, tailK = 0.0f;    // CLAP room, COWBELL / CYMBAL second stage
    // oscillators: phase and base increment (cycles per sample, before the pitch LFO)
    float ph[6] = {};
    float inc[6] = {};
    float pitchMul = 1.0f;  // the layer LFO on PITCH (set per block)
    float sweepAmt = 0.0f;  // how far above the base the sweep starts (ratio - 1)
    // mix levels and shapes, fixed per hit
    float bodyLvl = 1.0f, noiseLvl = 0.0f, clickLvl = 0.0f, tailLvl = 0.0f, mode2Lvl = 0.0f;
    float shape = 0.0f;  // TONE as waveshaping drive of the body
    float dirt = 0.0f;
    float fm = 0.0f;     // ZAP growl (feedback)
    float gain = 1.0f;
    float lastBody = 0.0f;
    float clickPrev = 0.0f;
    bool impulse = false;
    // CLAP bursts
    uint32_t burstLen = 0, burstLeft = 0;
    uint8_t burstsLeft = 0;
    // filters
    Svf f1, f2;
    // retrigger declick: the old output fades out instead of jumping
    float declick = 0.0f;
    float lastOut = 0.0f;
};

inline Settings sanitize(const Settings& in) {
    Settings s = in;
    uint8_t* v[9] = {&s.tune, &s.decay, &s.tone, &s.snap, &s.a, &s.b, &s.c, &s.variance, &s.accent};
    for (uint8_t* p : v) {
        if (*p > 100) *p = 100;
    }
    if (s.choke > kChokeGroups) s.choke = 0;
    return s;
}

// TUNE 0..100 -> ratio (50 = 1, 0.48 semitone per step).
inline float tuneRatio(uint8_t tune) { return exp2f((static_cast<float>(tune) - 50.0f) * (0.48f / 12.0f)); }

// Starts a hit. noteRatio: the beat's note relative to C4 (1 = C4); velocity 0.5 (GHOST) .. 1
// (FLAT / hardest key).
inline void trigger(State& st, uint8_t model, const Settings& raw, float noteRatio, float velocity, float sampleRate) {
    const Settings s = sanitize(raw);
    if (model >= kModelCount) model = kKick;
    st.declick = st.active ? st.lastOut : 0.0f;  // what was sounding fades out in ~1 ms

    // VARIANCE: four random offsets, each up to +-1 at VARIANCE 100.
    const float var = static_cast<float>(s.variance) / 100.0f;
    const float r1 = rnd(st.rng) * var, r2 = rnd(st.rng) * var, r3 = rnd(st.rng) * var, r4 = rnd(st.rng) * var;

    // ACCENT: a soft hit (velocity 0.5) gets darker and loses snap, as much as ACCENT says.
    float v = velocity;
    if (!(v >= 0.0f)) v = 1.0f;
    if (v > 1.0f) v = 1.0f;
    const float soft = (static_cast<float>(s.accent) / 100.0f) * (1.0f - v) * 2.0f;  // 0 .. 1

    if (!(noteRatio > 0.01f)) noteRatio = 1.0f;
    if (noteRatio > 16.0f) noteRatio = 16.0f;
    const float pitch = tuneRatio(s.tune) * noteRatio * exp2f(r1 * (1.0f / 12.0f));  // +-1 semitone variance
    float decay = static_cast<float>(s.decay) / 100.0f;
    decay *= 1.0f + (0.25f * r2);
    if (decay > 1.0f) decay = 1.0f;  // VARIANCE never goes past the longest DECAY
    float tone = (static_cast<float>(s.tone) / 100.0f) + (0.12f * r3) - (0.35f * soft);
    if (tone < 0.0f) tone = 0.0f;
    if (tone > 1.0f) tone = 1.0f;
    float snap = (static_cast<float>(s.snap) / 100.0f) * (1.0f - (0.6f * soft));
    const float a = static_cast<float>(s.a) / 100.0f;
    const float b = static_cast<float>(s.b) / 100.0f;
    const float c = static_cast<float>(s.c) / 100.0f;
    const float sr = sampleRate;
    const float base = kBaseHz[model] * pitch / sr;  // cycles per sample

    State n;  // fresh hit; keeps nothing but the random generator and the declick
    n.rng = st.rng;
    n.declick = st.declick;
    n.active = true;
    n.model = model;
    n.gain = kModelGain[model] * (1.0f + (0.2f * r4));
    n.click = 1.0f;
    n.clickK = coef(0.0012f, sr);
    n.clickLvl = snap;
    n.impulse = true;

    // Decay in seconds from 0..1 on an exponential scale.
    auto span = [](float x, float lo, float hi) { return lo * powf(hi / lo, x); };

    switch (model) {
        case kKick:
            n.inc[0] = base;
            n.sweepAmt = a * a * 14.0f;  // up to ~4 octaves above
            n.sweep = 1.0f;
            n.sweepK = coef(span(b, 0.004f, 0.12f), sr);
            n.body = 1.0f;
            n.bodyK = coef(span(decay, 0.05f, 2.2f), sr);
            n.shape = tone * tone * 4.0f;
            n.dirt = c;
            n.clickLvl = snap * 0.8f;
            break;
        case kSnare:
            n.inc[0] = base;
            n.inc[1] = base * (1.47f + (0.3f * c));  // RING moves the second mode out of tune
            n.sweepAmt = 0.4f;
            n.sweep = 1.0f;
            n.sweepK = coef(0.012f, sr);
            n.body = 1.0f;
            n.bodyK = coef(span(decay, 0.03f, 0.35f) * (0.6f + (0.6f * a)), sr);
            n.bodyLvl = 0.25f + (0.75f * a);
            n.mode2Lvl = 0.15f + (0.6f * c);
            n.noise = 1.0f;
            n.noiseK = coef(span(decay, 0.04f, 0.6f) * (0.5f + b), sr);
            n.noiseLvl = 0.15f + (0.85f * b);
            svfSet(n.f1, span(tone, 1800.0f, 9000.0f), 0.8f, sr);  // wires: band of the noise
            n.shape = tone * 0.8f;
            break;
        case kTom:
            n.inc[0] = base;
            n.sweepAmt = a * 1.2f;  // up to about an octave
            n.sweep = 1.0f;
            n.sweepK = coef(span(b, 0.01f, 0.3f), sr);
            n.body = 1.0f;
            n.bodyK = coef(span(decay, 0.08f, 1.8f), sr);
            n.shape = tone * tone * 2.5f;
            n.noise = 1.0f;
            n.noiseK = coef(0.03f + (0.05f * decay), sr);
            n.noiseLvl = c * 0.5f;
            svfSet(n.f1, base * sr * 6.0f, 0.7f, sr);  // skin noise around the drum's overtones
            break;
        case kClap: {
            n.bodyLvl = 0.0f;
            const uint8_t hands = static_cast<uint8_t>(2 + static_cast<uint8_t>(b * 4.0f + 0.5f));  // 2..6
            n.burstsLeft = hands;
            n.burstLen = static_cast<uint32_t>(span(a, 0.004f, 0.026f) * sr);
            n.burstLeft = n.burstLen;
            n.noise = 1.0f;
            n.noiseK = coef(0.0035f * (1.4f - (0.6f * snap)), sr);  // SNAP = sharper hands
            n.noiseLvl = 1.0f;
            n.tail = 0.0f;
            n.tailK = coef(span(decay, 0.06f, 1.2f), sr);
            n.tailLvl = 0.2f + (0.8f * c);
            svfSet(n.f1, kBaseHz[kClap] * pitch * exp2f((tone - 0.5f) * 1.6f), 1.6f, sr);
            svfSet(n.f2, kBaseHz[kClap] * pitch * exp2f((tone - 0.5f) * 1.6f) * 0.8f, 0.9f, sr);
            n.clickLvl = 0.0f;
            break;
        }
        case kHat:
        case kCymbal: {
            const bool hat = (model == kHat);
            for (uint8_t i = 0; i < 6; i++) n.inc[i] = base * kMetalRatios[i] * (1.0f + (c * kMetalSpread[i]));
            n.bodyLvl = 0.2f + (0.8f * a);  // METAL: squares vs noise
            n.noiseLvl = 1.1f - (0.9f * a);
            n.body = 1.0f;
            n.bodyK = hat ? coef(span(decay, 0.012f, 1.2f), sr) : coef(span(decay, 0.25f, 3.0f), sr);
            n.noise = 1.0f;
            n.noiseK = n.bodyK;
            const float centre = span(tone, hat ? 5000.0f : 3500.0f, hat ? 13000.0f : 11000.0f);
            svfSet(n.f1, centre, hat ? (0.7f + (b * 6.0f)) : 0.8f, sr);  // HAT: RING = resonance
            svfSet(n.f2, hat ? centre * 0.55f : 900.0f + (tone * 600.0f), hat ? 0.7f : 2.0f + (b * 4.0f), sr);
            if (!hat) {
                n.tail = 1.0f;  // CYMBAL: BELL, a ping around 1 kHz that rings shorter
                n.tailK = coef(span(decay, 0.15f, 2.0f), sr);
                n.tailLvl = b * 1.2f;
            }
            n.clickLvl = snap * 0.6f;
            break;
        }
        case kRim:
            n.inc[0] = base;
            n.inc[1] = base * 0.28f;  // WOOD: the low knock (about 480 Hz)
            n.body = 1.0f;
            n.bodyK = coef(span(decay, 0.006f, 0.12f), sr);
            n.mode2Lvl = a * 1.2f;
            n.tail = 1.0f;
            n.tailK = coef(span(decay, 0.012f, 0.2f), sr);
            n.noise = 1.0f;
            n.noiseK = coef(0.004f + (0.03f * b), sr);
            n.noiseLvl = b * 0.8f;
            svfSet(n.f1, span(tone, 2500.0f, 9000.0f), 1.2f, sr);
            n.dirt = c;
            n.clickLvl = 0.3f + (snap * 0.7f);
            break;
        case kCowbell:
            n.inc[0] = base;
            n.inc[1] = base * (1.25f + (0.5f * c));  // INTERVAL: 1.48 is the classic one (c = 0.46)
            n.body = 1.0f;
            n.bodyK = coef(0.012f, sr);  // CLANK: the loud start
            n.bodyLvl = a * 1.5f;
            n.tail = 1.0f;
            n.tailK = coef(span(decay, 0.05f, 1.2f), sr);
            n.tailLvl = 0.6f;
            svfSet(n.f1, base * sr * (1.6f + (tone * 1.6f)), 1.0f + (b * 6.0f), sr);
            n.clickLvl = snap * 0.5f;
            break;
        case kConga:
            n.inc[0] = base;
            n.inc[1] = base * 1.59f;  // OVERTONE: the membrane's second mode
            n.sweepAmt = -0.25f + (a * 1.0f);  // BEND: a short dip or rise into the note
            n.sweep = 1.0f;
            n.sweepK = coef(0.025f, sr);
            n.body = 1.0f;
            n.bodyK = coef(span(decay, 0.06f, 1.0f), sr);
            n.mode2Lvl = c * 0.7f;
            n.shape = tone * 1.5f;
            n.noise = 1.0f;
            n.noiseK = coef(0.012f, sr);
            n.noiseLvl = b * 1.2f;  // SLAP
            svfSet(n.f1, 1500.0f + (tone * 2500.0f), 1.0f, sr);
            break;
        case kZap:
        default:
            n.inc[0] = base;
            n.sweepAmt = exp2f(1.0f + (a * 6.0f)) - 1.0f;  // DEPTH: 1..7 octaves of fall
            n.sweep = 1.0f;
            n.sweepK = coef(span(b, 0.004f, 0.3f), sr);  // SPEED
            n.body = 1.0f;
            n.bodyK = coef(span(decay, 0.03f, 1.6f), sr);
            n.fm = c * 2.5f;  // GROWL: feedback FM
            n.shape = tone * 3.0f;
            n.clickLvl = snap * 0.4f;
            break;
    }
    st = n;
}

// Before each block: the layer LFO on PITCH; a choked voice dies away in a few ms.
inline void block(State& st, float pitchMul) {
    st.pitchMul = (pitchMul > 0.05f && pitchMul < 20.0f) ? pitchMul : 1.0f;
    if (st.choked) {
        st.body *= 0.8f;
        st.noise *= 0.8f;
        st.tail *= 0.8f;
        st.click *= 0.8f;
        st.burstsLeft = 0;
    }
}

// Waveshaper for TONE: more drive = more harmonics, the level stays about the same.
inline float shapeBody(float x, float drive) {
    if (drive <= 0.0f) return x;
    return sat(x * (1.0f + drive)) / sat(1.0f + drive);
}

inline float tick(State& st) {
    if (!st.active) return 0.0f;
    float out = 0.0f;

    // Transient: a one-sample impulse plus a ~1 ms burst of high noise.
    float click = 0.0f;
    if (st.click > 0.00001f) {
        if (st.clickLvl > 0.0f) {
            const float nz = rnd(st.rng);
            const float hp = nz - st.clickPrev;  // first difference: bright
            st.clickPrev = nz;
            click = ((st.impulse ? 1.0f : 0.0f) + (hp * 0.5f)) * st.click * st.clickLvl;
        }
        st.click *= st.clickK;
    } else {
        st.click = 0.0f;
    }
    st.impulse = false;

    const float pm = st.pitchMul;
    switch (st.model) {
        case kKick:
        case kTom:
        case kZap: {
            const float f = st.inc[0] * pm * (1.0f + (st.sweepAmt * st.sweep));
            st.sweep *= st.sweepK;
            float t = st.ph[0];
            if (st.fm > 0.0f) t = wrap(t + (st.lastBody * st.fm * 0.159f));
            float y = shapeBody(sine(t), st.shape) * st.body;
            st.lastBody = y;
            st.ph[0] = wrap(st.ph[0] + ((f < 0.45f) ? f : 0.45f));
            if (st.dirt > 0.0f) y = sat(y * (1.0f + (st.dirt * 8.0f))) * (1.0f - (0.3f * st.dirt));
            st.body *= st.bodyK;
            out = y;
            if (st.noiseLvl > 0.0f) {
                out += svfTick(st.f1, rnd(st.rng)) * st.noise * st.noiseLvl;
                st.noise *= st.noiseK;
            }
            break;
        }
        case kSnare:
        case kConga: {
            const float sw = 1.0f + (st.sweepAmt * st.sweep);
            st.sweep *= st.sweepK;
            const float f0 = st.inc[0] * pm * sw, f1 = st.inc[1] * pm * sw;
            float y = shapeBody(sine(st.ph[0]), st.shape) + (sine(st.ph[1]) * st.mode2Lvl);
            st.ph[0] = wrap(st.ph[0] + ((f0 < 0.45f) ? f0 : 0.45f));
            st.ph[1] = wrap(st.ph[1] + ((f1 < 0.45f) ? f1 : 0.45f));
            out = y * st.body * st.bodyLvl;
            st.body *= st.bodyK;
            const float bp = svfTick(st.f1, rnd(st.rng));
            out += bp * 1.6f * st.noise * st.noiseLvl;
            st.noise *= st.noiseK;
            break;
        }
        case kClap: {
            // Bursts: the noise envelope restarts every burstLen samples, then the room tail.
            if (st.burstsLeft > 0) {
                if (st.burstLeft == 0) {
                    st.burstsLeft--;
                    st.burstLeft = st.burstLen;
                    if (st.burstsLeft > 0) {
                        st.noise = 1.0f;
                    } else {
                        st.tail = 1.0f;  // the last hand opens the room
                        st.noise = 1.0f;
                    }
                } else {
                    st.burstLeft--;
                }
            }
            const float nz = rnd(st.rng);
            const float hands = svfTick(st.f1, nz) * st.noise;
            const float room = svfTick(st.f2, nz) * st.tail * st.tailLvl;
            st.noise *= st.noiseK;
            st.tail *= st.tailK;
            out = (hands * 2.2f) + (room * 1.4f);
            break;
        }
        case kHat:
        case kCymbal: {
            float metal = 0.0f;
            for (uint8_t i = 0; i < 6; i++) {
                metal += (st.ph[i] < 0.5f) ? 1.0f : -1.0f;
                const float f = st.inc[i] * pm;
                st.ph[i] = wrap(st.ph[i] + ((f < 0.45f) ? f : 0.45f));
            }
            const float x = (metal * (1.0f / 6.0f) * st.bodyLvl) + (rnd(st.rng) * 0.6f * st.noiseLvl);
            float hp = 0.0f;
            const float bp = svfTick(st.f1, x, nullptr, &hp);
            if (st.model == kHat) {
                float hp2 = 0.0f;
                svfTick(st.f2, bp + (hp * 0.5f), nullptr, &hp2);  // high-pass the band again: thin and crisp
                out = hp2 * 1.8f * st.body;
            } else {
                const float bell = svfTick(st.f2, x) * st.tail * st.tailLvl;
                out = ((bp + (hp * 0.6f)) * 1.3f * st.body) + (bell * 2.0f);
                st.tail *= st.tailK;
            }
            st.body *= st.bodyK;
            st.noise *= st.noiseK;  // (the noise rides on the body envelope; this only ends it)
            break;
        }
        case kRim: {
            const float f0 = st.inc[0] * pm, f1 = st.inc[1] * pm;
            float y = (sine(st.ph[0]) * st.body) + (sine(st.ph[1]) * st.tail * st.mode2Lvl);
            st.ph[0] = wrap(st.ph[0] + ((f0 < 0.45f) ? f0 : 0.45f));
            st.ph[1] = wrap(st.ph[1] + ((f1 < 0.45f) ? f1 : 0.45f));
            st.body *= st.bodyK;
            st.tail *= st.tailK;
            if (st.noiseLvl > 0.0f) {
                y += svfTick(st.f1, rnd(st.rng)) * st.noise * st.noiseLvl;
                st.noise *= st.noiseK;
            }
            if (st.dirt > 0.0f) y = sat(y * (1.0f + (st.dirt * 6.0f)));
            out = y;
            break;
        }
        case kCowbell:
        default: {
            const float f0 = st.inc[0] * pm, f1 = st.inc[1] * pm;
            const float sq = ((st.ph[0] < 0.5f) ? 0.5f : -0.5f) + ((st.ph[1] < 0.5f) ? 0.5f : -0.5f);
            st.ph[0] = wrap(st.ph[0] + ((f0 < 0.45f) ? f0 : 0.45f));
            st.ph[1] = wrap(st.ph[1] + ((f1 < 0.45f) ? f1 : 0.45f));
            const float env = (st.body * st.bodyLvl) + (st.tail * st.tailLvl);
            out = svfTick(st.f1, sq) * env * 1.6f;
            st.body *= st.bodyK;
            st.tail *= st.tailK;
            break;
        }
    }

    out = (out + click) * st.gain;
    // Retrigger declick: the previous hit's last value fades out over ~1 ms.
    if (st.declick != 0.0f) {
        out += st.declick;
        st.declick *= 0.975f;
        if (fabsf(st.declick) < 0.0001f) st.declick = 0.0f;
    }
    st.lastOut = out;
    return out;
}

// True when everything has died away (checked once per block).
inline bool finished(const State& st) {
    if (!st.active) return true;
    if (st.burstsLeft > 0) return false;
    const float level = fabsf(st.body * ((st.bodyLvl > 0.0f) ? 1.0f : 0.0f)) + (st.noise * ((st.noiseLvl > 0.0f) ? 1.0f : 0.0f)) +
                        (st.tail * ((st.tailLvl > 0.0f || st.mode2Lvl > 0.0f) ? 1.0f : 0.0f)) + (st.click * st.clickLvl) + fabsf(st.declick);
    return level < 0.0005f;  // -66 dB
}

// Longest useful length of a hit in seconds (for the display: how much time the graph shows).
inline float displaySeconds(uint8_t model, const Settings& raw) {
    const Settings s = sanitize(raw);
    const float d = static_cast<float>(s.decay) / 100.0f;
    auto span = [](float x, float lo, float hi) { return lo * powf(hi / lo, x); };
    float tau;
    switch (model) {
        case kKick: tau = span(d, 0.05f, 2.2f); break;
        case kSnare: tau = span(d, 0.04f, 0.6f); break;
        case kTom: tau = span(d, 0.08f, 1.8f); break;
        case kClap: tau = span(d, 0.06f, 1.2f) + 0.1f; break;
        case kHat: tau = span(d, 0.012f, 1.2f); break;
        case kCymbal: tau = span(d, 0.25f, 3.0f); break;
        case kRim: tau = span(d, 0.012f, 0.2f); break;
        case kCowbell: tau = span(d, 0.05f, 1.2f); break;
        case kConga: tau = span(d, 0.06f, 1.0f); break;
        default: tau = span(d, 0.03f, 1.6f); break;
    }
    float t = tau * 4.0f;  // ~ -35 dB
    if (t < 0.06f) t = 0.06f;
    if (t > 3.0f) t = 3.0f;
    return t;
}

}  // namespace drum

#endif
