#ifndef __PLUCK_VOICE_H
#define __PLUCK_VOICE_H

// v2.11 PLUCK: a plucked string (Karplus-Strong) as a SYNTH WAVE. A delay line one period long is
// fed with a short noise burst; every pass through the loop it is low-passed (BRIGHT) and scaled
// so the string rings for SUSTAIN seconds. The burst is shaped like a real pick: low-passed by
// BRIGHT and velocity, and combed at the PICK position (a pick near the bridge sounds thin, in the
// middle round). The rest of the synth (filter, DRIVE, AMP, LFO, glide / SLIDE) works as usual:
// SLIDE glides the ringing string to the new note without picking it again.
//
// Cost per sample: one interpolated read, one write, a one-pole filter; during the first period
// two noise generators. Nothing is precomputed at the note, so many layers picking on the same
// tick cost no more than playing. The delay lines live in SDRAM on the device (Controller sets
// State::buf; RAM_PLUCK_ADDRESS); without a buffer the voice falls back to the saw.
// No hardware dependencies: host-tested in 02 Software/Tests/test_pluck.cpp.

#include <math.h>
#include <stdint.h>

namespace pluck {

const uint16_t kBufferSize = 2048;               // power of two; lowest note 44100 / 2040 = 21.6 Hz
const uint16_t kMask = kBufferSize - 1;
const float kMaxPeriod = static_cast<float>(kBufferSize - 8);

// PICK (the FM RATIO knob of the MOD page): where along the string it is picked.
const float kPick[16] = {0.5f, 0.42f, 0.36f, 0.31f, 0.27f, 0.24f, 0.21f, 0.18f, 0.16f, 0.14f, 0.12f, 0.10f, 0.085f, 0.07f, 0.06f, 0.05f};

// SUSTAIN 0..100 (the FM DECAY knob): ring time to -60 dB, 0.15 s .. 12 s (exponential).
inline float sustainSeconds(uint8_t x) { return 0.15f * exp2f((static_cast<float>((x > 100) ? 100 : x) / 100.0f) * 6.32f); }
// BRIGHT 0..100 (the FM AMOUNT knob): the loop filter is the symmetric 3-tap low-pass
// [a, 1 - 2a, a], exactly one sample of delay for every a (so the string stays in tune at any
// brightness). a = 0.25 (BRIGHT 0) is cos^2: dark, nylon; a = 0 (BRIGHT 100): a ringing wire.
inline float loopCoef(uint8_t bright) {
    const float d = 1.0f - (static_cast<float>((bright > 100) ? 100 : bright) / 100.0f);
    return 0.25f * d * d;
}

struct State {
    float* buf = nullptr;   // kBufferSize floats, zeroed before first use
    uint16_t write = 0;
    float y1 = 0.0f, y2 = 0.0f;  // loop filter: the last two samples read from the line
    bool trigger = false;   // a new pick on the next block (set by synth::start)
    // pick burst
    uint16_t burstLeft = 0; // samples of the burst still to come
    uint16_t burstPos = 0;  // samples of the burst so far
    uint16_t pickLag = 0;   // PICK comb delay in samples
    uint32_t rngA = 1, rngB = 1;
    float lpA = 0.0f, lpB = 0.0f;
    float burstCoef = 1.0f, burstScale = 0.0f;
};

inline float nextNoise(uint32_t& s) {
    s ^= s << 13;
    s ^= s >> 17;
    s ^= s << 5;
    return (static_cast<float>(s >> 8) * (2.0f / 16777216.0f)) - 1.0f;
}

// Loop length in samples for a phase step dt (frequency / sample rate), clamped to the buffer.
inline float period(float dt) {
    if (!(dt > 0.0f)) return kMaxPeriod;
    const float p = 1.0f / dt;
    return (p > kMaxPeriod) ? kMaxPeriod : ((p < 2.0f) ? 2.0f : p);
}

// A new pick: a noise burst one period (of the note, before any pitch envelope) long.
inline void pick(State& st, float notePeriod, uint8_t bright, uint8_t pickIndex, float velocity, uint32_t seed) {
    const float b = static_cast<float>((bright > 100) ? 100 : bright) / 100.0f;
    const float v = (velocity < 0.0f) ? 0.0f : ((velocity > 1.0f) ? 1.0f : velocity);
    // burst low-pass: soft picks and dark settings are duller
    float c = 0.06f + (0.94f * b * (0.55f + (0.45f * v)));
    if (c > 1.0f) c = 1.0f;
    st.burstCoef = c;
    // one-pole low-passed uniform noise has RMS sqrt(c / (2 - c)) / sqrt(3): scale back up
    st.burstScale = 0.5f / sqrtf((c / (2.0f - c)) / 3.0f + 1.0e-6f);  // burst RMS ~0.5 before the comb
    if (notePeriod > kMaxPeriod) notePeriod = kMaxPeriod;
    st.burstLeft = static_cast<uint16_t>(notePeriod + 1.0f);
    st.burstPos = 0;
    const float pos = kPick[pickIndex & 15];
    st.pickLag = static_cast<uint16_t>((notePeriod * pos) + 0.5f);
    if (st.pickLag < 1) st.pickLag = 1;
    st.rngA = st.rngB = (seed == 0) ? 0x9E3779B9u : seed;
    st.lpA = st.lpB = 0.0f;
    st.trigger = false;
}

// One sample. delay: loop length in samples (period()); gain: loop gain per pass; a: loopCoef().
inline float tick(State& st, float delay, float gain, float a) {
    // burst: noise minus the same noise PICK samples later (a comb at the pick position)
    float e = 0.0f;
    if (st.burstLeft > 0) {
        st.lpA += st.burstCoef * (nextNoise(st.rngA) - st.lpA);
        e = st.lpA;
        if (st.burstPos >= st.pickLag) {
            st.lpB += st.burstCoef * (nextNoise(st.rngB) - st.lpB);
            e -= st.lpB;
        }
        e *= st.burstScale;
        st.burstPos++;
        st.burstLeft--;
    }
    // the loop filter delays by exactly one sample: take it off the line
    float d = delay - 1.0f;
    if (d < 1.0f) d = 1.0f;
    float r = static_cast<float>(st.write) - d;
    if (r < 0.0f) r += static_cast<float>(kBufferSize);
    const uint16_t i0 = static_cast<uint16_t>(r) & kMask;
    const uint16_t i1 = (i0 + 1) & kMask;
    const float frac = r - floorf(r);
    const float y = st.buf[i0] + ((st.buf[i1] - st.buf[i0]) * frac);
    const float lp = (a * (y + st.y2)) + ((1.0f - (2.0f * a)) * st.y1);
    st.y2 = st.y1;
    st.y1 = y;
    st.buf[st.write] = (lp * gain) + e;
    st.write = (st.write + 1) & kMask;
    return y + e;
}

// Loop gain per pass for a ring time (-60 dB after `seconds`) at a loop length (samples).
inline float loopGain(float seconds, float periodSamples, float sampleRate) {
    const float g = powf(10.0f, (-3.0f * periodSamples) / (sampleRate * seconds));
    return (g > 0.9995f) ? 0.9995f : g;
}

}  // namespace pluck

#endif
