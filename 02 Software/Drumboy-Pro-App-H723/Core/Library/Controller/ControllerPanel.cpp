#include "Controller.h"
#include "FlowGraph.h"
#include "Panel.h"

// v2.11 CENTER PANEL: live graphs of the sound in the FILTER, EQ, EFFECT, REVERB, LFO, MIXER,
// RHYTHM, METRONOME and IO (SYNC) menus, drawn over the beat grid (x 305-939, y 131-439; the layer names stay).
// The graphs come from Randomwaves firmware V1.10 (Core/Library/Panel, MIT, recoloured). This file
// turns the Moffe/v1.01 settings into their views (physical units) and decides when the panel is
// open. panel_service() runs in the main loop: it builds the view of the current menu and redraws
// only the pixels that changed, so no setter needs to know about the panel.
// Held ADD + HOME in GLOBAL steps through the songs, the DSP view (FlowGraph: every LFO and the
// whole signal chain) and ABOUT (firmware, hardware, SD card, SYNC / MIDI, CPU).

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

const uint8_t KIND_ABOUT = panel::KIND_PRODUCT + 5;  // GLOBAL ABOUT (drawn here, no Renderer)
const uint8_t kAboutRows = 5;
const uint16_t kAboutColX[2] = {319, 631};
const uint16_t kAboutColRightX[2] = {591, 903};
const uint16_t kAboutRowY = 226;
const uint16_t kAboutRowPitch = 26;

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
        case IO_MENU: return panel::KIND_SYNC;
        case GLOBAL_MENU: return (panelGlobalView == 1) ? panel::KIND_FLOW : ((panelGlobalView == 2) ? KIND_ABOUT : static_cast<uint8_t>(panel::KIND_NONE));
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
    } else if (want == KIND_ABOUT) {
        // drawn below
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
    } else if (want == KIND_ABOUT) {
        panel_drawAbout(true);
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
    if (want == KIND_ABOUT) {
        panel_drawAbout(false);
        return;
    }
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
    /// @brief Held ADD + HOME in GLOBAL: songs -> DSP view -> ABOUT -> songs.

    panelGlobalView = (panelGlobalView + 1) % 3;
    panelTick = HAL_GetTick() - 40;  // at once, not after the next 40 ms tick
}

void Controller::panel_drawAbout(bool full) {
    /// @brief GLOBAL ABOUT in the panel area: title, two columns of five rows (label grey, value
    /// white right-aligned) and the credits. full: everything (the area was cleared); otherwise
    /// only the values, and only when one of them changed (SYNC / MIDI settings, CPU load).

    char v[kAboutRows * 2][20];
    panel_aboutValues(v);
    uint32_t key = 2166136261u;  // FNV-1a over the values
    for (uint8_t i = 0; i < kAboutRows * 2; i++) {
        for (const char* c = v[i]; *c; c++) key = (key ^ static_cast<uint8_t>(*c)) * 16777619u;
    }
    if (!full && (key == panelAboutKey)) return;
    panelAboutKey = key;

    lcd.setBackColor(BLACK);
    if (full) {
        lcd.setAlignment(LEFT);
        lcd.setFont(FONT_10x14);
        lcd.setForeColor(WHITE);
        lcd.drawText("DRUMBOY PRO", 11, kAboutColX[0], 152);
        lcd.setFont(FONT_05x07);
        lcd.setForeColor(kAccentColor);
        char ed[32];
        snprintf(ed, sizeof(ed), "%s EDITION V%u.%02u", kEditionName, static_cast<unsigned>(kVersionMajor), static_cast<unsigned>(kVersionMinor));
        lcd.drawText(ed, static_cast<uint8_t>(strlen(ed)), kAboutColX[0], 176);
        lcd.setForeColor(GRAY_35);
        for (uint16_t x = kAboutColX[0]; x <= kAboutColRightX[1]; x += 3) {
            lcd.drawPixel(x, 200);
            lcd.drawPixel(x, kAboutRowY + (kAboutRows * kAboutRowPitch) - 6);
        }
        static const char* const kLabel[kAboutRows * 2] = {"FIRMWARE", "BASED ON", "PROCESSOR", "AUDIO", "SD CARD",
                                                           "SYNC IN", "SYNC OUT", "MIDI IN", "MIDI OUT", "CPU"};
        lcd.setForeColor(GRAY_50);
        for (uint8_t i = 0; i < kAboutRows * 2; i++) {
            lcd.drawText(kLabel[i], static_cast<uint8_t>(strlen(kLabel[i])), kAboutColX[i / kAboutRows], kAboutRowY + ((i % kAboutRows) * kAboutRowPitch));
        }
        const char* c1 = "GRAPHS, DSP VIEW AND SWING AFTER RANDOMWAVES V1.10 (MIT)";
        const char* c2 = "GITHUB.COM/DAUPUCK/DRUMBOY-PRO-MOFFE-EDITION";
        lcd.drawText(c1, static_cast<uint8_t>(strlen(c1)), kAboutColX[0], 382);
        lcd.drawText(c2, static_cast<uint8_t>(strlen(c2)), kAboutColX[0], 398);
    }
    // values: right-aligned, padded on the left so a shorter one covers a longer one
    lcd.setFont(FONT_05x07);
    lcd.setAlignment(RIGHT);
    lcd.setForeColor(WHITE);
    for (uint8_t i = 0; i < kAboutRows * 2; i++) {
        char text[20];
        const size_t n = strnlen(v[i], 18);
        memset(text, ' ', 18 - n);
        memcpy(text + 18 - n, v[i], n);
        text[18] = 0;
        lcd.drawText(text, 18, kAboutColRightX[i / kAboutRows], kAboutRowY + ((i % kAboutRows) * kAboutRowPitch));
    }
    lcd.setAlignment(LEFT);
}
