#include "Controller.h"
#include "FlowGraph.h"
#include "Panel.h"

// v2.11 CENTER PANEL: live graphs of the sound in the FILTER, EQ, EFFECT, REVERB, LFO, MIXER,
// RHYTHM and METRONOME menus, drawn over the beat grid (x 305-939, y 131-439; the layer names stay).
// The graphs come from Randomwaves firmware V1.10 (Core/Library/Panel, MIT, recoloured). This file
// turns the Moffe/v1.01 settings into their views (physical units) and decides when the panel is
// open. panel_service() runs in the main loop: it builds the view of the current menu and redraws
// only the pixels that changed, so no setter needs to know about the panel.
// Held ADD + HOME shows the DSP view (FlowGraph: every LFO and the whole signal chain) in GLOBAL
// instead of the songs; the same again gives the songs back.

namespace {

// The renderer draws through the Lcd.
class LcdPanelSurface : public panel::Surface {
   public:
    Lcd* lcd = nullptr;
    void column(int16_t x, int16_t y, const panel::Color* colors, uint16_t n) override { lcd->drawColumn(x, y, colors, n); }
    void text(panel::Font font, panel::Align align, panel::Color color, const char* text, uint16_t len, int16_t x, int16_t y) override {
        lcd->setFont((font == panel::FONT_SMALL) ? FONT_05x07 : FONT_07x09);
        lcd->setAlignment((align == panel::ALIGN_LEFT) ? LEFT : ((align == panel::ALIGN_CENTER) ? CENTER : RIGHT));
        lcd->setBackColor(BLACK);
        lcd->setForeColor(color);
        lcd->drawText(text, len, x, y);
    }
};

LcdPanelSurface panelSurface;
panel::Renderer panelRenderer(panelSurface);
panel::FlowRenderer flowRenderer(panelSurface);

// Panel area (the beat grid right of the layer names; y 130 and y 440 are the outer layer lines).
const uint16_t kPanelAreaX = 305;
const uint16_t kPanelAreaY = 131;
const uint16_t kPanelAreaW = 939 - 305 + 1;
const uint16_t kPanelAreaH = 439 - 131 + 1;

}  // namespace

uint8_t Controller::panel_kindForMenu() const {
    /// @brief Which graph the current menu shows (0 = none: the beat grid stays).

    switch (menu) {
        case FILTER_0_MENU:
        case FILTER_1_MENU: return panel::KIND_FILTER;
        case EQ_MENU: return panel::KIND_EQ;
        case EFFECT_0_MENU:
        case EFFECT_1_MENU: return panel::KIND_EFFECT;
        case REVERB_MENU: return panel::KIND_REVERB;
        case LFO_MENU: return panel::KIND_LFO;
        case MIXER_MENU: return panel::KIND_MIXER;
        case RHYTHM_MENU: return panel::KIND_RHYTHM;
        case METRO_MENU: return panel::KIND_METRO;
        case GLOBAL_MENU: return panelFlow ? panel::KIND_FLOW : static_cast<uint8_t>(panel::KIND_NONE);
        default: return panel::KIND_NONE;
    }
}

void Controller::panel_open() {
    /// @brief Clears the beat grid area and draws the panel of the menu from scratch.

    const uint8_t want = panel_kindForMenu();
    panel::View view;
    panel::FlowView flow;
    if (want == panel::KIND_FLOW) {
        panel_buildFlow(flow);
    } else if (!panel_buildView(view)) {
        return;
    }
    panelKind = want;
    lcd.setBackColor(BLACK);
    lcd.clearRect(kPanelAreaX, kPanelAreaY, kPanelAreaW, kPanelAreaH);
    for (uint8_t l = 0; l < kLayerLibrarySize; l++) lcd_drawLayerBox(l);  // the lines now stop at the layer names
    panelSurface.lcd = &lcd;
    if (want == panel::KIND_FLOW) {
        flowRenderer.open(flow);
    } else {
        panelRenderer.open(view);
    }
}

void Controller::panel_close() {
    /// @brief Gives the beat grid back: full layer lines, measure markers and every song lane.

    panelKind = panel::KIND_NONE;
    lcd.setBackColor(BLACK);
    lcd.clearRect(kPanelAreaX, kPanelAreaY, kPanelAreaW, kPanelAreaH);
    for (uint8_t l = 0; l < kLayerLibrarySize; l++) lcd_drawLayerBox(l);
    lcd_drawMeasureBar();
    for (uint8_t l = 0; l < kLayerLibrarySize; l++) lcd_drawSong(l, activeSongBank);
}

void Controller::panel_forget() {
    /// @brief The screen was redrawn by someone else (VISUALS, tests): the panel is not there any
    /// more; the next panel_service() opens it again if the menu still wants it.

    panelKind = panel::KIND_NONE;
}

void Controller::panel_service() {
    /// @brief Main loop, ~25 times a second: opens, updates or closes the panel for the menu.

    if ((HAL_GetTick() - panelTick) < 40) return;
    panelTick = HAL_GetTick();
    if (lcd.isMuted()) {  // VISUALS: the whole screen is theirs
        panelKind = panel::KIND_NONE;
        return;
    }
    const uint8_t want = panelEnabled ? panel_kindForMenu() : static_cast<uint8_t>(panel::KIND_NONE);
    if (want == panel::KIND_NONE) {
        if (panelKind != panel::KIND_NONE) panel_close();
        return;
    }
    if (panelKind != want) {  // the beat grid or another menu's panel is on screen
        panel_open();
        return;
    }
    panelSurface.lcd = &lcd;
    if (want == panel::KIND_FLOW) {
        panel::FlowView flow;
        panel_buildFlow(flow);
        if (!flowRenderer.same(flow)) flowRenderer.update(flow);
        return;
    }
    panel::View view;
    if (!panel_buildView(view)) return;
    if (panelRenderer.needsReopen(view)) {
        panel_open();
        return;
    }
    if (panelRenderer.same(view)) return;
    panelRenderer.update(view);
}

void Controller::panel_toggleFlow() {
    /// @brief Held ADD + HOME in GLOBAL: the DSP view instead of the songs, or the songs back.

    panelFlow = !panelFlow;
    panelTick = HAL_GetTick() - 40;  // at once, not after the next 40 ms tick
}
