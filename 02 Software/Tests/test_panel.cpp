// Host tests and previews for the center panel graphs: Core/Library/Panel (from Randomwaves
// firmware V1.10, MIT, recoloured for Moffe Edition).
//
//   g++ -std=c++17 -Wall -Wextra -Werror -I"../Drumboy-Pro-App-H723/Core/Library/Global" -I"host" test_panel.cpp -o test_panel && ./test_panel
//   ./test_panel <folder>   also writes one PNG per panel (the whole 960 x 540 screen) there.
//
// Checks: every panel draws only inside the panel area; an update from one view to another gives
// exactly the picture a fresh open of the second view gives (the column diff never leaves junk).

#include <cmath>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

// The panel code is compiled into this test (one file per test in CI).
#include "../Drumboy-Pro-App-H723/Core/Library/Panel/EffectGraph.cpp"
#include "../Drumboy-Pro-App-H723/Core/Library/Panel/EqGraph.cpp"
#include "../Drumboy-Pro-App-H723/Core/Library/Panel/FilterGraph.cpp"
#include "../Drumboy-Pro-App-H723/Core/Library/Panel/FlowGraph.cpp"
#include "../Drumboy-Pro-App-H723/Core/Library/Panel/Graph.cpp"
#include "../Drumboy-Pro-App-H723/Core/Library/Panel/GraphMath.cpp"
#include "../Drumboy-Pro-App-H723/Core/Library/Panel/LfoGraph.cpp"
#include "../Drumboy-Pro-App-H723/Core/Library/Panel/MetroGraph.cpp"
#include "../Drumboy-Pro-App-H723/Core/Library/Panel/MixerGraph.cpp"
#include "../Drumboy-Pro-App-H723/Core/Library/Panel/Panel.cpp"
#include "../Drumboy-Pro-App-H723/Core/Library/Panel/ReverbGraph.cpp"
#include "../Drumboy-Pro-App-H723/Core/Library/Panel/RhythmGraph.cpp"
#include "../Drumboy-Pro-App-H723/Core/Library/Panel/SyncGraph.cpp"
#include "../Drumboy-Pro-App-H723/Core/Library/Lcd/Font_05x07.h"
#include "../Drumboy-Pro-App-H723/Core/Library/Lcd/Font_07x09.h"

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

constexpr int kW = 960, kH = 540;
// Where a panel may draw: the grid area right of the layer names (Controller panel_open clears it).
constexpr int kAreaX0 = 306, kAreaX1 = 939, kAreaY0 = 131, kAreaY1 = 439;

// Same glyph map as Lcd::getLetter.
static uint8_t glyph(char letter) {
    static const uint8_t map[128] = {
        52, 52, 52, 52, 52, 52, 52, 52, 52, 52, 52, 52, 52, 52, 52, 52, 52, 52, 52, 52, 52, 52, 52, 52, 52, 52,
        52, 52, 52, 52, 52, 52, 52, 51, 52, 50, 52, 39, 52, 52, 52, 52, 52, 38, 41, 37, 40, 36, 0,  1,  2,  3,
        4,  5,  6,  7,  8,  9,  42, 52, 43, 52, 44, 49, 52, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21, 22,
        23, 24, 25, 26, 27, 28, 29, 30, 31, 32, 33, 34, 35, 45, 52, 46, 52, 47, 52, 10, 11, 12, 13, 14, 15, 16,
        17, 18, 19, 20, 21, 22, 23, 24, 25, 26, 27, 28, 29, 30, 31, 32, 33, 34, 35, 52, 48, 52, 52, 52};
    const unsigned char i = static_cast<unsigned char>(letter);
    return (i > 127) ? 52 : map[i];
}

struct Screen : public panel::Surface {
    std::vector<uint16_t> px = std::vector<uint16_t>(kW * kH, 0);
    bool outside = false;

