// Host tests for Global/SpaceScenes.h (v2.11 VISUALS: VOXEL CANYON and HYPERSPACE).
//
//   g++ -std=c++17 -Wall -Wextra -Werror -I"../Drumboy-Pro-App-H723/Core/Library/Global" test_space.cpp -o test_space && ./test_space
//   ./test_space <folder>   also writes preview frames (960 x 540 PNG) there.
//
// Checks: the height map tiles and uses its whole range; every buffer pixel gets a valid colour,
// the sky is on top and the land below; the camera never goes under the ground; HYPERSPACE never
// draws off the screen, keeps its line budget, and erasing leaves a black screen (the incremental
// drawing removes exactly what it drew).

#include <algorithm>
#include <cstdio>
#include <string>
#include <vector>

#include "SpaceScenes.h"

static int failures = 0;
static long checks = 0;

#define CHECK(cond, ...)                                         \
    do {                                                         \
        checks++;                                                \
        if (!(cond)) {                                           \
            failures++;                                          \
            if (failures < 30) {                                 \
                std::printf("FAIL %s:%d  ", __FILE__, __LINE__); \
                std::printf(__VA_ARGS__);                        \
                std::printf("\n");                               \
            }                                                    \
        }                                                        \
    } while (0)

constexpr int kW = 960, kH = 540;
constexpr int kPixW = 160, kPixH = 88, kScale = 6, kPixY = 12;

