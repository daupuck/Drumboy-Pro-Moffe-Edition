#ifndef __PANEL_FLOW_GRAPH_H
#define __PANEL_FLOW_GRAPH_H

// Moffe Edition v2.11: GLOBAL DSP view (signal flow). The layout follows the GLOBAL DSP view of
// Randomwaves firmware V1.10 (MIT, see NOTICE): ten LFO boxes on the left, then FILTER 1 / 2 into
// EFFECT 1 / EFFECT 2 / REVERB (in / out bus), EQ and MIX. Rewritten for this firmware as a
// hardware-free renderer like the other panel graphs (a Surface, a plain view), so the host test
// can draw it to a PNG. Each box shows its setting as a small live graph; open() draws everything,
// update() redraws only the boxes whose view changed (each column written whole: no flicker).

#include "Panel.h"

namespace panel {

const uint8_t KIND_FLOW = KIND_PRODUCT + 4;  // panel kind of the DSP view (drawn by FlowRenderer)
const uint8_t kFlowLfoCount = 10;

struct FlowLfo {
    uint8_t active;
    uint8_t invert;
    char rate[6];           // "1/8" (4 characters shown)
    const float* table;     // one cycle, 0..1
    uint16_t tableLen;
};

struct FlowView {
    FilterView filter[2];   // type 0 = no filter selected
    EffectView effect[2];
    ReverbView reverb;
    EqView eq;
    float masterDb;         // MIX: MASTER gain and LIMITER ceiling
    float ceilDb;
    FlowLfo lfo[kFlowLfoCount];
};

void clearFlowView(FlowView& v);  // zero everything (also padding) before filling

class FlowRenderer {
   public:
    explicit FlowRenderer(Surface& surface) : s_(surface), hasDrawn_(false) {}

    // Full draw on a cleared panel area.
    void open(const FlowView& v);
    // Redraws the boxes that changed since the last open / update.
    void update(const FlowView& v);
    // True when v equals what is on screen.
    bool same(const FlowView& v) const;

    enum Box : uint8_t { BOX_FIL1 = 0, BOX_FIL2, BOX_EFF1, BOX_EFF2, BOX_REVERB, BOX_EQ, BOX_MIX, BOX_COUNT };
    static void boxRect(uint8_t id, int16_t& x, int16_t& y, int16_t& w, int16_t& h);
    // Mini graph of a box at u (0..1 across the box): 0..1 (bipolar boxes -1..1).
    static float boxValue(uint8_t id, const FlowView& v, float u);

   private:
    Surface& s_;
    FlowView drawn_;
    bool hasDrawn_;

    bool boxChanged(uint8_t id, const FlowView& a, const FlowView& b) const;
    void drawBox(uint8_t id, const FlowView& v, bool full);
    void drawLfo(uint8_t n, const FlowView& v, bool full);
    void columns(const int16_t* ys, int16_t x0, uint16_t n, int16_t y0, uint16_t h, int16_t fillBase, Color fill, Color curve);
    void fill(int16_t x, int16_t y, int16_t w, int16_t h, Color c);
    void rect(int16_t x, int16_t y, int16_t w, int16_t h, Color c);
};

}  // namespace panel

#endif