    void put(int x, int y, uint16_t c) {
        if (x < kAreaX0 || x > kAreaX1 || y < kAreaY0 || y > kAreaY1) outside = true;
        if (x >= 0 && x < kW && y >= 0 && y < kH) px[y * kW + x] = c;
    }
    void column(int16_t x, int16_t y, const panel::Color* colors, uint16_t n) override {
        for (uint16_t i = 0; i < n; i++) put(x, y + i, colors[i]);
    }
    void text(panel::Font font, panel::Align align, panel::Color color, const char* text, uint16_t len, int16_t x, int16_t y) override {
        const bool small = (font == panel::FONT_SMALL);
        const int w = small ? kFontWidth_05x07 : kFontWidth_07x09;
        const int h = small ? kFontHeight_05x07 : kFontHeight_07x09;
        const int sp = small ? kFontSpacing_05x07 : kFontSpacing_07x09;
        const int total = len * (w + sp);
        int x0 = x;
        if (align == panel::ALIGN_CENTER) x0 = x - total / 2;
        if (align == panel::ALIGN_RIGHT) x0 = x - total;
        for (uint16_t i = 0; i < len; i++) {
            const uint8_t g = glyph(text[i]);
            for (int r = 0; r < h; r++) {
                const uint16_t line = small ? kFontData_05x07[g][r] : kFontData_07x09[g][r];
                for (int c = 0; c < w + sp; c++) {
                    const bool on = (c < w) && (line & (1 << (w - 1 - c)));
                    put(x0 + i * (w + sp) + c, y + r, on ? color : 0);
                }
            }
        }
    }
    void clear() { std::fill(px.begin(), px.end(), 0); }
};

/* PNG (stored deflate, no library) -----------------------------------------*/

static uint32_t crc32(const uint8_t* d, size_t n, uint32_t c = 0) {
    c = ~c;
    for (size_t i = 0; i < n; i++) {
        c ^= d[i];
        for (int k = 0; k < 8; k++) c = (c >> 1) ^ (0xEDB88320u & (0u - (c & 1u)));
    }
    return ~c;
}

static void be32(std::vector<uint8_t>& v, uint32_t x) {
    for (int s = 24; s >= 0; s -= 8) v.push_back(static_cast<uint8_t>(x >> s));
}

static void chunk(std::vector<uint8_t>& out, const char* type, const std::vector<uint8_t>& data) {
    be32(out, static_cast<uint32_t>(data.size()));
    std::vector<uint8_t> td(type, type + 4);
    td.insert(td.end(), data.begin(), data.end());
    out.insert(out.end(), td.begin(), td.end());
    be32(out, crc32(td.data(), td.size()));
}

static void writePng(const std::string& path, const Screen& s) {
    std::vector<uint8_t> raw;
    for (int y = 0; y < kH; y++) {
        raw.push_back(0);
        for (int x = 0; x < kW; x++) {
            const uint16_t c = s.px[y * kW + x];
            raw.push_back(static_cast<uint8_t>(((c >> 11) & 31) * 255 / 31));
            raw.push_back(static_cast<uint8_t>(((c >> 5) & 63) * 255 / 63));
            raw.push_back(static_cast<uint8_t>((c & 31) * 255 / 31));
        }
    }
    std::vector<uint8_t> z = {0x78, 0x01};
    uint32_t a = 1, b = 0;
    for (uint8_t x : raw) {
        a = (a + x) % 65521;
        b = (b + a) % 65521;
    }
    for (size_t p = 0; p < raw.size(); p += 65535) {
        const size_t n = std::min<size_t>(65535, raw.size() - p);
        z.push_back((p + n == raw.size()) ? 1 : 0);
        z.push_back(static_cast<uint8_t>(n));
        z.push_back(static_cast<uint8_t>(n >> 8));
        z.push_back(static_cast<uint8_t>(~n));
        z.push_back(static_cast<uint8_t>((~n) >> 8));
        z.insert(z.end(), raw.begin() + static_cast<long>(p), raw.begin() + static_cast<long>(p + n));
    }
    be32(z, (b << 16) | a);
    std::vector<uint8_t> out = {0x89, 'P', 'N', 'G', '\r', '\n', 0x1A, '\n'};
    std::vector<uint8_t> ihdr;
    be32(ihdr, kW);
    be32(ihdr, kH);
    ihdr.insert(ihdr.end(), {8, 2, 0, 0, 0});
    chunk(out, "IHDR", ihdr);
    chunk(out, "IDAT", z);
    chunk(out, "IEND", {});
    FILE* f = std::fopen(path.c_str(), "wb");
    if (f == nullptr) return;
    std::fwrite(out.data(), 1, out.size(), f);
    std::fclose(f);
}

