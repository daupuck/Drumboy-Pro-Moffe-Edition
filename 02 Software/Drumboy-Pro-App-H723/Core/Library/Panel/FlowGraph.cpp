#include "FlowGraph.h"

#include <stdio.h>
#include <string.h>

#include "GraphMath.h"

// Geometry (whole panel area, x 319-903, y 131-439; from the V1.10 DSP view):
//   LFO 01-05 / 06-10: x 319 / 399, 74 x 48, rows every 54 px from y 160 ("LFO" title at y 147)
//   dotted divider x 483; FIL 1 / 2 x 494 (86 x 86); in bus x 592; EFF 1 / EFF 2 / REVERB x 604
//   (86 x 72); out bus x 702; EQ x 716 and MIX x 816 (86 x 86), all centred on y 292.
// Box: frame WHITE (GRAY 35 while off), title WHITE 13 px above, value GRAY 50 inside top left
// ("OFF" while off), graph from y + 20 to 8 px above the bottom: WHITE curve on a GRAY 15 fill
// (no fill while off). LFO boxes in the accent colour (gold), number top left, rate top right.

namespace panel {

namespace {

const int16_t kMidY = 292;
const int16_t kBoxW = 86;
const int16_t kCaptionGap = 13;
const int16_t kLfoX[2] = {319, 399};
const int16_t kLfoTop = 160;
const int16_t kLfoW = 74;
const int16_t kLfoH = 48;
const int16_t kLfoPitch = 54;
const int16_t kDividerX = 483;
const int16_t kFilX = 494;
const int16_t kFilH = 86;
const int16_t kFilGap = 22;
const int16_t kBusInX = 592;
const int16_t kFxX = 604;
const int16_t kFxH = 72;
const int16_t kFxGap = 22;
const int16_t kBusOutX = 702;
const int16_t kEqX = 716;
const int16_t kMixX = 816;
const int16_t kEqH = 86;
const uint8_t kLabelLen = 8;
const uint16_t kColumnMax = 64;   // tallest graph column (box 58, LFO 22)
const Color kOff = kGray35;

const char* const kTitle[FlowRenderer::BOX_COUNT] = {"FIL 1", "FIL 2", "EFF 1", "EFF 2", "REVERB", "EQ", "MIX"};

// complex response of a biquad at f Hz
void biquadAtHz(const Biquad& q, float f, float& re, float& im) {
    const float w = kTwoPi * f / kSampleRate;
    const float c = cosf(w), sn = sinf(w), c2 = cosf(2.0f * w), s2 = sinf(2.0f * w);
    const float nr = q.b0 + q.b1 * c + q.b2 * c2, ni = -(q.b1 * sn + q.b2 * s2);
    const float dr = 1.0f + q.a1 * c + q.a2 * c2, di = -(q.a1 * sn + q.a2 * s2);
    const float d = dr * dr + di * di;
    re = (nr * dr + ni * di) / d;
    im = (ni * dr - nr * di) / d;
}

float biquadDbHz(const Biquad& q, float f) {
    float re, im;
    biquadAtHz(q, f, re, im);
    return 10.0f * log10f(re * re + im * im + 1.0e-18f);
}

// RT60 of the reverb engine (same model as ReverbGraph)
float flowRt60Ms(const ReverbView& r) {
    const float g = 0.70f + (0.15f * r.size) + (0.13f * r.decay);
    return (-3.0f * 1378.0f * 1000.0f) / (44100.0f * log10f(g));
}

bool filterOn(const FilterView& f) { return (f.active != 0) && (f.type >= FILTER_LP) && (f.type <= FILTER_BS); }

}  // namespace

void clearFlowView(FlowView& v) { memset(&v, 0, sizeof(v)); }

void FlowRenderer::boxRect(uint8_t id, int16_t& x, int16_t& y, int16_t& w, int16_t& h) {
    w = kBoxW;
    switch (id) {
        case BOX_FIL1:
        case BOX_FIL2:
            x = kFilX;
            h = kFilH;
            y = (int16_t)(kMidY - kFilH - (kFilGap / 2) + ((id == BOX_FIL2) ? (kFilH + kFilGap) : 0));
            break;
        case BOX_EFF1:
        case BOX_EFF2:
        case BOX_REVERB:
            x = kFxX;
            h = kFxH;
            y = (int16_t)(kMidY - ((3 * kFxH + 2 * kFxGap) / 2) + ((id - BOX_EFF1) * (kFxH + kFxGap)));
            break;
        case BOX_EQ:
            x = kEqX;
            h = kEqH;
            y = (int16_t)(kMidY - (kEqH / 2));
            break;
        default:  // MIX
            x = kMixX;
            h = kEqH;
            y = (int16_t)(kMidY - (kEqH / 2));
            break;
    }
}

float FlowRenderer::boxValue(uint8_t id, const FlowView& v, float u) {
    switch (id) {
        case BOX_FIL1:
        case BOX_FIL2: {
            // response in dB on 20 Hz - 20 kHz, -48 .. +18 dB, with MIX
            const FilterView& fl = v.filter[id - BOX_FIL1];
            float db = 0.0f;
            if ((fl.type >= FILTER_LP) && (fl.type <= FILTER_BS)) {
                const float f = 20.0f * powf(10.0f, 3.0f * u);
                float re, im;
                biquadAtHz(filterBiquad(fl.type, fl.fc, (fl.q > 0.1f) ? fl.q : 0.1f), f, re, im);
                if (fl.slope == 0) {  // 6 dB: half filtered, half dry (as the firmware)
                    re = 0.5f + 0.5f * re;
                    im = 0.5f * im;
                } else if (fl.slope == 2) {  // 24 dB: a second stage at Q 0.707
                    float r2, i2;
                    biquadAtHz(filterBiquad(fl.type, fl.fc, 0.707f), f, r2, i2);
                    const float tr = re * r2 - im * i2;
                    im = re * i2 + im * r2;
                    re = tr;
                }
                const float m = clampf(fl.mix, 0.0f, 1.0f);
                const float zr = (1.0f - m) + m * re, zi = m * im;
                db = 10.0f * log10f(zr * zr + zi * zi + 1.0e-18f);
            }
            return clampf((db + 48.0f) / 66.0f, 0.0f, 1.0f);
        }

        case BOX_EFF1:
        case BOX_EFF2: {
            const EffectView& e = v.effect[id - BOX_EFF1];
            const float ph = kTwoPi * u;
            switch (e.type) {
                case FX_DELAY: {
                    // dry hit and the repeats over 2 s: TIME spaces them, LEVEL / FEEDBACK set their height
                    const float t = 2000.0f * u, dt = 2000.0f / 74.0f;
                    if (t < dt) return 0.9f;
                    const float ms = (e.a > 20.0f) ? e.a : 20.0f;
                    const float k = floorf(t / ms + 0.5f);
                    if ((k < 1.0f) || (fabsf(t - k * ms) >= dt * 0.75f)) return 0.0f;
                    const float fb = clampf(e.c, 0.0f, 0.98f);
                    return clampf(0.9f * clampf(e.b, 0.0f, 1.0f) * powf(fb, k - 1.0f), 0.0f, 1.0f);
                }
                case FX_COMPRESSOR:
                case FX_EXPANDER: {
                    // transfer curve: input -60 .. 0 dB across, output up
                    const float in = -60.0f + 60.0f * u, thr = clampf(e.a, -60.0f, 0.0f), ratio = (e.b > 1.0f) ? e.b : 1.0f;
                    float out = in;
                    if ((e.type == FX_COMPRESSOR) && (in > thr)) out = thr + (in - thr) / ratio;
                    if ((e.type == FX_EXPANDER) && (in < thr)) out = thr + (in - thr) * ratio;
                    return clampf((out + 60.0f) / 60.0f, 0.0f, 1.0f);
                }
                case FX_OVERDRIVE:
                case FX_DISTORTION: {
                    // one cycle of a sine through the drive: GAIN (dB) sets how square it gets
                    const float k = 1.0f + clampf(e.a, 0.0f, 48.0f) / 4.0f;
                    return tanhf(k * sinf(ph)) / tanhf(k) * 0.8f;
                }
                case FX_BITCRUSHER: {
                    const float levels = powf(2.0f, clampf(e.a, 1.0f, 6.0f) - 1.0f);
                    const float hold = clampf(e.b, 1.0f, 16.0f);
                    const float uh = floorf(u * 74.0f / hold) * hold / 74.0f;
                    return floorf(sinf(kTwoPi * uh) * levels + 0.5f) / levels * 0.8f;
                }
                default: {  // CHORUS, FLANGER, PHASER: a wave moved by the modulation (DEPTH / WIDTH)
                    const float d = clampf((e.type == FX_PHASER) ? 0.6f : e.d, 0.0f, 1.0f);
                    return sinf(3.0f * ph + d * 2.5f * sinf(ph)) * 0.45f * (1.0f + 0.5f * d * sinf(ph));
                }
            }
        }

        case BOX_REVERB: {
            // tail in dB over 3 s: silent for PREDELAY, then a straight line to -60 dB at RT60, height = MIX
            const float t = 3000.0f * u, pre = v.reverb.predelayMs;
            if (t < pre) return 0.0f;
            const float rt = flowRt60Ms(v.reverb);
            const float level = 0.25f + 0.75f * clampf(v.reverb.mix, 0.0f, 1.0f);
            return clampf(level * (1.0f - (t - pre) / rt), 0.0f, 1.0f);
        }

        case BOX_MIX: {
            // output against input: MASTER slope, flat at the LIMITER ceiling
            const float g = powf(10.0f, clampf(v.masterDb, -60.0f, 12.0f) * 0.05f);
            const float ceil = powf(10.0f, clampf(v.ceilDb, -30.0f, 0.0f) * 0.05f);
            const float out = u * g;
            return (out < ceil) ? out : ceil;
        }

        default: {  // EQ: the six bands added, +-24 dB
            const float f = 20.0f * powf(10.0f, 3.0f * u);
            float db = 0.0f;
            for (uint8_t k = 0; k < 6; k++) db += biquadDbHz(eqBiquad(v.eq.band[k], v.eq.freq[k], (v.eq.q[k] > 0.1f) ? v.eq.q[k] : 0.1f, v.eq.gainDb[k]), f);
            return clampf(0.5f + db / 48.0f, 0.0f, 1.0f);
        }
    }
}

bool FlowRenderer::boxChanged(uint8_t id, const FlowView& a, const FlowView& b) const {
    switch (id) {
        case BOX_FIL1:
        case BOX_FIL2: return memcmp(&a.filter[id - BOX_FIL1], &b.filter[id - BOX_FIL1], sizeof(FilterView)) != 0;
        case BOX_EFF1:
        case BOX_EFF2: return memcmp(&a.effect[id - BOX_EFF1], &b.effect[id - BOX_EFF1], sizeof(EffectView)) != 0;
        case BOX_REVERB: return memcmp(&a.reverb, &b.reverb, sizeof(ReverbView)) != 0;
        case BOX_EQ: return memcmp(&a.eq, &b.eq, sizeof(EqView)) != 0;
        default: return (a.masterDb != b.masterDb) || (a.ceilDb != b.ceilDb);
    }
}

/* Drawing --------------------------------------------------------------------*/

void FlowRenderer::fill(int16_t x, int16_t y, int16_t w, int16_t h, Color c) {
    Color col[kColumnMax];
    for (uint16_t r = 0; r < kColumnMax; r++) col[r] = c;
    for (int16_t i = 0; i < w; i++) {
        for (int16_t r = 0; r < h; r += kColumnMax) {
            const int16_t n = ((h - r) < (int16_t)kColumnMax) ? (int16_t)(h - r) : (int16_t)kColumnMax;
            s_.column((int16_t)(x + i), (int16_t)(y + r), col, (uint16_t)n);
        }
    }
}

void FlowRenderer::rect(int16_t x, int16_t y, int16_t w, int16_t h, Color c) {
    fill(x, y, w, 1, c);
    fill(x, (int16_t)(y + h - 1), w, 1, c);
    fill(x, y, 1, h, c);
    fill((int16_t)(x + w - 1), y, 1, h, c);
}

void FlowRenderer::columns(const int16_t* ys, int16_t x0, uint16_t n, int16_t y0, uint16_t h, int16_t fillBase, Color fillColor, Color curve) {
    // every column of the graph area written whole: BLACK, the fill between the curve and fillBase
    // (none when fillBase < 0) and the 1 px curve joined to the previous column
    Color col[kColumnMax];
    if (h > kColumnMax) h = kColumnMax;
    const int16_t top = y0, bot = (int16_t)(y0 + h - 1);
    for (uint16_t i = 0; i < n; i++) {
        for (uint16_t r = 0; r < h; r++) col[r] = kBlack;
        const int16_t yv = ys[i];
        if (fillBase >= 0) {
            int16_t a = 0, b = -1;
            if (yv < fillBase) {
                a = (int16_t)(yv + 1);
                b = fillBase;
            } else if (yv > fillBase) {
                a = fillBase;
                b = (int16_t)(yv - 1);
            }
            for (int16_t r = a; r <= b; r++) {
                if ((r >= top) && (r <= bot)) col[r - top] = fillColor;
            }
        }
        const int16_t prev = (i > 0) ? ys[i - 1] : yv;
        int16_t a = yv, b = yv;
        if (yv > prev) a = (int16_t)(prev + 1);
        else if (yv < prev) b = (int16_t)(prev - 1);
        for (int16_t r = a; r <= b; r++) {
            if ((r >= top) && (r <= bot)) col[r - top] = curve;
        }
        s_.column((int16_t)(x0 + i), y0, col, h);
    }
}

void FlowRenderer::drawBox(uint8_t id, const FlowView& v, bool full) {
    int16_t x, y, w, h;
    boxRect(id, x, y, w, h);

    bool on = true, bipolar = false;
    char label[16];
    switch (id) {
        case BOX_FIL1:
        case BOX_FIL2: {
            static const char* const kType[5] = {"--", "LP", "HP", "BP", "BS"};
            static const char* const kSlope[3] = {"6", "12", "24"};
            const FilterView& f = v.filter[id - BOX_FIL1];
            snprintf(label, sizeof(label), "%s %s", kType[(f.type <= FILTER_BS) ? f.type : 0], kSlope[(f.slope <= 2) ? f.slope : 1]);
            on = filterOn(f);
        } break;
        case BOX_EFF1:
        case BOX_EFF2: {
            static const char* const kFx[9] = {"DELAY", "CHORUS", "FLANGE", "PHASER", "COMP", "EXPAND", "DRIVE", "DIST", "CRUSH"};
            const EffectView& e = v.effect[id - BOX_EFF1];
            snprintf(label, sizeof(label), "%s", kFx[(e.type <= FX_BITCRUSHER) ? e.type : 0]);
            on = (e.active != 0);
            bipolar = (e.type != FX_DELAY) && (e.type != FX_COMPRESSOR) && (e.type != FX_EXPANDER);
        } break;
        case BOX_REVERB: {
            char t[8];
            fmt1(t, sizeof(t), flowRt60Ms(v.reverb) / 1000.0f, false);
            snprintf(label, sizeof(label), "%s S", t);
            on = (v.reverb.active != 0);
        } break;
        case BOX_EQ: {
            snprintf(label, sizeof(label), "Q %u.%02u", (unsigned)v.eq.q[1], (unsigned)(v.eq.q[1] * 100.0f + 0.5f) % 100);
            on = (v.eq.active != 0);
        } break;
        default: {
            char t[8];
            fmt1(t, sizeof(t), v.ceilDb, false);
            snprintf(label, sizeof(label), "%s DB", t);
        } break;
    }

    if (full) fill((int16_t)(x + 1), (int16_t)(y + 1), (int16_t)(w - 2), (int16_t)(h - 2), kBlack);
    rect(x, y, w, h, on ? kWhite : kOff);  // every draw: an on / off change recolours the frame
    if (!on) snprintf(label, sizeof(label), "OFF");
    char text[kLabelLen + 1];
    memset(text, ' ', kLabelLen);
    text[kLabelLen] = '\0';
    memcpy(text, label, strnlen(label, kLabelLen));
    s_.text(FONT_SMALL, ALIGN_LEFT, kGray50, text, kLabelLen, (int16_t)(x + 6), (int16_t)(y + 6));

    const int16_t px = (int16_t)(x + 6), pw = (int16_t)(w - 12), py0 = (int16_t)(y + 20), ph = (int16_t)(h - 28);
    const int16_t base = bipolar ? (int16_t)(py0 + ph / 2) : (int16_t)(py0 + ph);
    int16_t ys[kBoxW];
    for (int16_t i = 0; i <= pw; i++) {
        const float q = boxValue(id, v, (float)i / (float)pw);
        ys[i] = clampi(roundi((float)base - q * (bipolar ? (float)ph / 2.0f : (float)ph)), py0, (int16_t)(py0 + ph));
    }
    columns(ys, px, (uint16_t)(pw + 1), py0, (uint16_t)(ph + 1), on ? base : (int16_t)-1, kGray15, on ? kWhite : kOff);
}

void FlowRenderer::drawLfo(uint8_t n, const FlowView& v, bool full) {
    const FlowLfo& l = v.lfo[n];
    const int16_t x = kLfoX[n / 5];
    const int16_t y = (int16_t)(kLfoTop + ((n % 5) * kLfoPitch));
    const int16_t w = kLfoW, h = kLfoH;
    const bool on = (l.active != 0);

    if (full) fill((int16_t)(x + 1), (int16_t)(y + 1), (int16_t)(w - 2), (int16_t)(h - 2), kBlack);
    rect(x, y, w, h, on ? kAccent : kOff);

    char text[8];
    snprintf(text, sizeof(text), "%02u", (unsigned)(n + 1));
    s_.text(FONT_SMALL, ALIGN_LEFT, on ? kAccent : kGray50, text, 2, (int16_t)(x + 5), (int16_t)(y + 5));
    char rate[5] = "    ";  // 4 characters right aligned: a shorter rate covers a longer one
    const char* r = on ? l.rate : "OFF";
    const size_t rl = strnlen(r, 4);
    memcpy(rate + 4 - rl, r, rl);
    s_.text(FONT_SMALL, ALIGN_RIGHT, kGray50, rate, 4, (int16_t)(x + w - 5), (int16_t)(y + 5));

    const int16_t gx = (int16_t)(x + 5), gw = (int16_t)(w - 10), gy = (int16_t)(y + 21), gh = (int16_t)(h - 27);
    int16_t ys[kLfoW];
    for (int16_t k = 0; k <= gw; k++) {
        float val = 0.5f;
        if ((l.table != nullptr) && (l.tableLen > 0)) {
            uint32_t i = (uint32_t)(((float)k / (float)(gw + 1)) * (float)l.tableLen);
            if (i >= l.tableLen) i = l.tableLen - 1u;
            val = clampf(l.table[i], 0.0f, 1.0f);
        }
        if (l.invert) val = 1.0f - val;
        ys[k] = roundi((float)(gy + gh) - val * (float)gh);
    }
    columns(ys, gx, (uint16_t)(gw + 1), gy, (uint16_t)(gh + 1), on ? (int16_t)(gy + gh) : (int16_t)-1, kAccentDark, on ? kAccent : kOff);
}

void FlowRenderer::open(const FlowView& v) {
    int16_t x, y, w, h;

    // 1. TITLES: LFO in the accent colour, the signal chain WHITE, DSP top right
    s_.text(FONT_SMALL, ALIGN_LEFT, kAccent, "LFO", 3, (int16_t)(kLfoX[0] + 5), (int16_t)(kLfoTop - kCaptionGap));
    for (uint8_t id = 0; id < BOX_COUNT; id++) {
        boxRect(id, x, y, w, h);
        s_.text(FONT_SMALL, ALIGN_LEFT, kWhite, kTitle[id], (uint16_t)strlen(kTitle[id]), (int16_t)(x + 6), (int16_t)(y - kCaptionGap));
    }
    s_.text(FONT_MEDIUM, ALIGN_RIGHT, kAccent, "DSP", 3, kGraphX1, (int16_t)(kLfoTop - kCaptionGap));

    // 2. DOTTED DIVIDER between the LFOs and the signal chain
    const int16_t dTop = (int16_t)(kLfoTop - kCaptionGap), dH = (int16_t)((4 * kLfoPitch) + kLfoH + kCaptionGap);
    for (int16_t r = 0; r < dH; r += 3) fill(kDividerX, (int16_t)(dTop + r), 1, 1, kGray35);

    // 3. CONNECTIONS: FIL 1 / 2 into the in bus, the three units between the buses, out bus -> EQ -> MIX
    for (uint8_t id = BOX_FIL1; id <= BOX_FIL2; id++) {
        boxRect(id, x, y, w, h);
        fill((int16_t)(x + w), (int16_t)(y + h / 2), (int16_t)(kBusInX - (x + w) + 1), 1, kGray35);
    }
    int16_t yTop = 0, yBot = 0;
    for (uint8_t id = BOX_EFF1; id <= BOX_REVERB; id++) {
        boxRect(id, x, y, w, h);
        const int16_t yb = (int16_t)(y + h / 2);
        if (id == BOX_EFF1) yTop = yb;
        yBot = yb;
        fill(kBusInX, yb, (int16_t)(kFxX - kBusInX), 1, kGray35);
        fill((int16_t)(kFxX + kBoxW), yb, (int16_t)(kBusOutX - kFxX - kBoxW + 1), 1, kGray35);
    }
    fill(kBusInX, yTop, 1, (int16_t)(yBot - yTop + 1), kGray35);
    fill(kBusOutX, yTop, 1, (int16_t)(yBot - yTop + 1), kGray35);
    fill(kBusOutX, kMidY, (int16_t)(kEqX - kBusOutX), 1, kGray35);
    fill((int16_t)(kEqX + kBoxW), kMidY, (int16_t)(kMixX - kEqX - kBoxW), 1, kGray35);

    // 4. BOXES
    for (uint8_t n = 0; n < kFlowLfoCount; n++) drawLfo(n, v, true);
    for (uint8_t id = 0; id < BOX_COUNT; id++) drawBox(id, v, true);
    memcpy(&drawn_, &v, sizeof(FlowView));
    hasDrawn_ = true;
}

void FlowRenderer::update(const FlowView& v) {
    if (!hasDrawn_) {
        open(v);
        return;
    }
    for (uint8_t id = 0; id < BOX_COUNT; id++) {
        if (boxChanged(id, drawn_, v)) drawBox(id, v, false);
    }
    for (uint8_t n = 0; n < kFlowLfoCount; n++) {
        if (memcmp(&drawn_.lfo[n], &v.lfo[n], sizeof(FlowLfo)) != 0) drawLfo(n, v, false);
    }
    memcpy(&drawn_, &v, sizeof(FlowView));
}

bool FlowRenderer::same(const FlowView& v) const { return hasDrawn_ && (memcmp(&drawn_, &v, sizeof(FlowView)) == 0); }

}  // namespace panel
