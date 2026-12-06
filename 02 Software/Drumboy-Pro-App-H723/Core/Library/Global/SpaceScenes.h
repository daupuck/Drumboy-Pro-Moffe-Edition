#ifndef __SPACE_SCENES_H
#define __SPACE_SCENES_H

// v2.11 VISUALS: the maths and drawing of two styles, kept free of hardware so they are
// host-tested and previewed as PNG (02 Software/Tests/test_space.cpp):
//
//  VOXEL CANYON (namespace voxel): a 90s voxel flight over an endless fractal landscape, drawn in
//      the 160 x 88 buffer of GEISS / MILK TUNNEL (front-to-back column renderer with an
//      occlusion line, the way the early-90s helicopter sims did it). Above it a space-age sky:
//      an aurora made of the spectrum, stars and a ringed planet that turn with the heading.
//      Hits send shock waves rolling across the land.
//  HYPERSPACE (namespace hyper): full-resolution vectors - a warp starfield streaking out of a
//      rotating wireframe planet with rings; hits fire photon rings in the ring plane, every bar
//      a warp jump. Drawn incrementally (the panel has no frame buffer): every frame erases the
//      exact lines of the last one. Templated on the canvas (Lcd on the device, a test screen on
//      the host): it needs setForeColor(uint16_t) and drawLine(x0, y0, x1, y1).

#include <math.h>
#include <stdint.h>
#include <string.h>

#include "Visuals.h"

namespace space {

inline void unpack(uint16_t c, int& r, int& g, int& b) {
    r = ((c >> 11) & 0x1F) << 3;
    g = ((c >> 5) & 0x3F) << 2;
    b = (c & 0x1F) << 3;
}
// a -> b by k / 255.
inline uint16_t mix(uint16_t a, uint16_t b, int k) {
    if (k <= 0) return a;
    if (k >= 255) return b;
    int ar, ag, ab, br, bg, bb;
    unpack(a, ar, ag, ab);
    unpack(b, br, bg, bb);
    return vis::rgb(static_cast<uint8_t>(ar + (((br - ar) * k) / 255)), static_cast<uint8_t>(ag + (((bg - ag) * k) / 255)),
                    static_cast<uint8_t>(ab + (((bb - ab) * k) / 255)));
}
constexpr uint16_t kWhite = 0xFFFF;

}  // namespace space

////////////////////////////////////////////////////////////////////////////////
/* VOXEL CANYON --------------------------------------------------------------*/
////////////////////////////////////////////////////////////////////////////////