/* Example views --------------------------------------------------------------*/

static float sineTable[256];

static void title(panel::View& v, const char* t, const char* n1 = "", const char* n2 = "") {
    std::snprintf(v.title, sizeof(v.title), "%s", t);
    std::snprintf(v.name1, sizeof(v.name1), "%s", n1);
    std::snprintf(v.name2, sizeof(v.name2), "%s", n2);
}

static std::vector<std::pair<std::string, panel::View>> examples() {
    std::vector<std::pair<std::string, panel::View>> list;
    panel::View v;

    panel::clearView(v);
    v.kind = panel::KIND_FILTER;
    title(v, "FILTER 1", "LOWPASS");
    v.filter = {1, panel::FILTER_LP, 1, 1200.0f, 4.0f, 1.0f, 0.0f};
    list.push_back({"filter_lp", v});
    v.filter = {1, panel::FILTER_BP, 0, 600.0f, 2.0f, 0.6f, 0.0f};
    title(v, "FILTER 2", "BANDPASS");
    list.push_back({"filter_bp", v});

    panel::clearView(v);
    v.kind = panel::KIND_EQ;
    title(v, "EQ");
    v.eq.active = 1;
    const uint8_t bands[6] = {panel::EQ_BAND_LOWSHELF, panel::EQ_BAND_PEAK, panel::EQ_BAND_PEAK, panel::EQ_BAND_PEAK, panel::EQ_BAND_PEAK, panel::EQ_BAND_HIGHSHELF};
    const float freq[6] = {80, 250, 800, 2500, 6000, 12000}, gain[6] = {4, -3, 0, 2, -5, 3};
    for (int k = 0; k < 6; k++) {
        v.eq.band[k] = bands[k];
        v.eq.freq[k] = freq[k];
        v.eq.gainDb[k] = gain[k];
        v.eq.q[k] = 0.9f;
    }
    list.push_back({"eq", v});

    panel::clearView(v);
    v.kind = panel::KIND_REVERB;
    title(v, "REVERB");
    v.reverb = {1, 0.6f, 0.5f, 0.4f, 20.0f, 0.3f, 0.0f};
    list.push_back({"reverb", v});

    panel::clearView(v);
    v.kind = panel::KIND_MIXER;
    title(v, "MIXER");
    v.mixer = {-3.0f, -0.3f, -6.0f, -2.0f, 0.0f, -1.0f};
    list.push_back({"mixer", v});

    panel::clearView(v);
    v.kind = panel::KIND_LFO;
    title(v, "LFO 1", "SINE", "1/2");
    v.lfo = {1, 0, 2.0f, 0.25f, 0.5f, 0.1f, 0.8f, 0, sineTable, 256};
    list.push_back({"lfo", v});

    const char* fxNames[9] = {"DELAY", "CHORUS", "FLANGER", "PHASER", "COMPRESSOR", "EXPANDER", "OVERDRIVE", "DISTORTION", "BITCRUSHER"};
    const float fx[9][4] = {{250, 0.8f, 0.5f, 0.3f}, {20, 0.3f, 0.8f, 0.6f}, {5, 0.6f, 0.4f, 0.7f}, {300, 3000, 0.5f, 0.6f}, {-20, 4, 10, 120},
                            {-30, 2, 5, 80},           {18, -6, 3000, 0.5f},   {30, -12, 2000, 0.3f}, {300, 2000, 0.5f, 0.2f}};
    for (uint8_t t = 0; t < 9; t++) {
        panel::clearView(v);
        v.kind = panel::KIND_EFFECT;
        title(v, "EFFECT 1", fxNames[t]);
        v.effect = {1, t, fx[t][0], fx[t][1], fx[t][2], fx[t][3], 0.5f};
        if (t == 8) v.effect = {1, t, 6, 4, -12, 30, 1.0f};
        std::string n = std::string("effect_") + fxNames[t];
        for (char& ch : n) ch = static_cast<char>(std::tolower(ch));
        list.push_back({n, v});
    }

    panel::clearView(v);
    v.kind = panel::KIND_RHYTHM;
    title(v, "RHYTHM");
    v.rhythm = {4, 4, 58, 1, 4, 200, 200, 1200, -1};
    list.push_back({"rhythm", v});

    panel::clearView(v);
    v.kind = panel::KIND_METRO;
    title(v, "METRONOME");
    v.metro = {1, 1, 4, 2, 0, 0.7f, 0.5f};
    list.push_back({"metro", v});

    panel::clearView(v);
    v.kind = panel::KIND_SYNC;
    title(v, "SYNC");
    v.sync = {1, 1, 2, 2, 4, 24, 4, 0, 0, 0, 1200};
    list.push_back({"sync", v});
    return list;
}