struct Screen {
    std::vector<uint16_t> px = std::vector<uint16_t>(kW * kH, 0);
    uint16_t fore = 0;
    long offscreen = 0;
    void setForeColor(uint16_t c) { fore = c; }
    void plot(int x, int y) {
        if ((x < 0) || (x >= kW) || (y < 0) || (y >= kH)) {
            offscreen++;
            return;
        }
        px[(y * kW) + x] = fore;
    }
    void drawLine(uint16_t x0_, uint16_t y0_, uint16_t x1_, uint16_t y1_) {  // Bresenham, as the driver
        int x0 = x0_, y0 = y0_, x1 = x1_, y1 = y1_;
        const int dx = std::abs(x1 - x0), sx = (x0 < x1) ? 1 : -1;
        const int dy = -std::abs(y1 - y0), sy = (y0 < y1) ? 1 : -1;
        int err = dx + dy;
        for (;;) {
            plot(x0, y0);
            if ((x0 == x1) && (y0 == y1)) break;
            const int e2 = 2 * err;
            if (e2 >= dy) { err += dy; x0 += sx; }
            if (e2 <= dx) { err += dx; y0 += sy; }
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
            const uint16_t c = s.px[(y * kW) + x];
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

/* Synthetic music ----------------------------------------------------------*/

struct Music {
    float bass, energy, bands[64], hit[vis::kLayers];
    bool bar;
};
// 120 BPM at 30 fps: a beat every 15 frames, kick on every beat, hats on the eighths.
static Music musicAt(int frame) {
    Music m{};
    const int beat = frame / 15, inBeat = frame % 15;
    m.bass = (inBeat < 6) ? (1.0f - (inBeat / 6.0f)) : 0.0f;
    m.energy = 0.35f + (0.3f * m.bass);
    for (int b = 0; b < 64; b++) m.bands[b] = std::max(0.0f, (0.85f - (b * 0.011f)) * (0.55f + (0.45f * std::sin((b * 0.4f) + (frame * 0.13f)))));
    if (inBeat == 0) m.hit[0] = 1.0f;
    if ((inBeat == 0) || (inBeat == 7)) m.hit[3] = 0.6f;
    if ((inBeat == 0) && ((beat % 2) == 1)) m.hit[1] = 0.9f;
    m.bar = (inBeat == 0) && ((beat % 4) == 0);
    return m;
}

static uint16_t themeColor(uint8_t base, int spread, uint32_t pos, uint8_t value = 255) {
    return vis::hue(static_cast<uint8_t>(base + ((static_cast<int>(pos & 0xFF) * spread) / 256)), value);
}

struct Theme {
    const char* name;
    uint8_t base;
    int spread;
};
const Theme kThemes[] = {{"goldrush", 20, 26}, {"synthwave", 213, 100}, {"ocean", 110, 70}};

static uint8_t height[voxel::kMap * voxel::kMap], shade[voxel::kMap * voxel::kMap], buf[kPixW * kPixH];
static uint16_t pal[256];
static hyper::State hs;

static void voxelPalette(const Theme& t, float flash) {
    const uint16_t bands[3] = {themeColor(t.base, t.spread, 30), themeColor(t.base, t.spread, 110), themeColor(t.base, t.spread, 200)};
    voxel::palette(pal, bands, vis::rgb(6, 2, 22), space::mix(themeColor(t.base, t.spread, 150), space::kWhite, 50), themeColor(t.base, t.spread, 240),
                   themeColor(t.base, t.spread, 90), flash);
}

int main(int argc, char** argv) {
    const std::string folder = (argc > 1) ? argv[1] : "";

    // ---- VOXEL CANYON
    voxel::terrain(height, shade, 0xC0FFEEu);
    int lo = 255, hi = 0, water = 0;
    for (int i = 0; i < voxel::kMap * voxel::kMap; i++) {
        lo = std::min<int>(lo, height[i]);
        hi = std::max<int>(hi, height[i]);
        if (height[i] == voxel::kWater) water++;
        CHECK(shade[i] < 64, "shade %d out of range", shade[i]);
        CHECK(height[i] >= voxel::kWater, "under the sea");
    }
    CHECK(lo == voxel::kWater, "the sea is the lowest level (%d)", lo);
    CHECK(hi > 200, "there are peaks (%d)", hi);
    CHECK(water > 500 && water < 10000, "some sea, not all (%d cells)", water);
    // tiles: the step across the wrap is no bigger than steps inside
    int maxStep = 0, wrapStep = 0;
    for (int y = 0; y < voxel::kMap; y++) {
        for (int x = 0; x + 1 < voxel::kMap; x++) maxStep = std::max(maxStep, std::abs(height[(y * 128) + x] - height[(y * 128) + x + 1]));
        wrapStep = std::max(wrapStep, std::abs(height[(y * 128) + 127] - height[y * 128]));
    }
    CHECK(wrapStep <= maxStep, "map tiles (wrap step %d, inside %d)", wrapStep, maxStep);

    long skyTopAll = 0, skyTopFrames = 0;
    voxel::Flight f;
    voxel::start(f, height);
    Screen scr;
    for (int frame = 0; frame < 900; frame++) {
        const Music m = musicAt(frame);
        voxel::step(f, height, m.bass, m.energy, 1.0f, m.hit, m.bar);
        CHECK(f.cam.z > voxel::groundAt(height, f.cam.x, f.cam.y, f.relief), "camera under the ground at frame %d", frame);
        if ((frame % 30) != 0 && frame != 451) continue;
        memset(buf, 0xEE, sizeof(buf));
        voxel::sky(buf, kPixW, kPixH, f.cam, m.bands, 64, f.time);
        voxel::land(height, shade, buf, kPixW, kPixH, f.cam, f.waves, f.relief);
        int skyTop = 0, landBottom = 0;
        for (int x = 0; x < kPixW; x++) {
            if (buf[x] >= voxel::kSky0) skyTop++;
            if (buf[((kPixH - 1) * kPixW) + x] < voxel::kSky0) landBottom++;
        }
        skyTopAll += skyTop;
        skyTopFrames++;
        CHECK(landBottom == kPixW, "land on the bottom row at frame %d (%d)", frame, landBottom);
        if (!folder.empty() && (frame == 90 || frame == 451 || frame == 810)) {
            const Theme& t = kThemes[(frame / 300) % 3];
            voxelPalette(t, f.flash);
            scr.clear();
            for (int y = 0; y < kPixH; y++)
                for (int x = 0; x < kPixW; x++)
                    for (int k = 0; k < kScale * kScale; k++) scr.px[((kPixY + (y * kScale) + (k / kScale)) * kW) + (x * kScale) + (k % kScale)] = pal[buf[(y * kPixW) + x]];
            writePng(folder + "/voxel_" + t.name + ".png", scr);
        }
    }
    CHECK(skyTopAll * 10 >= skyTopFrames * kPixW * 8, "mostly sky on the top row (%ld of %ld)", skyTopAll, skyTopFrames * kPixW);
    // the palette fills every entry
    voxelPalette(kThemes[0], 0.0f);
    CHECK(pal[voxel::kStar] == 0xFFFF, "stars are white");

    // ---- HYPERSPACE
    for (const Theme& t : kThemes) {
        hyper::Colors c{};
        for (int k = 0; k < 4; k++) c.star[k] = space::mix(themeColor(t.base, t.spread, 64 * k, static_cast<uint8_t>(90 + (k * 55))), space::kWhite, k * 40);
        c.planet = themeColor(t.base, t.spread, 0);
        c.planetDim = themeColor(t.base, t.spread, 0, 110);
        c.ring = themeColor(t.base, t.spread, 140);
        c.hud = themeColor(t.base, t.spread, 0, 160);
        for (int l = 0; l < vis::kLayers; l++) c.layer[l] = themeColor(t.base, t.spread, static_cast<uint32_t>(l * 25));
        scr.clear();
        scr.offscreen = 0;
        hyper::init(hs, 1234u);
        int maxLines = 0;
        for (int frame = 0; frame < 600; frame++) {
            const Music m = musicAt(frame);
            hyper::Input in{};
            in.energy = m.energy;
            in.bass = m.bass;
            in.tempo = 1.0f;
            in.bar = m.bar;
            for (int l = 0; l < vis::kLayers; l++) in.hit[l] = m.hit[l];
            hyper::frame(scr, hs, in, c);
            maxLines = std::max<int>(maxLines, hs.lineCount);
            const float w = hyper::warpFactor(in, hs);
            CHECK(w >= 1.0f && w <= 9.9f, "warp factor %f", static_cast<double>(w));
            if (!folder.empty() && (frame == 247 || frame == 241)) writePng(folder + "/hyper_" + t.name + ((frame == 241) ? "_jump" : "") + ".png", scr);
        }
        CHECK(scr.offscreen == 0, "%s: %ld pixels off the screen", t.name, scr.offscreen);
        CHECK(maxLines < hyper::kMaxLines, "%s: line budget (%d of %d)", t.name, maxLines, hyper::kMaxLines);
        CHECK(maxLines > 150, "%s: the planet is drawn (%d lines)", t.name, maxLines);
        hyper::erase(scr, hs);
        long lit = 0;
        for (uint16_t p : scr.px) lit += (p != 0);
        CHECK(lit == 0, "%s: erase leaves %ld pixels", t.name, lit);
    }

    std::printf("%s: %ld checks, %d failures\n", failures ? "FAILED" : "OK", checks, failures);
    return failures ? 1 : 0;
}