namespace voxel {

constexpr int kMap = 128;  // the height map tiles: the world is endless
constexpr int kMask = kMap - 1;
constexpr int kBands = 4;  // water, lowland, highland, peaks
constexpr int kLights = 8;
constexpr int kFog = 5;
// Palette layout (one byte per buffer pixel).
constexpr uint8_t kTerrain0 = 0;   // fog * 32 + band * 8 + light: 0..159
constexpr uint8_t kSky0 = 160;     // 48 steps, top -> horizon
constexpr uint8_t kSkyCount = 48;
constexpr uint8_t kAurora0 = 208;  // 32 steps, faint -> bright
constexpr uint8_t kAuroraCount = 32;
constexpr uint8_t kPlanet0 = 240;  // 15 steps, night side -> lit side
constexpr uint8_t kStar = 255;
constexpr uint8_t kWater = 70;     // height of the sea (map units)
constexpr int kSeaPercent = 22;    // share of the map under the sea
constexpr float kHeightScale = 0.3f;  // map units -> world units (a cell is 2 world units)
constexpr float kScaleY = 34.0f;   // projection: buffer rows per world unit at distance 1
constexpr int kMaxWaves = 8;
constexpr float kFar = 150.0f;     // view distance (world units; 2 per map cell)

struct Wave {  // a shock wave rolling out from the camera
    float r, amp;
    bool on;
};
struct Camera {
    float x, y, heading, z;  // position (world units), heading (radians), height
    int horizon;             // buffer row of the horizon
};

inline uint32_t hash(uint32_t x) {
    x ^= x >> 16;
    x *= 0x7FEB352Du;
    x ^= x >> 15;
    x *= 0x846CA68Bu;
    x ^= x >> 16;
    return x;
}

// Smooth value noise on a lattice of `cells` per map side (wraps, so the map tiles).
inline float noise(int x, int y, int cells, uint32_t seed) {
    const int step = kMap / cells;
    const int ix = x / step, iy = y / step;
    const float fx = static_cast<float>(x - (ix * step)) / static_cast<float>(step);
    const float fy = static_cast<float>(y - (iy * step)) / static_cast<float>(step);
    auto at = [&](int i, int j) -> float {
        const uint32_t h = hash(seed ^ (static_cast<uint32_t>(i % cells) * 0x9E3779B1u) ^ (static_cast<uint32_t>(j % cells) * 0x85EBCA77u) ^ (static_cast<uint32_t>(cells) << 24));
        return static_cast<float>(h & 0xFFFF) / 65535.0f;
    };
    const float sx = fx * fx * (3.0f - (2.0f * fx));
    const float sy = fy * fy * (3.0f - (2.0f * fy));
    const float a = at(ix, iy) + ((at(ix + 1, iy) - at(ix, iy)) * sx);
    const float b = at(ix, iy + 1) + ((at(ix + 1, iy + 1) - at(ix, iy + 1)) * sx);
    return a + ((b - a) * sy);
}

// The landscape: five octaves of noise, valleys flattened and peaks sharpened, the sea at
// kWater. shade = light 0..63 (sun from the far corner; glints on the water). The renderer
// reads both maps with bilinear filtering and takes the band (sea / low / high / peak) from the
// filtered height, so close land is smooth instead of blocky.
inline void terrain(uint8_t* height, uint8_t* shade, uint32_t seed) {
    for (int y = 0; y < kMap; y++) {
        for (int x = 0; x < kMap; x++) {
            float n = 0.0f, amp = 0.5f;
            for (int o = 0, cells = 4; o < 5; o++, cells *= 2) {
                n += noise(x, y, cells, seed + static_cast<uint32_t>(o)) * amp;
                amp *= 0.5f;
            }
            n = (n < 0.0f) ? 0.0f : ((n > 1.0f) ? 1.0f : n);
            height[(y * kMap) + x] = static_cast<uint8_t>(n * 255.0f);
        }
    }
    // Remap by the histogram: the lowest kSeaShare is sea, the rest rises with steep tops to 255.
    uint32_t histo[256] = {0};
    for (int i = 0; i < kMap * kMap; i++) histo[height[i]]++;
    int sea = 0, top = 255;
    for (uint32_t acc = 0; sea < 255; sea++) {
        acc += histo[sea];
        if (acc >= static_cast<uint32_t>((kMap * kMap * kSeaPercent) / 100)) break;
    }
    while ((top > sea + 1) && (histo[top] == 0)) top--;
    for (int i = 0; i < kMap * kMap; i++) {
        const int v = height[i];
        if (v <= sea) {
            height[i] = static_cast<uint8_t>((v * kWater) / ((sea > 0) ? sea : 1));
        } else {
            float t = static_cast<float>(v - sea) / static_cast<float>(top - sea);
            t = (t > 1.0f) ? 1.0f : t;
            t = t * sqrtf(t);  // flat lowlands, steep peaks
            height[i] = static_cast<uint8_t>(kWater + 1 + static_cast<int>(t * static_cast<float>(254 - kWater)));
        }
    }
    for (int y = 0; y < kMap; y++) {
        for (int x = 0; x < kMap; x++) {
            const int i = (y * kMap) + x;
            const int h = height[i];
            int light;
            if (h <= kWater) {  // calm water with a few glints
                light = ((hash(static_cast<uint32_t>(i) ^ seed) & 15) == 0) ? 63 : static_cast<int>(18 + ((hash(static_cast<uint32_t>(i) * 3u) >> 8) & 7));
            } else {  // sun from the far corner, peaks a little brighter
                const int slope = h - height[(((y + 1) & kMask) * kMap) + ((x + 1) & kMask)];
                const int grain = static_cast<int>(hash(static_cast<uint32_t>(i) ^ (seed * 31u)) % 17u) - 8;  // texture
                light = 30 + (slope * 3) + ((h - 160) / 10) + grain;
                light = (light < 0) ? 0 : ((light > 63) ? 63 : light);
            }
            shade[i] = static_cast<uint8_t>(light);
        }
    }
    for (int i = 0; i < kMap * kMap; i++) {
        if (height[i] < kWater) height[i] = kWater;  // the sea is flat
    }
}

// band: lowland, highland, peaks colours (the sea takes the sky); fog fades into `horizon`.
inline void palette(uint16_t* pal, const uint16_t band[3], uint16_t skyTop, uint16_t horizon, uint16_t aurora, uint16_t planet, float flash) {
    for (int f = 0; f < kFog; f++) {
        for (int b = 0; b < kBands; b++) {
            for (int l = 0; l < kLights; l++) {
                uint16_t c;
                if (b == 0) {
                    c = space::mix(vis::dim(horizon, 70), horizon, (l * 255) / 10);  // the sea mirrors the glow
                    if (l == 7) c = space::mix(horizon, space::kWhite, 200);
                } else {
                    c = vis::dim(band[b - 1], static_cast<uint8_t>(60 + (l * 27)));
                    if ((b == 3) && (l >= 5)) c = space::mix(c, space::kWhite, (l - 4) * 60);  // snow
                }
                c = space::mix(c, horizon, (f * 215) / (kFog - 1));
                pal[kTerrain0 + (f * 32) + (b * kLights) + l] = c;
            }
        }
    }
    for (int k = 0; k < kSkyCount; k++) {
        const int t = (k * 255) / (kSkyCount - 1);
        pal[kSky0 + k] = space::mix(skyTop, horizon, (t * t) / 255);
    }
    for (int k = 0; k < kAuroraCount; k++) pal[kAurora0 + k] = space::mix(vis::dim(aurora, 40), space::mix(aurora, space::kWhite, 90), (k * 255) / (kAuroraCount - 1));
    for (int k = 0; k < 15; k++) pal[kPlanet0 + k] = space::mix(vis::dim(planet, 25), space::mix(planet, space::kWhite, 70), (k * 255) / 14);
    pal[kStar] = space::kWhite;
    if (flash > 0.01f) {
        const int k = static_cast<int>(flash * 150.0f);
        for (int i = 0; i < 256; i++) pal[i] = space::mix(pal[i], space::kWhite, k);
    }
}

// The sky: gradient, aurora from the spectrum, stars and the ringed planet. Everything above
// the land turns with the heading (the sky wraps every 2 pi = skyW buffer pixels).
inline void sky(uint8_t* out, int w, int h, const Camera& cam, const float* bands, int bandCount, float time) {
    const int hz = (cam.horizon < 2) ? 2 : cam.horizon;
    for (int y = 0; y < h; y++) {
        int k = (y * (kSkyCount - 1)) / hz;
        if (k > kSkyCount - 1) k = kSkyCount - 1;
        memset(out + (y * w), kSky0 + k, static_cast<size_t>(w));
    }
    constexpr int skyW = 720;
    float turns = cam.heading / 6.2831853f;
    turns -= floorf(turns);
    const int pan = static_cast<int>(turns * skyW);
    // aurora: curtains with a bright lower edge that waves; how far they reach up and how bright
    // they are is the spectrum (the bands spread smoothly over half the sky, bass to treble)
    for (int x = 0; x < w; x++) {
        const int sx = (x + pan) % skyW;
        const float pos = static_cast<float>(sx % (skyW / 2)) * (static_cast<float>(bandCount - 1) / static_cast<float>(skyW / 2));
        const int b0 = static_cast<int>(pos);
        const int b1 = (b0 + 1 < bandCount) ? b0 + 1 : b0;
        const float a = bands[b0] + ((bands[b1] - bands[b0]) * (pos - static_cast<float>(b0)));
        const float wave = sinf((sx * 0.045f) + time) + (0.5f * sinf((sx * 0.13f) - (time * 1.3f)));
        const int edge = (hz * 55 / 100) + static_cast<int>(wave * 3.0f);
        const float glow = a * (0.7f + (0.3f * sinf((sx * 0.31f) + (time * 2.1f))));
        const int len = static_cast<int>(glow * static_cast<float>(edge - 1));
        for (int k = 0; k < len; k++) {
            const int y = edge - k;
            if (y < 1) break;
            const int v = static_cast<int>(static_cast<float>(kAuroraCount - 1) * glow * (1.0f - (static_cast<float>(k) / static_cast<float>(len))));
            if (v <= 0) continue;
            out[(y * w) + x] = static_cast<uint8_t>(kAurora0 + ((v > kAuroraCount - 1) ? kAuroraCount - 1 : v));
        }
    }
    // stars (not over the aurora)
    for (uint32_t k = 0; k < 90; k++) {
        const uint32_t r = hash(k * 7919u + 17u);
        const int sx = static_cast<int>(r % skyW) - pan;
        const int x = (sx < 0) ? sx + skyW : sx;
        const int y = static_cast<int>((r >> 12) % static_cast<uint32_t>(hz - 4));
        if ((x >= w) || (y < 1)) continue;
        uint8_t& p = out[(y * w) + x];
        if ((p < kAurora0) && (((k + static_cast<uint32_t>(time * 3.0f)) % 7) != 0)) p = kStar;  // some twinkle
    }
    // the planet: lit from the left, banded, with a tilted ring
    const int pr = 13;
    int pcx = 470 - pan;
    if (pcx < -(skyW / 2)) pcx += skyW;
    const int pcy = (hz * 56) / 100;
    if ((pcx > -3 * pr) && (pcx < w + (3 * pr))) {
        auto ringAt = [&](bool front) {
            for (int a = 0; a < 220; a++) {
                const float t = static_cast<float>(a) * (6.2831853f / 220.0f);
                const bool isFront = sinf(t) > 0.0f;
                if (isFront != front) continue;
                for (int rr = 0; rr < 3; rr++) {
                    const float rad = static_cast<float>(pr) * (1.45f + (rr * 0.18f));
                    const float rx = cosf(t) * rad, ry = sinf(t) * rad * 0.28f;
                    const int x = pcx + static_cast<int>((rx * 0.96f) - (ry * 0.6f));
                    const int y = pcy + static_cast<int>((rx * 0.16f) + ry);
                    if ((x < 0) || (x >= w) || (y < 0) || (y >= hz)) continue;
                    const int dx = x - pcx, dy = y - pcy;
                    if (!front && ((dx * dx) + (dy * dy) < pr * pr)) continue;  // behind the planet
                    out[(y * w) + x] = static_cast<uint8_t>(kPlanet0 + 8 + (rr * 3));
                }
            }
        };
        ringAt(false);
        for (int y = -pr; y <= pr; y++) {
            for (int x = -pr; x <= pr; x++) {
                const int d2 = (x * x) + (y * y);
                if (d2 > pr * pr) continue;
                const int px = pcx + x, py = pcy + y;
                if ((px < 0) || (px >= w) || (py < 0) || (py >= hz)) continue;
                const float nx = static_cast<float>(x) / pr, ny = static_cast<float>(y) / pr;
                const float nz = sqrtf(fmaxf(0.0f, 1.0f - (nx * nx) - (ny * ny)));
                float l = (-0.75f * nx) + (-0.35f * ny) + (0.55f * nz);
                l += 0.12f * sinf((ny * 11.0f) + (nx * 1.5f));  // cloud bands
                int v = static_cast<int>((l + 0.2f) * 12.0f);
                v = (v < 0) ? 0 : ((v > 14) ? 14 : v);
                out[(py * w) + px] = static_cast<uint8_t>(kPlanet0 + v);
            }
        }
        ringAt(true);
    }
}

// Bilinear height and light at world position (x, y).
inline void sample(const uint8_t* height, const uint8_t* shade, float x, float y, float& h, float& l) {
    const float gx = x * 0.5f, gy = y * 0.5f;
    const float fx = floorf(gx), fy = floorf(gy);
    const float ax = gx - fx, ay = gy - fy;
    const int x0 = static_cast<int>(fx) & kMask, y0 = static_cast<int>(fy) & kMask;
    const int x1 = (x0 + 1) & kMask, y1 = (y0 + 1) & kMask;
    const int i00 = (y0 * kMap) + x0, i10 = (y0 * kMap) + x1, i01 = (y1 * kMap) + x0, i11 = (y1 * kMap) + x1;
    const float w00 = (1.0f - ax) * (1.0f - ay), w10 = ax * (1.0f - ay), w01 = (1.0f - ax) * ay, w11 = ax * ay;
    h = (height[i00] * w00) + (height[i10] * w10) + (height[i01] * w01) + (height[i11] * w11);
    l = (shade[i00] * w00) + (shade[i10] * w10) + (shade[i01] * w01) + (shade[i11] * w11);
}

// The land, front to back: each column keeps the highest row drawn so far (the occlusion line)
// and only fills what is above it. `relief` scales the heights (the land breathes with the
// bass); waves add a ridge at their distance.
inline void land(const uint8_t* height, const uint8_t* shade, uint8_t* out, int w, int h, const Camera& cam, const Wave* waves, float relief) {
    int16_t ybuf[256];
    for (int x = 0; x < w; x++) ybuf[x] = static_cast<int16_t>(h);
    const float fx = cosf(cam.heading), fy = sinf(cam.heading);
    const float rx = -fy, ry = fx;
    constexpr float kTan = 0.62f;     // half the field of view
    float z = 1.0f, dz = 0.35f;
    while (z < kFar) {
        int fog = static_cast<int>((z / kFar) * (kFog + 0.6f));
        if (fog > kFog - 1) fog = kFog - 1;
        float bump = 0.0f;
        for (int k = 0; k < kMaxWaves; k++) {
            if (!waves[k].on) continue;
            const float d = fabsf(z - waves[k].r);
            if (d < 9.0f) bump += waves[k].amp * (1.0f - (d / 9.0f));
        }
        const float lx = cam.x + (fx * z) - (rx * z * kTan);
        const float ly = cam.y + (fy * z) - (ry * z * kTan);
        const float stepX = (rx * z * kTan * 2.0f) / static_cast<float>(w);
        const float stepY = (ry * z * kTan * 2.0f) / static_cast<float>(w);
        const float invZ = kScaleY / z;
        float px = lx, py = ly;
        const uint8_t fogBase = static_cast<uint8_t>(kTerrain0 + (fog * 32));
        const int dither = static_cast<int>(z) & 1;
        for (int x = 0; x < w; x++, px += stepX, py += stepY) {
            float hm, lm;
            sample(height, shade, px, py, hm, lm);
            const float hh = (hm * relief * kHeightScale) + ((hm > kWater + 0.5f) ? bump : bump * 0.35f);
            int sy = static_cast<int>(((cam.z - hh) * invZ)) + cam.horizon;
            if (sy < 0) sy = 0;
            if (sy >= ybuf[x]) continue;
            const int band = (hm <= kWater + 0.5f) ? 0 : ((hm < 125.0f) ? 1 : ((hm < 190.0f) ? 2 : 3));
            int light = (static_cast<int>(lm) + (((x + dither) & 1) * 4)) >> 3;
            light = (light > kLights - 1) ? kLights - 1 : light;
            const uint8_t c = static_cast<uint8_t>(fogBase + (band * kLights) + light);
            for (int y = sy; y < ybuf[x]; y++) out[(y * w) + x] = c;
            ybuf[x] = static_cast<int16_t>(sy);
        }
        z += dz;
        dz *= 1.022f;
    }
}

// Height of the land under (x, y), as the renderer sees it.
inline float groundAt(const uint8_t* height, float x, float y, float relief) {
    const int mx = static_cast<int>(floorf(x * 0.5f)) & kMask;
    const int my = static_cast<int>(floorf(y * 0.5f)) & kMask;
    const int m = height[(my * kMap) + mx];
    const int n = height[(my * kMap) + ((mx + 1) & kMask)];
    const int o = height[(((my + 1) & kMask) * kMap) + mx];
    const int p = height[(((my + 1) & kMask) * kMap) + ((mx + 1) & kMask)];
    const int top = (m > n) ? ((m > o) ? ((m > p) ? m : p) : ((o > p) ? o : p)) : ((n > o) ? ((n > p) ? n : p) : ((o > p) ? o : p));
    return static_cast<float>(top) * relief * kHeightScale;  // the highest corner: never under the filtered land
}

// The flight: steering, speed, altitude, shock waves and the bar flash, one step per frame.
struct Flight {
    Camera cam;
    Wave waves[kMaxWaves];
    float time, relief, flash;
};

inline void start(Flight& f, const uint8_t* height) {
    memset(&f, 0, sizeof(f));
    f.cam.x = 40.0f;
    f.cam.y = 40.0f;
    f.relief = 0.8f;
    f.cam.z = groundAt(height, f.cam.x, f.cam.y, f.relief) + 20.0f;
    f.cam.horizon = 32;
}

// bass / energy 0..1, tempo 1 = 120 BPM, hits: this frame's velocities (vis::kLayers).
inline void step(Flight& f, const uint8_t* height, float bass, float energy, float tempo, const float* hits, bool bar) {
    f.time += 0.033f;
    f.cam.heading += (0.011f * sinf(f.time * 0.19f)) + (0.004f * sinf(f.time * 0.071f));
    const float speed = (0.7f * tempo) + (energy * 1.6f);
    f.cam.x += cosf(f.cam.heading) * speed;
    f.cam.y += sinf(f.cam.heading) * speed;
    f.relief = 0.8f + (bass * 0.35f);
    // fly over the next hills, not into them
    float ground = groundAt(height, f.cam.x, f.cam.y, f.relief);
    for (int k = 1; k <= 4; k++) {
        const float d = static_cast<float>(k * k) * 3.0f;
        const float g = groundAt(height, f.cam.x + (cosf(f.cam.heading) * d), f.cam.y + (sinf(f.cam.heading) * d), f.relief);
        if (g > ground) ground = g;
    }
    const float target = ground + 16.0f + (bass * 5.0f);
    f.cam.z += (target - f.cam.z) * ((target > f.cam.z) ? 0.25f : 0.06f);
    const float floor = groundAt(height, f.cam.x, f.cam.y, f.relief) + 6.0f;
    if (f.cam.z < floor) f.cam.z = floor;
    f.cam.horizon = 30 + static_cast<int>(sinf(f.time * 0.43f) * 3.0f);
    for (int l = 0; l < vis::kLayers; l++) {
        if (hits[l] <= 0.0f) continue;
        int slot = 0;
        for (int k = 0; k < kMaxWaves; k++) {
            if (!f.waves[k].on) { slot = k; break; }
            if (f.waves[k].r > f.waves[slot].r) slot = k;
        }
        f.waves[slot] = {3.0f, 2.0f + (hits[l] * 6.0f), true};
    }
    for (int k = 0; k < kMaxWaves; k++) {
        if (!f.waves[k].on) continue;
        f.waves[k].r += 2.4f + speed;
        f.waves[k].amp *= 0.975f;
        if (f.waves[k].r > kFar) f.waves[k].on = false;
    }
    if (bar) f.flash = 1.0f;
    f.flash *= 0.8f;
}

}  // namespace voxel