/* GLOBAL DSP view --------------------------------------------------------------*/

static panel::FlowView flowExample() {
    panel::FlowView f;
    panel::clearFlowView(f);
    f.filter[0] = {1, panel::FILTER_LP, 1, 1500.0f, 3.0f, 1.0f, 0.0f};
    f.filter[1] = {0, 0, 1, 1000.0f, 0.7f, 1.0f, 0.0f};
    f.effect[0] = {1, panel::FX_DELAY, 300.0f, 0.7f, 0.6f, 0.2f, 0.4f};
    f.effect[1] = {1, panel::FX_COMPRESSOR, -24.0f, 4.0f, 10.0f, 100.0f, 1.0f};
    f.reverb = {1, 0.6f, 0.5f, 0.4f, 30.0f, 0.4f, 0.0f};
    f.eq.active = 1;
    const uint8_t bands[6] = {panel::EQ_BAND_LOWSHELF, panel::EQ_BAND_PEAK, panel::EQ_BAND_PEAK, panel::EQ_BAND_PEAK, panel::EQ_BAND_PEAK, panel::EQ_BAND_HIGHSHELF};
    const float freq[6] = {80, 250, 800, 2500, 6000, 12000}, gain[6] = {6, -4, 0, 3, -6, 4};
    for (int k = 0; k < 6; k++) {
        f.eq.band[k] = bands[k];
        f.eq.freq[k] = freq[k];
        f.eq.gainDb[k] = gain[k];
        f.eq.q[k] = (k == 0 || k == 5) ? 0.707f : 0.9f;
    }
    f.masterDb = 3.0f;
    f.ceilDb = -3.0f;
    for (uint8_t n = 0; n < panel::kFlowLfoCount; n++) {
        f.lfo[n].active = (n % 3) != 2;
        f.lfo[n].invert = (n == 4);
        std::snprintf(f.lfo[n].rate, sizeof(f.lfo[n].rate), "%s", (n % 2) ? "1/4" : "2/1");
        f.lfo[n].table = sineTable;
        f.lfo[n].tableLen = 256;
    }
    return f;
}