////////////////////////////////////////////////////////////////////////////////
/* HYPERSPACE ----------------------------------------------------------------*/
////////////////////////////////////////////////////////////////////////////////

namespace hyper {

constexpr int kW = 960, kH = 540;
constexpr int kTop = 16, kBottom = kH - 34;  // stars stay out of the hint line and the HUD text
constexpr int kCx = 480, kCy = 262;
constexpr int kStars = 120;
constexpr int kRipples = 6;
constexpr int kMeridians = 12, kMerSegs = 10, kParallels = 5, kParSegs = 20, kRingSegs = 40, kRippleSegs = 36, kLimbSegs = 40;
constexpr int kMaxLines = (kMeridians * kMerSegs) + (kParallels * kParSegs) + (2 * kRingSegs) + (kRipples * kRippleSegs) + kLimbSegs + 16;
constexpr float kFocal = 300.0f;
constexpr float kSpawnZ = 4.0f;
constexpr float kNearZ = 0.15f;
constexpr float kTilt = 0.42f;  // the planet's axis leans towards the viewer

struct Line {
    int16_t x0, y0, x1, y1;
};
struct Ripple {
    float r;    // radius in planet radii
    uint16_t c;
    bool on;
};
struct State {
    float x[kStars], y[kStars], z[kStars];
    Line star[kStars];
    bool starOn[kStars];
    Line lines[kMaxLines];
    uint16_t lineCount;
    Ripple ripple[kRipples];
    float rot, boost;
    uint32_t rng;
};
struct Input {
    float energy, bass, tempo;  // tempo: 1 = 120 BPM
    bool bar;                   // a new bar: warp jump
    float hit[vis::kLayers];    // velocity of this frame's hits
};
struct Colors {
    uint16_t star[4];           // far .. near
    uint16_t planet, planetDim, ring, hud;
    uint16_t layer[vis::kLayers];
};

inline float rnd(State& s) {
    s.rng ^= s.rng << 13;
    s.rng ^= s.rng >> 17;
    s.rng ^= s.rng << 5;
    return static_cast<float>(s.rng >> 8) / 16777216.0f;
}
inline void spawn(State& s, int i, float z) {
    do {
        s.x[i] = (rnd(s) * 3.2f) - 1.6f;
        s.y[i] = (rnd(s) * 2.0f) - 1.0f;
    } while ((fabsf(s.x[i]) < 0.12f) && (fabsf(s.y[i]) < 0.12f));
    s.z[i] = z;
}

inline void init(State& s, uint32_t seed) {
    memset(&s, 0, sizeof(s));
    s.rng = (seed == 0) ? 0x2545F491u : seed;
    for (int i = 0; i < kStars; i++) spawn(s, i, kNearZ + (rnd(s) * (kSpawnZ - kNearZ)));
}

inline bool onScreen(int x, int y) { return (x >= 0) && (x < kW) && (y >= 0) && (y < kH); }

template <class D>
inline void put(D& d, const Line& l, uint16_t c) {
    d.setForeColor(c);
    d.drawLine(static_cast<uint16_t>(l.x0), static_cast<uint16_t>(l.y0), static_cast<uint16_t>(l.x1), static_cast<uint16_t>(l.y1));
}

// Erases everything the last frame drew (also used when the style is left).
template <class D>
inline void erase(D& d, State& s) {
    for (int i = 0; i < kStars; i++) {
        if (s.starOn[i]) put(d, s.star[i], 0);
        s.starOn[i] = false;
    }
    for (int k = 0; k < s.lineCount; k++) put(d, s.lines[k], 0);
    s.lineCount = 0;
}

template <class D>
inline void frame(D& d, State& s, const Input& in, const Colors& c) {
    erase(d, s);

    // ---- the planet's size and spin
    const float R = 92.0f + (in.bass * 26.0f);
    s.rot += 0.008f + (in.energy * 0.03f);
    if (in.bar) s.boost = 1.0f;
    const float ct = cosf(kTilt), st = sinf(kTilt);
    // a point on the unit sphere (or the ring plane) -> screen, with its depth (> 0 = front)
    auto proj = [&](float x, float y, float z, int& sx, int& sy) -> float {
        const float y2 = (y * ct) - (z * st);
        const float z2 = (y * st) + (z * ct);
        sx = kCx + static_cast<int>(x * R);
        sy = kCy - static_cast<int>(y2 * R);
        return z2;
    };
    auto add = [&](int x0, int y0, int x1, int y1, uint16_t col) {
        if ((s.lineCount >= kMaxLines) || !onScreen(x0, y0) || !onScreen(x1, y1)) return;
        Line& l = s.lines[s.lineCount++];
        l = {static_cast<int16_t>(x0), static_cast<int16_t>(y0), static_cast<int16_t>(x1), static_cast<int16_t>(y1)};
        put(d, l, col);
    };

    // ---- stars: radial streaks, longer on the bass and on a warp jump; hidden behind the planet
    const float speed = (0.022f * in.tempo) + (in.energy * 0.07f) + (s.boost * 0.22f);
    const float trail = 2.5f + (s.boost * 10.0f) + (in.bass * 3.0f);
    const float hide = R * 1.02f;
    for (int i = 0; i < kStars; i++) {
        s.z[i] -= speed * (0.6f + (0.4f * (1.0f - (s.z[i] / kSpawnZ))));
        if (s.z[i] < kNearZ) spawn(s, i, kSpawnZ);
        const float hx = s.x[i] / s.z[i] * kFocal, hy = s.y[i] / s.z[i] * kFocal;
        const float tz = s.z[i] + (speed * trail);
        float tx = s.x[i] / tz * kFocal, ty = s.y[i] / tz * kFocal;
        const int x1 = kCx + static_cast<int>(hx), y1 = kCy + static_cast<int>(hy);
        if ((x1 < 0) || (x1 >= kW) || (y1 < kTop) || (y1 >= kBottom)) {
            spawn(s, i, kSpawnZ);
            continue;
        }
        const float hd = sqrtf((hx * hx) + (hy * hy));
        if (hd <= hide) continue;  // behind the planet
        const float td = sqrtf((tx * tx) + (ty * ty));
        if (td < hide) {  // clip the tail at the planet's edge
            tx = hx * (hide / hd);
            ty = hy * (hide / hd);
        }
        // cap the streak at 90 px
        float lx = hx - tx, ly = hy - ty;
        const float len = sqrtf((lx * lx) + (ly * ly));
        if (len > 90.0f) {
            tx = hx - (lx * (90.0f / len));
            ty = hy - (ly * (90.0f / len));
        }
        const float nearness = 1.0f - (s.z[i] / kSpawnZ);
        int k = static_cast<int>(nearness * 4.0f);
        k = (k < 0) ? 0 : ((k > 3) ? 3 : k);
        const uint16_t col = (s.boost > 0.5f) ? space::mix(c.star[k], space::kWhite, 160) : c.star[k];
        s.star[i] = {static_cast<int16_t>(kCx + static_cast<int>(tx)), static_cast<int16_t>(kCy + static_cast<int>(ty)), static_cast<int16_t>(x1), static_cast<int16_t>(y1)};
        put(d, s.star[i], col);
        s.starOn[i] = true;
    }
    s.boost *= 0.88f;

    // ---- the rings and photon rings behind the planet, the planet, then everything in front
    for (uint8_t l = 0; l < vis::kLayers; l++) {
        if (in.hit[l] <= 0.0f) continue;
        int slot = 0;
        for (int k = 0; k < kRipples; k++) {
            if (!s.ripple[k].on) { slot = k; break; }
            if (s.ripple[k].r > s.ripple[slot].r) slot = k;
        }
        s.ripple[slot] = {1.15f, c.layer[l], true};
    }
    auto ringPass = [&](float rad, int segs, uint16_t col, bool front) {
        int px = 0, py = 0;
        float pz = 0.0f;
        for (int k = 0; k <= segs; k++) {
            const float a = (static_cast<float>(k) * 6.2831853f) / static_cast<float>(segs);
            int x, y;
            const float z = proj(cosf(a) * rad, 0.0f, sinf(a) * rad, x, y);
            if (k > 0) {
                const bool segFront = (z + pz) > 0.0f;
                const int mx = ((x + px) / 2) - kCx, my = ((y + py) / 2) - kCy;
                const bool covered = !segFront && ((static_cast<float>((mx * mx) + (my * my))) < (R * R));
                if ((segFront == front) && !covered) add(px, py, x, y, col);
            }
            px = x;
            py = y;
            pz = z;
        }
    };
    auto rings = [&](bool front) {
        ringPass(1.55f, kRingSegs, c.ring, front);
        ringPass(1.85f, kRingSegs, vis::dim(c.ring, 170), front);
        for (int k = 0; k < kRipples; k++) {
            if (!s.ripple[k].on) continue;
            const uint8_t fade = static_cast<uint8_t>(255.0f * fmaxf(0.0f, 1.0f - ((s.ripple[k].r - 1.15f) / 3.0f)));
            ringPass(s.ripple[k].r, kRippleSegs, vis::dim(s.ripple[k].c, fade), front);
        }
    };
    rings(false);
    // the sphere: only its front half, brighter where it faces you
    for (int m = 0; m < kMeridians; m++) {
        const float lon = s.rot + ((static_cast<float>(m) * 6.2831853f) / kMeridians);
        int px = 0, py = 0;
        float pz = 0.0f;
        for (int k = 0; k <= kMerSegs; k++) {
            const float lat = -1.5707963f + ((static_cast<float>(k) * 3.1415926f) / kMerSegs);
            int x, y;
            const float z = proj(cosf(lat) * cosf(lon), sinf(lat), cosf(lat) * sinf(lon), x, y);
            if ((k > 0) && (z > 0.0f) && (pz > 0.0f)) add(px, py, x, y, ((z + pz) > 1.1f) ? c.planet : c.planetDim);
            px = x;
            py = y;
            pz = z;
        }
    }
    for (int p = 1; p <= kParallels; p++) {
        const float lat = -1.5707963f + ((static_cast<float>(p) * 3.1415926f) / (kParallels + 1));
        int px = 0, py = 0;
        float pz = 0.0f;
        for (int k = 0; k <= kParSegs; k++) {
            const float lon = (static_cast<float>(k) * 6.2831853f) / kParSegs;
            int x, y;
            const float z = proj(cosf(lat) * cosf(lon), sinf(lat), cosf(lat) * sinf(lon), x, y);
            if ((k > 0) && (z > 0.0f) && (pz > 0.0f)) add(px, py, x, y, ((z + pz) > 1.1f) ? c.planet : c.planetDim);
            px = x;
            py = y;
            pz = z;
        }
    }
    {  // the limb, so the planet reads as a solid ball
        int px = kCx + static_cast<int>(R), py = kCy;
        for (int k = 1; k <= kLimbSegs; k++) {
            const float a = (static_cast<float>(k) * 6.2831853f) / kLimbSegs;
            const int x = kCx + static_cast<int>(cosf(a) * R), y = kCy - static_cast<int>(sinf(a) * R);
            add(px, py, x, y, c.planet);
            px = x;
            py = y;
        }
    }
    rings(true);
    for (int k = 0; k < kRipples; k++) {
        if (!s.ripple[k].on) continue;
        s.ripple[k].r += 0.05f + (in.energy * 0.06f);
        if (s.ripple[k].r > 4.15f) s.ripple[k].on = false;
    }

    // ---- HUD brackets in the corners (stars may have cut them)
    const int bx0 = 24, bx1 = kW - 25, by0 = kTop + 4, by1 = kBottom - 4, L = 40;
    add(bx0, by0, bx0 + L, by0, c.hud);
    add(bx0, by0, bx0, by0 + L, c.hud);
    add(bx1, by0, bx1 - L, by0, c.hud);
    add(bx1, by0, bx1, by0 + L, c.hud);
    add(bx0, by1, bx0 + L, by1, c.hud);
    add(bx0, by1, bx0, by1 - L, c.hud);
    add(bx1, by1, bx1 - L, by1, c.hud);
    add(bx1, by1, bx1, by1 - L, c.hud);
}

// WARP factor for the HUD: tempo and energy, 1.0 .. 9.9.
inline float warpFactor(const Input& in, const State& s) {
    const float w = 1.0f + (in.tempo * 2.6f) + (in.energy * 4.0f) + (s.boost * 3.0f);
    return (w > 9.9f) ? 9.9f : w;
}

}  // namespace hyper

#endif