static void flowChecks(const std::string& folder) {
    std::vector<std::pair<std::string, panel::FlowView>> list;
    panel::FlowView f = flowExample();
    list.push_back({"flow", f});
    // every effect type, filters swapped, everything off
    for (uint8_t t = 0; t < 9; t++) {
        panel::FlowView g = f;
        g.effect[0].type = t;
        g.effect[1].type = static_cast<uint8_t>(8 - t);
        g.effect[0].a = (t == panel::FX_BITCRUSHER) ? 4.0f : 20.0f;
        g.effect[0].b = (t == panel::FX_BITCRUSHER) ? 4.0f : 0.5f;
        list.push_back({std::string("flow_fx") + static_cast<char>('0' + t), g});
    }
    {
        panel::FlowView g = f;
        g.filter[0] = {1, panel::FILTER_HP, 0, 400.0f, 6.0f, 0.7f, 0.0f};
        g.filter[1] = {1, panel::FILTER_BS, 1, 3000.0f, 2.0f, 1.0f, 0.0f};
        g.ceilDb = -9.5f;
        g.masterDb = -6.0f;
        list.push_back({"flow_filters", g});
    }
    {
        panel::FlowView g = f;
        g.filter[0].active = 0;
        g.effect[0].active = 0;
        g.effect[1].active = 0;
        g.reverb.active = 0;
        g.eq.active = 0;
        for (auto& l : g.lfo) l.active = 0;
        list.push_back({"flow_off", g});
    }

    for (const auto& e : list) {
        Screen s;
        panel::FlowRenderer r(s);
        r.open(e.second);
        CHECK(!s.outside, "%s draws outside the panel area", e.first.c_str());
        CHECK(r.same(e.second), "%s: same() after open", e.first.c_str());
        int lit = 0;
        for (uint16_t c : s.px) lit += (c != 0);
        CHECK(lit > 3000, "%s: hardly anything drawn (%d px)", e.first.c_str(), lit);
        if (!folder.empty() && (e.first == "flow" || e.first == "flow_off" || e.first == "flow_filters")) writePng(folder + "/panel_" + e.first + ".png", s);
    }
    for (size_t i = 0; i < list.size(); i++) {
        for (size_t j = 0; j < list.size(); j++) {
            if (i == j) continue;
            Screen a, b;
            panel::FlowRenderer ra(a), rb(b);
            ra.open(list[i].second);
            ra.update(list[j].second);
            rb.open(list[j].second);
            CHECK(a.px == b.px, "flow update %s -> %s differs from a fresh open", list[i].first.c_str(), list[j].first.c_str());
            CHECK(ra.same(list[j].second), "flow same() after update");
        }
    }
    // knob steps: filter cutoff and LFO rate change one box at a time
    {
        Screen a, b;
        panel::FlowRenderer ra(a), rb(b);
        panel::FlowView g = f;
        ra.open(g);
        for (int k = 0; k < 30; k++) {
            g.filter[0].fc = 100.0f * std::pow(1.2f, static_cast<float>(k));
            g.lfo[k % 10].invert ^= 1;
            ra.update(g);
        }
        rb.open(g);
        CHECK(a.px == b.px, "flow sweep leaves junk");
    }
}

int main(int argc, char** argv) {
    for (int i = 0; i < 256; i++) sineTable[i] = 0.5f + 0.5f * std::sin(6.2831853f * i / 256.0f);
    const auto list = examples();
    const std::string folder = (argc > 1) ? argv[1] : "";

    for (const auto& e : list) {
        Screen s;
        panel::Renderer r(s);
        r.open(e.second);
        CHECK(!s.outside, "%s draws outside the panel area", e.first.c_str());
        CHECK(r.same(e.second), "%s: same() after open", e.first.c_str());
        int lit = 0;
        for (uint16_t c : s.px) lit += (c != 0);
        CHECK(lit > 2000, "%s: hardly anything drawn (%d px)", e.first.c_str(), lit);
        if (!folder.empty()) writePng(folder + "/panel_" + e.first + ".png", s);
    }

    // Update from every view to every other of the same kind == a fresh open of the new view.
    for (size_t i = 0; i < list.size(); i++) {
        for (size_t j = 0; j < list.size(); j++) {
            if ((i == j) || (list[i].second.kind != list[j].second.kind)) continue;
            Screen a, b;
            panel::Renderer ra(a), rb(b);
            ra.open(list[i].second);
            if (ra.needsReopen(list[j].second)) {
                a.clear();
                ra.open(list[j].second);
            } else {
                ra.update(list[j].second);
            }
            rb.open(list[j].second);
            CHECK(a.px == b.px, "update %s -> %s differs from a fresh open", list[i].first.c_str(), list[j].first.c_str());
        }
    }

    // Small knob steps (as when turning): FILTER cutoff and EQ gain sweeps through update().
    {
        Screen a, b;
        panel::Renderer ra(a);
        panel::View v = list[0].second;
        ra.open(v);
        for (int k = 0; k < 40; k++) {
            v.filter.fc = 100.0f * std::pow(1.15f, static_cast<float>(k));
            v.filter.q = 0.7f + 0.2f * static_cast<float>(k % 10);
            ra.update(v);
        }
        panel::Renderer rb(b);
        rb.open(v);
        CHECK(a.px == b.px, "filter sweep leaves junk");
    }
    flowChecks(folder);
    std::printf("%s: %d checks, %d failures\n", failures ? "FAILED" : "OK", checks, failures);
    return failures ? 1 : 0;
}
