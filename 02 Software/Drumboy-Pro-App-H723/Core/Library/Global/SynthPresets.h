#ifndef __SYNTH_PRESETS_H
#define __SYNTH_PRESETS_H

// SYNTH layers: factory sounds, a random sound generator and small variations (v1.13).
// Pure code without hardware dependencies: host-tested in 02 Software/Tests/test_synth_voice.cpp.
//
// Names are at most 10 characters (one value field on the display). They are meant to make you
// smile; the comment next to each says what it really is.

#include <stdint.h>

#include "SynthVoice.h"

namespace synth {

// Builds a sound from all its values in file order (see pack()).
constexpr Params makeParams(uint8_t wave, uint8_t cutoff, uint8_t resonance, uint8_t envAmount, uint8_t decay, uint8_t gate,
                            uint8_t drive, uint8_t detune, uint8_t sub, uint8_t noise, uint8_t lfoShape, uint8_t lfoRate,
                            uint8_t lfoDepth, uint8_t lfoTarget, uint8_t lfoRetrig, uint8_t attack, uint8_t ampDecay,
                            uint8_t sustain, uint8_t release, uint8_t filterType) {
    Params p{};
    p.wave = wave;
    p.cutoff = cutoff;
    p.resonance = resonance;
    p.envAmount = envAmount;
    p.decay = decay;
    p.gate = gate;
    p.drive = drive;
    p.detune = detune;
    p.sub = sub;
    p.noise = noise;
    p.lfoShape = lfoShape;
    p.lfoRate = lfoRate;
    p.lfoDepth = lfoDepth;
    p.lfoTarget = lfoTarget;
    p.lfoRetrig = lfoRetrig;
    p.attack = attack;
    p.ampDecay = ampDecay;
    p.sustain = sustain;
    p.release = release;
    p.filterType = filterType;
    return p;
}

// v2.05 MOD page on top of a sound: WAVE = FM with ratio (index into kFmRatios), depth and decay;
// a pitch envelope; a filter envelope attack.
constexpr Params withFm(Params p, uint8_t ratio, uint8_t amount, uint8_t decay) {
    p.wave = kFm;
    p.fmRatio = ratio;
    p.fmAmount = amount;
    p.fmDecay = decay;
    return p;
}
// v2.11 RING / FOLD: wave with its RATIO (FOLD: SYMMETRY step), DEPTH (FOLD amount) and DECAY.
constexpr Params withMod(Params p, uint8_t wave, uint8_t ratio, uint8_t amount, uint8_t decay) {
    p.wave = wave;
    p.fmRatio = ratio;
    p.fmAmount = amount;
    p.fmDecay = decay;
    return p;
}
// v2.11 PLUCK: a plucked string with PICK (index into pluck::kPick), BRIGHT and SUSTAIN.
constexpr Params withPluck(Params p, uint8_t pick, uint8_t bright, uint8_t sustain) {
    p.wave = kPluck;
    p.fmRatio = pick;
    p.fmAmount = bright;
    p.fmDecay = sustain;
    return p;
}
constexpr Params withPitchEnv(Params p, uint8_t amount, uint8_t decay) {
    p.pitchEnv = amount;
    p.pitchDecay = decay;
    return p;
}
constexpr Params withFilterAttack(Params p, uint8_t attack) {
    p.filterAttack = attack;
    return p;
}

// v2.10 DRUM SYNTH: a drum model with its knobs (DRUM page: tune, decay, tone, snap; SHAPE page:
// a, b, c, variance, choke, accent) and the filter wide open. drive: the FILTER page DRIVE.
constexpr Params makeDrum(uint8_t model, uint8_t tune, uint8_t decay, uint8_t tone, uint8_t snap, uint8_t a, uint8_t b, uint8_t c,
                          uint8_t variance, uint8_t accent, uint8_t choke, uint8_t drive) {
    Params p{};
    p.wave = static_cast<uint8_t>(kDrumFirst + model);
    p.cutoff = 100;
    p.resonance = 0;
    p.envAmount = 0;
    p.drive = drive;
    p.drum.tune = tune;
    p.drum.decay = decay;
    p.drum.tone = tone;
    p.drum.snap = snap;
    p.drum.a = a;
    p.drum.b = b;
    p.drum.c = c;
    p.drum.variance = variance;
    p.drum.accent = accent;
    p.drum.choke = choke;
    return p;
}

// The filter and drive settings a sound gets when its WAVE turns into a drum (open filter, no
// filter envelope, LFO and pitch envelope off), keeping the drum knobs.
constexpr Params drumNeutral(Params p) {
    p.cutoff = 100;
    p.resonance = 0;
    p.envAmount = 0;
    p.filterType = kLowPass24;
    p.drive = 0;
    p.lfoDepth = 0;
    p.pitchEnv = 0;
    return p;
}

struct Preset {
    const char* name;
    Params params;
};

// Short names for readability below. LFO rates: 1 = 1/16, 3 = 1/8, 5 = 1/4, 7 = 1 bar, 9 = 4 bars.
constexpr uint8_t pSAW = kSaw, pSQR = kSquare, pTRI = kTriangle, pSIN = kSine;
constexpr uint8_t pLP24 = kLowPass24, pLP12 = kLowPass12, pBP = kBandPass, pHP = kHighPass;
constexpr uint8_t pLSIN = kLfoSine, pLTRI = kLfoTriangle, pLSAW = kLfoSaw, pLSQR = kLfoSquare, pLRND = kLfoRandom;
constexpr uint8_t pCUT = kLfoCutoff, pPIT = kLfoPitch, pLEV = kLfoLevel;

//                                       wave cut res env dec gate drv det sub noi | lfo: shp  rate dep tgt  rtg | att adec sus rel  filter
inline constexpr Preset kFactoryPresets[] = {
    // Alphabetical (as the PRESET knob shows them); USER 01..16 follow after the last one.
    // EMPTY MIND is the default sound (what a new SYNTH layer starts with).
    {"808 BOOM",   withPitchEnv(makeParams(pSIN, 100, 0, 0, 30, 30, 15, 0, 0, 0, pLTRI, 5, 0, pCUT, 0, 0, 60, 0, 45, pLP24), 50, 22)}, // 808-style kick (v2.05 pitch envelope)
    {"ACID TRIP",  makeParams(pSAW, 20, 75, 75, 25, 40, 40, 0, 0, 0, pLTRI, 5, 0, pCUT, 0, 10, 50, 100, 13, pLP24)},     // 303-style acid bass
    {"ALIEN SPA",  makeParams(pTRI, 50, 60, 0, 40, 100, 0, 40, 0, 10, pLSIN, 8, 40, pPIT, 0, 70, 60, 90, 80, pBP)},      // warbling band-pass pad
    {"BAD PENNY",  makeParams(pSQR, 45, 30, 60, 20, 40, 20, 0, 0, 0, pLTRI, 5, 0, pCUT, 0, 0, 40, 0, 30, pLP12)},        // hollow square pluck
    {"BANJO BOB",  withPluck(makeParams(pSAW, 100, 0, 10, 20, 60, 0, 0, 0, 0, pLTRI, 5, 0, pCUT, 0, 0, 50, 100, 50, pLP24), 12, 88, 22)},  // banjo: picked at the bridge, bright, short
    {"BANSHEE",    makeParams(pSAW, 55, 85, 50, 45, 85, 80, 40, 0, 0, pLTRI, 5, 0, pCUT, 0, 10, 50, 100, 30, pLP24)},    // screaming resonant lead
    {"BASS STAYS", makeParams(pSQR, 24, 65, 70, 25, 50, 50, 5, 60, 0, pLTRI, 5, 0, pCUT, 0, 0, 45, 90, 12, pLP24)},  // DEEP BASS: Novation Bass Station - rubbery punch
    {"BEE SWARM",  makeParams(pSAW, 50, 40, 0, 30, 100, 30, 100, 0, 20, pLRND, 0, 30, pPIT, 0, 30, 50, 100, 40, pBP)},   // buzzing jittery drone
    {"BELL TOWER", withFm(makeParams(pSIN, 100, 0, 0, 30, 30, 0, 0, 0, 0, pLTRI, 5, 0, pCUT, 0, 0, 85, 0, 85, pLP24), 8, 55, 60)}, // FM church bell (3.5:1)
    {"BIG FUZZ",   makeParams(pSQR, 35, 20, 40, 40, 80, 100, 20, 50, 0, pLTRI, 5, 0, pCUT, 0, 5, 50, 100, 20, pLP24)},   // fuzz bass
    {"BLADE RUNS", withFilterAttack(makeParams(pSAW, 35, 20, 50, 60, 100, 10, 45, 0, 0, pLSIN, 4, 12, pPIT, 0, 55, 60, 90, 75, pLP12), 60)},  // CLASSIC: Yamaha CS-80 - Vangelis brass that swells and sings
    {"BLIP BLOOP", makeParams(pSIN, 70, 40, 60, 10, 20, 0, 0, 0, 0, pLSAW, 1, 50, pPIT, 1, 0, 25, 0, 15, pLP24)},        // pitch-drop blip
    {"BON VOYAGE", makeParams(pTRI, 28, 20, 35, 45, 90, 30, 15, 85, 0, pLTRI, 5, 0, pCUT, 0, 5, 60, 100, 25, pLP24)},  // DEEP BASS: Moog Voyager - deep and warm
    {"BOOMSTICK",  makeParams(pSIN, 100, 0, 0, 30, 10, 20, 0, 0, 0, pLSAW, 1, 100, pPIT, 1, 0, 35, 0, 20, pLP24)},       // synth kick (pitch sweep)
    {"BRASS GOD",  makeParams(pSAW, 35, 15, 55, 45, 80, 30, 25, 0, 0, pLTRI, 5, 0, pCUT, 0, 45, 60, 80, 35, pLP24)},     // synth brass
    {"BUBBLEGUM",  makeParams(pSQR, 65, 30, 40, 30, 60, 10, 30, 0, 0, pLSIN, 4, 20, pPIT, 0, 5, 50, 80, 30, pLP12)},     // sweet pop lead
    {"BUCHLA-LA",  withMod(makeParams(pSIN, 55, 10, 60, 25, 30, 0, 0, 0, 0, pLTRI, 5, 0, pCUT, 0, 0, 40, 0, 35, pLP12), kFold, 2, 70, 30)},  // CLASSIC: Buchla 100 - west-coast folded "bongo" pluck
    {"CAT WALK",   makeParams(pTRI, 60, 20, 50, 25, 40, 10, 15, 0, 0, pLTRI, 5, 0, pCUT, 0, 0, 45, 0, 35, pLP24)},       // soft triangle pluck
    {"CHURCH BOI", makeParams(pSQR, 60, 0, 0, 30, 90, 0, 0, 60, 0, pLSIN, 2, 15, pLEV, 0, 5, 50, 100, 20, pLP24)},       // organ
    {"CLOUD NINE", makeParams(pSAW, 55, 10, 10, 60, 100, 0, 85, 0, 5, pLTRI, 9, 25, pCUT, 0, 80, 70, 90, 90, pLP12)},    // airy pad
    {"COCONUTS",   makeParams(pTRI, 70, 10, 20, 20, 20, 0, 0, 0, 0, pLTRI, 5, 0, pCUT, 0, 0, 45, 0, 40, pLP24)},         // marimba
    {"COIN GET",   makeParams(pSQR, 100, 0, 0, 30, 50, 0, 0, 0, 0, pLTRI, 5, 0, pCUT, 0, 0, 25, 0, 15, pLP24)},          // chiptune pluck
    {"COWBELL!",   makeParams(pSQR, 75, 50, 0, 30, 10, 20, 35, 0, 0, pLTRI, 5, 0, pCUT, 0, 0, 25, 0, 20, pBP)},          // more cowbell
    {"CS-FIFTEEN", makeParams(pSAW, 30, 60, 40, 50, 90, 20, 0, 50, 0, pLSIN, 7, 30, pCUT, 0, 10, 60, 100, 30, pLP12)},  // DEEP BASS: Yamaha CS-15 - slowly breathing filter bass
    {"DAD STEP",   makeParams(pSAW, 25, 70, 0, 30, 100, 70, 40, 60, 0, pLSQR, 3, 80, pCUT, 1, 5, 50, 100, 15, pLP24)},   // square-wave wobble bass
    {"DARK LORD",  makeParams(pSAW, 45, 20, 10, 50, 95, 35, 90, 40, 0, pLSIN, 8, 25, pCUT, 0, 15, 50, 100, 30, pLP24)},  // reese bass
    {"DEEP SPACE", makeParams(pSIN, 30, 50, 0, 80, 100, 10, 50, 40, 20, pLSIN, 10, 40, pCUT, 0, 90, 70, 100, 95, pLP24)}, // slow dark drone
    {"DING DONG",  makeParams(pSIN, 100, 0, 0, 30, 30, 0, 25, 0, 0, pLTRI, 5, 0, pCUT, 0, 0, 80, 0, 80, pLP24)},         // bell
    {"DISCO DUCK", makeParams(pSAW, 45, 50, 60, 20, 50, 20, 0, 20, 0, pLTRI, 5, 0, pCUT, 0, 0, 40, 30, 20, pBP)},        // funky quacking bass
    {"DIZZY BOT",  makeParams(pSQR, 55, 40, 20, 30, 80, 20, 0, 0, 0, pLSIN, 1, 50, pPIT, 0, 5, 50, 100, 20, pLP24)},     // fast-vibrato robot
    {"DRAGONROAR", makeParams(pSAW, 25, 55, 65, 40, 90, 90, 60, 70, 15, pLSIN, 6, 20, pPIT, 1, 20, 60, 70, 45, pLP24)},  // huge distorted bass/lead
    {"DX PIANO",   withFm(makeParams(pSIN, 100, 0, 0, 30, 50, 0, 15, 0, 0, pLTRI, 5, 0, pCUT, 0, 0, 70, 20, 40, pLP24), 1, 45, 35)}, // DX-style electric piano (1:1)
    {"DX7 UP",     withFm(makeParams(pSIN, 70, 10, 20, 30, 50, 15, 0, 20, 0, pLTRI, 5, 0, pCUT, 0, 0, 45, 60, 20, pLP24), 1, 70, 20)},  // CLASSIC: Yamaha DX7 - punchy 80s FM bass (1:1)
    {"EARTHQUAKE", makeParams(pSIN, 40, 0, 10, 30, 80, 10, 0, 0, 0, pLTRI, 5, 0, pCUT, 0, 15, 50, 100, 25, pLP24)},      // clean sub bass
    {"EMPTY MIND", makeParams(pSAW, 35, 40, 60, 35, 50, 25, 0, 0, 0, pLTRI, 5, 0, pCUT, 0, 10, 50, 100, 13, pLP24)},     // the default sound
    {"EPIC MOVIE", makeParams(pSAW, 60, 5, 0, 30, 100, 0, 80, 0, 0, pLSIN, 3, 20, pPIT, 0, 70, 50, 100, 75, pLP12)},     // strings
    {"FAIRY DUST", makeParams(pSIN, 100, 0, 0, 30, 20, 0, 40, 0, 15, pLRND, 0, 25, pPIT, 0, 0, 40, 0, 70, pHP)},         // sparkles
    {"FAIRYLIGHT", makeParams(pSAW, 70, 15, 50, 25, 30, 30, 90, 60, 25, pLTRI, 5, 0, pCUT, 0, 0, 45, 0, 40, pLP12)},  // CLASSIC: Fairlight CMI - the 80s orchestra hit
    {"FM BRUISER", withFm(makeParams(pSIN, 60, 20, 30, 30, 50, 30, 0, 30, 0, pLTRI, 5, 0, pCUT, 0, 0, 50, 80, 15, pLP24), 0, 60, 25)}, // punchy FM bass (0.5:1)
    {"FOGHORN",    makeParams(pSAW, 20, 10, 10, 50, 100, 40, 30, 80, 0, pLTRI, 5, 0, pCUT, 0, 40, 60, 100, 50, pLP24)},  // low horn
    {"FOLD GOLD",  withMod(makeParams(pSIN, 70, 20, 30, 40, 80, 10, 0, 0, 0, pLTRI, 5, 0, pCUT, 0, 5, 50, 90, 35, pLP24), kFold, 0, 75, 45)},  // west-coast lead: folds that soften as the note goes
    {"GHOST TOWN", makeParams(pTRI, 40, 60, 0, 40, 100, 0, 20, 0, 40, pLSIN, 9, 50, pCUT, 0, 80, 60, 80, 90, pBP)},      // eerie windy pad
    {"GLASS HARP", makeParams(pSIN, 90, 20, 0, 30, 30, 0, 10, 0, 0, pLSIN, 5, 10, pPIT, 0, 0, 85, 0, 85, pLP12)},        // glassy bell
    {"GOLD RUSH",  makeParams(pSAW, 70, 30, 40, 35, 70, 20, 60, 0, 0, pLSIN, 4, 15, pPIT, 0, 10, 60, 70, 45, pLP12)},    // bright detuned lead
    {"GONG SHOW",  withFm(makeParams(pSIN, 100, 0, 0, 30, 30, 0, 0, 0, 0, pLTRI, 5, 0, pCUT, 0, 0, 95, 0, 95, pLP24), 2, 70, 75)}, // gong (1.41:1, inharmonic)
    {"GRANDMA MO", makeParams(pTRI, 33, 40, 50, 30, 70, 40, 20, 75, 0, pLTRI, 5, 0, pCUT, 0, 3, 50, 100, 30, pLP24)},  // DEEP BASS: Moog Grandmother - warm bouncy bass
    {"HARP 2600",  withMod(makeParams(pSAW, 60, 45, 40, 40, 80, 20, 0, 0, 0, pLSIN, 3, 15, pPIT, 0, 5, 50, 90, 30, pLP24), kRing, 3, 45, 80)},  // CLASSIC: ARP 2600 - ring-modulated patch-cord lead
    {"HARP SEAL",  withPluck(makeParams(pSAW, 85, 0, 10, 30, 100, 0, 0, 0, 0, pLTRI, 5, 0, pCUT, 0, 0, 50, 100, 70, pLP12), 0, 42, 58)},  // harp: picked in the middle, soft, long
    {"HONKY BONK", makeParams(pSQR, 50, 15, 40, 30, 40, 10, 30, 0, 0, pLTRI, 5, 0, pCUT, 0, 0, 60, 0, 45, pLP24)},       // out-of-tune piano
    {"HOOVER UP",  withPitchEnv(makeParams(pSAW, 45, 20, 20, 40, 90, 40, 100, 70, 0, pLSIN, 4, 15, pPIT, 0, 5, 60, 100, 35, pLP12), 30, 40)},  // DEEP BASS: Roland Alpha Juno - the rave "hoover"
    {"HYPERDRIVE", makeParams(pSAW, 40, 60, 80, 30, 80, 90, 50, 30, 0, pLSAW, 3, 50, pCUT, 1, 0, 50, 100, 25, pLP24)},   // aggressive driven lead
    {"ICE PALACE", withFm(makeParams(pSIN, 100, 0, 0, 30, 40, 0, 20, 0, 0, pLSIN, 5, 10, pPIT, 0, 0, 80, 0, 85, pLP24), 6, 35, 55)}, // crystal (2.76:1)
    {"JELLYFISH",  makeParams(pTRI, 45, 70, 30, 50, 100, 10, 30, 0, 0, pLSIN, 7, 40, pCUT, 0, 60, 60, 80, 80, pLP12)},   // wobbly soft pad
    {"JOOPITER",   makeParams(pSAW, 50, 15, 25, 55, 100, 0, 75, 0, 0, pLTRI, 7, 15, pCUT, 0, 45, 60, 90, 70, pLP12)},  // CLASSIC: Roland Jupiter-8 - lush detuned poly pad
    {"JUNE-O 106", makeParams(pSQR, 55, 25, 20, 40, 100, 0, 55, 30, 0, pLSIN, 6, 8, pPIT, 0, 20, 60, 85, 55, pLP24)},  // CLASSIC: Roland Juno-106 - chorused square pad
    {"KALIMBA",    withFm(makeParams(pSIN, 100, 0, 0, 30, 30, 0, 0, 0, 0, pLTRI, 5, 0, pCUT, 0, 0, 45, 0, 40, pLP24), 10, 25, 15)}, // thumb piano (5:1, short)
    {"KAZOO KING", makeParams(pSQR, 55, 60, 20, 30, 80, 40, 10, 0, 10, pLSIN, 4, 15, pPIT, 0, 10, 50, 100, 15, pBP)},    // kazoo
    {"KOTO KID",   withPluck(makeParams(pSAW, 100, 10, 0, 30, 70, 0, 0, 0, 0, pLSIN, 3, 18, pPIT, 1, 0, 50, 100, 60, pLP24), 9, 70, 45)},  // koto: bright pick with a little vibrato
    {"LASER CAT",  makeParams(pSAW, 85, 80, 0, 30, 30, 30, 0, 0, 0, pLSAW, 2, 80, pPIT, 1, 0, 30, 0, 20, pLP24)},        // slower laser
    {"LOG DRUM",   withPitchEnv(withFm(makeParams(pSIN, 100, 0, 0, 30, 20, 0, 0, 0, 0, pLTRI, 5, 0, pCUT, 0, 0, 40, 0, 35, pLP24), 4, 30, 15), 12, 20)}, // amapiano log drum
    {"LOUNGE LIZ", makeParams(pTRI, 55, 10, 30, 40, 70, 10, 25, 0, 0, pLSIN, 6, 15, pLEV, 0, 5, 75, 30, 55, pLP24)},     // electric piano with a little tremolo
    {"MEGA FOLD",  withMod(makeParams(pSIN, 45, 35, 40, 30, 70, 30, 0, 50, 0, pLSIN, 3, 30, pCUT, 0, 0, 50, 100, 20, pLP24), kFold, 5, 95, 100)},  // folded bass with a sub, LFO on the filter
    {"METAL GURU", withFm(makeParams(pSIN, 100, 0, 0, 30, 20, 30, 0, 0, 10, pLTRI, 5, 0, pCUT, 0, 0, 40, 0, 40, pHP), 8, 90, 30)}, // metallic hit (3.5:1, deep)
    {"MINI MOOSE", makeParams(pSAW, 28, 35, 55, 30, 70, 45, 20, 70, 0, pLTRI, 5, 0, pCUT, 0, 0, 50, 100, 15, pLP24)},  // CLASSIC: Minimoog Model D - fat ladder-filter bass
    {"MINIBRUTUS", makeParams(pSAW, 35, 55, 50, 30, 70, 95, 25, 60, 5, pLTRI, 5, 0, pCUT, 0, 0, 50, 100, 15, pLP12)},  // DEEP BASS: Arturia MiniBrute - brutal overdriven saw
    {"MO-FOE",     makeParams(pSQR, 22, 30, 45, 40, 80, 80, 15, 100, 0, pLTRI, 5, 0, pCUT, 0, 0, 55, 100, 18, pLP24)},  // DEEP BASS: DSI Mopho - sub-heavy with grit
    {"MONOPOOLY",  makeParams(pSAW, 30, 30, 45, 40, 80, 35, 85, 50, 0, pLTRI, 5, 0, pCUT, 0, 0, 50, 100, 20, pLP24)},  // DEEP BASS: Korg Mono/Poly - four detuned oscillators
    {"MOON BASS",  makeParams(pTRI, 35, 30, 40, 30, 70, 30, 20, 50, 0, pLTRI, 5, 0, pCUT, 0, 5, 50, 90, 20, pLP24)},     // round warm bass
    {"MORDOR",     makeParams(pTRI, 30, 30, 20, 80, 100, 20, 60, 30, 0, pLSIN, 10, 20, pCUT, 0, 85, 70, 90, 90, pLP24)}, // dark pad
    {"MS. TWENTY", makeParams(pSAW, 50, 90, 55, 35, 80, 85, 15, 0, 0, pLSIN, 3, 20, pCUT, 0, 0, 50, 90, 25, pLP12)},  // CLASSIC: Korg MS-20 - screaming overdriven filter
    {"NINJA STAR", makeParams(pSQR, 90, 30, 0, 30, 10, 0, 50, 0, 50, pLSAW, 1, 100, pCUT, 1, 0, 20, 0, 25, pHP)},        // swoosh
    {"NOODLE ARM", makeParams(pSAW, 50, 40, 30, 40, 90, 20, 30, 0, 0, pLSIN, 3, 25, pPIT, 0, 30, 50, 100, 40, pLP24)},   // wobbly slow lead
    {"NYLON NAP",  withPluck(makeParams(pSAW, 80, 0, 15, 30, 90, 0, 0, 0, 0, pLTRI, 5, 0, pCUT, 0, 0, 50, 100, 60, pLP24), 3, 28, 50)},  // nylon guitar: dark, round
    {"OB-SIX PAK", makeParams(pSAW, 34, 30, 55, 35, 70, 45, 45, 45, 0, pLTRI, 5, 0, pCUT, 0, 0, 50, 85, 20, pLP12)},  // DEEP BASS: Oberheim OB-6 - growling poly bass
    {"OBI-WAN X",  makeParams(pSAW, 40, 10, 60, 40, 60, 20, 45, 0, 0, pLTRI, 5, 0, pCUT, 0, 5, 55, 70, 30, pLP12)},  // CLASSIC: Oberheim OB-X / OB-Xa - big brass stab
    {"OCTOPUS",    makeParams(pSAW, 30, 80, 70, 30, 60, 30, 40, 0, 0, pLRND, 3, 40, pCUT, 0, 0, 50, 60, 30, pLP12)},     // squelchy random-filter bass
    {"PANIC BOT",  makeParams(pSQR, 60, 70, 0, 30, 60, 40, 0, 0, 0, pLSQR, 0, 90, pPIT, 0, 0, 50, 100, 15, pLP24)},      // alarm trill
    {"PEW PEW",    makeParams(pSQR, 80, 70, 0, 30, 30, 20, 0, 0, 0, pLSAW, 1, 100, pCUT, 1, 0, 30, 0, 20, pLP24)},       // laser zap
    {"PIXEL HERO", makeParams(pSQR, 100, 0, 0, 30, 50, 0, 0, 0, 0, pLTRI, 5, 0, pCUT, 0, 0, 50, 100, 5, pLP24)},         // chiptune square
    {"PPG WAVEY",  withFm(makeParams(pSIN, 60, 30, 50, 50, 90, 10, 30, 0, 0, pLTRI, 7, 20, pCUT, 0, 20, 60, 90, 55, pLP24), 12, 40, 70)},  // CLASSIC: PPG Wave - glassy digital wavetable sweep
    {"PRO-WON",    makeParams(pSAW, 25, 50, 75, 18, 40, 30, 0, 65, 0, pLTRI, 5, 0, pCUT, 0, 0, 35, 60, 10, pLP24)},  // DEEP BASS: Sequential Pro-One - tight plucky bass
    {"PRODIGEE",   makeParams(pSAW, 27, 35, 55, 35, 60, 25, 35, 55, 0, pLTRI, 5, 0, pCUT, 0, 0, 50, 90, 18, pLP24)},  // DEEP BASS: Moog Prodigy - two detuned oscillators
    {"PROFIT 5",   makeParams(pSAW, 30, 30, 65, 45, 70, 15, 30, 0, 0, pLTRI, 5, 0, pCUT, 0, 10, 60, 60, 40, pLP24)},  // CLASSIC: Sequential Prophet-5 - sweeping poly brass
    {"PUTNEY PAL", makeParams(pSAW, 45, 70, 40, 25, 50, 30, 0, 0, 15, pLRND, 1, 60, pCUT, 0, 0, 40, 60, 25, pLP12)},  // CLASSIC: EMS VCS 3 "The Putney" - random-filter sci-fi bleeps
    {"R2 DEEDOO",  makeParams(pSQR, 60, 50, 30, 30, 50, 20, 0, 0, 0, pLRND, 1, 60, pCUT, 0, 5, 50, 100, 20, pLP24)},     // sample & hold bleeps
    {"RING THING", withMod(makeParams(pSIN, 100, 0, 0, 30, 40, 0, 0, 0, 0, pLTRI, 5, 0, pCUT, 0, 0, 80, 0, 80, pLP24), kRing, 6, 100, 60)},  // ring-mod bell: inharmonic 2.76
    {"ROBO CHOIR", makeParams(pSAW, 55, 50, 0, 30, 100, 10, 70, 0, 0, pLSIN, 7, 15, pCUT, 0, 65, 50, 100, 70, pBP)},    // vocal-ish band-pass pad
    {"RUBBERDUCK", makeParams(pSQR, 25, 40, 70, 15, 30, 30, 0, 30, 0, pLTRI, 5, 0, pCUT, 0, 5, 35, 0, 20, pLP24)},       // plucked square bass
    {"SAWSOME",    makeParams(pSAW, 65, 25, 30, 40, 80, 30, 50, 0, 0, pLSIN, 3, 25, pPIT, 0, 15, 50, 100, 35, pLP24)},   // detuned saw lead
    {"SEASICK",    makeParams(pTRI, 70, 10, 0, 30, 100, 0, 30, 0, 0, pLSQR, 2, 80, pLEV, 0, 20, 50, 100, 30, pLP24)},    // choppy tremolo keys
    {"SEMI-GOOD",  makeParams(pSAW, 32, 25, 40, 35, 70, 15, 20, 40, 0, pLTRI, 5, 0, pCUT, 0, 5, 55, 90, 20, pLP12)},  // DEEP BASS: Oberheim SEM - round 12 dB bass
    {"SH-2 SHH",   makeParams(pSIN, 35, 10, 30, 40, 80, 35, 0, 100, 0, pLTRI, 5, 0, pCUT, 0, 0, 55, 100, 20, pLP24)},  // DEEP BASS: Roland SH-2 - clean sine sub
    {"SHY 101",    makeParams(pSQR, 30, 40, 60, 22, 50, 25, 0, 70, 0, pLTRI, 5, 0, pCUT, 0, 0, 45, 80, 12, pLP24)},  // DEEP BASS: Roland SH-101 - snappy square + sub
    {"SLOW BLOOM", withFilterAttack(makeParams(pSAW, 25, 30, 70, 70, 100, 10, 60, 0, 0, pLTRI, 5, 0, pCUT, 0, 50, 60, 90, 70, pLP24), 75)}, // pad that blooms open (filter attack)
    {"SNARE WARS", makeParams(pTRI, 75, 20, 30, 15, 10, 30, 0, 0, 90, pLTRI, 5, 0, pCUT, 0, 0, 30, 0, 25, pHP)},        // noise snare
    {"SPACE TAXI", makeParams(pSAW, 45, 40, 30, 40, 90, 20, 60, 20, 0, pLTRI, 7, 35, pCUT, 0, 20, 60, 90, 50, pLP24)},   // sweeping synth-pop lead
    {"SQUARE GUY", makeParams(pSQR, 60, 20, 25, 40, 70, 20, 20, 0, 0, pLTRI, 5, 0, pCUT, 0, 10, 50, 100, 30, pLP24)},    // square lead
    {"STARGATE",   makeParams(pSAW, 25, 60, 0, 30, 100, 10, 60, 0, 0, pLTRI, 10, 70, pCUT, 0, 70, 50, 100, 85, pLP24)},  // slow filter-sweep pad
    {"STEEL TOE",  withPluck(makeParams(pSAW, 100, 0, 0, 30, 100, 12, 0, 0, 0, pLTRI, 5, 0, pCUT, 0, 0, 50, 100, 65, pLP24), 6, 92, 66)},  // steel string: bright, rings long, a touch of drive
    {"STORMBORN",  makeParams(pSIN, 50, 70, 0, 30, 100, 0, 0, 0, 100, pLSIN, 8, 50, pCUT, 0, 80, 50, 100, 85, pBP)},    // wind
    {"SUB FATTY",  makeParams(pSAW, 26, 45, 50, 30, 70, 70, 10, 80, 0, pLTRI, 5, 0, pCUT, 0, 0, 50, 100, 15, pLP24)},  // DEEP BASS: Moog Sub Phatty - gritty driven sub
    {"SUNNY DAY",  makeParams(pTRI, 70, 10, 20, 30, 70, 0, 30, 0, 0, pLSIN, 5, 10, pLEV, 0, 15, 50, 90, 40, pLP12)},     // bright gentle keys
    {"TAURUS MOO", makeParams(pSAW, 22, 20, 25, 60, 100, 20, 15, 90, 0, pLTRI, 5, 0, pCUT, 0, 5, 70, 100, 50, pLP24)},  // DEEP BASS: Moog Taurus pedals - huge rumbling floor
    {"TB-3PO",     makeParams(pSAW, 15, 85, 85, 20, 35, 60, 0, 0, 0, pLTRI, 5, 0, pCUT, 0, 0, 45, 100, 10, pLP24)},  // CLASSIC: Roland TB-303 - deep squelchy acid
    {"THICC BASS", makeParams(pSAW, 30, 30, 50, 35, 60, 50, 40, 60, 0, pLTRI, 5, 0, pCUT, 0, 10, 50, 100, 15, pLP24)},   // fat detuned bass + sub
    {"TIN ROBOT",  withMod(makeParams(pSIN, 80, 30, 20, 30, 70, 20, 0, 0, 0, pLSQR, 1, 0, pCUT, 0, 0, 50, 100, 20, pLP12), kRing, 9, 70, 100)},  // robot voice: ring at 4x
    {"TOM TOM",    withPitchEnv(makeParams(pSIN, 100, 0, 0, 30, 20, 10, 0, 0, 5, pLTRI, 5, 0, pCUT, 0, 0, 45, 0, 35, pLP24), 25, 35)}, // synth tom
    {"TOY PIANO",  makeParams(pSQR, 85, 10, 30, 20, 30, 0, 15, 0, 0, pLTRI, 5, 0, pCUT, 0, 0, 40, 0, 35, pLP12)},        // tinkly toy keys
    {"TSS TSS",    makeParams(pSIN, 88, 10, 0, 15, 5, 0, 0, 0, 100, pLTRI, 5, 0, pCUT, 0, 0, 20, 0, 15, pHP)},          // closed hi-hat
    {"TUMBLEWEED", makeParams(pSIN, 80, 0, 0, 30, 90, 0, 0, 0, 10, pLSIN, 3, 30, pPIT, 0, 40, 50, 100, 50, pLP24)},      // whistle with vibrato
    {"UFO LANDED", makeParams(pSIN, 60, 40, 0, 30, 100, 0, 0, 0, 0, pLSIN, 2, 60, pPIT, 0, 40, 50, 100, 70, pLP24)},     // flying-saucer warble
    {"VIKING",     makeParams(pSAW, 30, 25, 40, 50, 100, 50, 70, 60, 5, pLTRI, 5, 0, pCUT, 0, 50, 60, 90, 60, pLP24)},   // epic war horn
    {"VOLCA-NO",   makeParams(pSQR, 28, 75, 65, 25, 45, 45, 20, 0, 0, pLTRI, 3, 25, pCUT, 1, 0, 45, 90, 12, pLP24)},  // DEEP BASS: Korg volca bass - resonant wobble
    {"WAH WAH",    withFilterAttack(makeParams(pSAW, 20, 65, 75, 40, 60, 20, 20, 0, 0, pLTRI, 5, 0, pCUT, 0, 5, 50, 100, 20, pLP24), 45)}, // slow wah opening on every note
    {"WARM HUG",   makeParams(pSAW, 40, 15, 15, 70, 100, 10, 70, 0, 0, pLTRI, 9, 30, pCUT, 0, 75, 70, 80, 80, pLP12)},   // warm pad
    {"WASP NEST",  makeParams(pSQR, 40, 70, 40, 30, 70, 60, 30, 30, 10, pLSIN, 1, 15, pCUT, 0, 0, 50, 90, 15, pLP12)},  // DEEP BASS: EDP Wasp - buzzing nasal bass
    {"WUBZILLA",   makeParams(pSAW, 30, 60, 0, 30, 100, 60, 30, 50, 0, pLSIN, 3, 70, pCUT, 1, 10, 50, 100, 20, pLP24)},  // wobble bass
    {"ZAP ATTACK", withPitchEnv(makeParams(pSQR, 80, 40, 0, 30, 20, 20, 0, 0, 0, pLTRI, 5, 0, pCUT, 0, 0, 30, 0, 20, pLP24), 100, 18)}, // laser zap (pitch envelope)
    {"ZEN PLUCK",  makeParams(pSAW, 30, 35, 80, 20, 50, 20, 20, 0, 0, pLTRI, 5, 0, pCUT, 0, 5, 40, 0, 40, pLP24)},       // soft synth pluck
    {"ZOMBIE",     makeParams(pSAW, 30, 50, 20, 40, 100, 60, 90, 30, 30, pLSIN, 8, 30, pPIT, 0, 60, 60, 80, 70, pLP24)}, // groaning undead pad

    // DRUM SYNTH (v2.10), alphabetical. The PRESET knob shows these while the layer's WAVE is a
    // drum, and the synth sounds above otherwise.
    //                     model            tun dec ton snp   a   b   c var acc chk drv
    {"APPLAUSE",   makeDrum(drum::kClap,    50, 70, 50, 40, 60, 80, 80, 25, 50, 0, 0)},   // big roomy clap
    {"BONGO BOB",  makeDrum(drum::kConga,   70, 30, 40, 40, 40, 50, 35, 20, 60, 0, 0)},   // high bongo
    {"BOOM BAP",   makeDrum(drum::kKick,    50, 45, 30, 50, 55, 30, 15,  5, 50, 0, 10)},  // punchy hip-hop kick
    {"CLICK CLAK", makeDrum(drum::kRim,     55, 30, 60, 70, 70, 10,  0, 15, 50, 0, 0)},   // rim / clave knock
    {"CONGA LINE", makeDrum(drum::kConga,   45, 50, 30, 30, 25, 30, 30, 20, 50, 0, 0)},   // low conga
    {"CRACK BACK", makeDrum(drum::kSnare,   55, 35, 70, 75, 50, 70, 40, 10, 50, 0, 15)},  // tight bright snare
    {"CRASH TEST", makeDrum(drum::kCymbal,  50, 75, 70, 40, 55, 10, 50, 10, 50, 2, 0)},   // crash cymbal
    {"DISCO TOM",  makeDrum(drum::kTom,     50, 55, 20, 30, 90, 55, 10,  0, 50, 0, 0)},   // sweeping synth tom
    {"DOOF DOOF",  makeDrum(drum::kKick,    52, 55, 45, 70, 75, 18, 45,  0, 50, 0, 30)},  // hard techno kick
    {"HIGH FIVE",  makeDrum(drum::kClap,    60, 30, 65, 70, 25, 25, 15, 25, 50, 0, 0)},   // tight dry clap
    {"LASER TAG",  makeDrum(drum::kZap,     70, 25, 20, 10, 75, 20,  0,  0, 50, 0, 0)},   // pew pew laser
    {"MORE BELL",  makeDrum(drum::kCowbell, 50, 45, 50, 30, 50, 45, 46,  0, 50, 0, 0)},   // classic analog cowbell
    {"PANCAKE",    makeDrum(drum::kSnare,   38, 50, 35, 40, 80, 50, 20,  5, 50, 0, 0)},   // fat low snare
    {"RIDE ON",    makeDrum(drum::kCymbal,  55, 80, 55, 30, 70, 70, 10, 15, 50, 0, 0)},   // ride with bell
    {"SIZZLER",    makeDrum(drum::kHat,     50, 30, 75, 30, 25, 20, 30, 30, 50, 1, 0)},   // noisy hat
    {"SPACE BLIP", makeDrum(drum::kZap,     85, 15,  0,  0, 40, 10, 30,  0, 50, 0, 0)},   // short sci-fi blip
    {"SUB MARINE", makeDrum(drum::kKick,    42, 88, 15, 25, 35, 45,  5,  0, 50, 0, 0)},   // long 808-style boom
    {"THUD BUDDY", makeDrum(drum::kKick,    55, 25, 20, 40, 45, 20,  0,  0, 50, 0, 0)},   // short tight kick
    {"TOM HANKS",  makeDrum(drum::kTom,     50, 45, 25, 30, 40, 35, 15, 15, 50, 0, 0)},   // mid tom
    {"TRAP SNAP",  makeDrum(drum::kSnare,   70, 25, 80, 85, 30, 80, 20, 20, 50, 0, 0)},   // high snappy trap snare
    {"TSSSSHH",    makeDrum(drum::kHat,     50, 72, 60, 35, 65, 30,  0, 20, 50, 1, 0)},   // open hat (choke group 1)
    {"TSST",       makeDrum(drum::kHat,     50, 15, 60, 40, 65, 30,  0, 25, 50, 1, 0)},   // closed hat (choke group 1)
};
constexpr uint8_t kFactoryPresetCount = sizeof(kFactoryPresets) / sizeof(kFactoryPresets[0]);
constexpr uint8_t kUserPresetCount = 16;  // USER 01..16, saved on the SD card

// Index of the default sound (EMPTY MIND) in the list above.
inline int16_t defaultPresetIndex() {
    for (uint8_t i = 0; i < kFactoryPresetCount; i++) {
        if (isDefault(kFactoryPresets[i].params)) return i;
    }
    return 0;
}

// Same sound? Compares everything that is stored with a sound except PAD HOLD (a playing
// setting that presets keep as they are).
inline bool sameSound(const Params& a, const Params& b) {
    uint8_t x[kAllSize];
    uint8_t y[kAllSize];
    packAll(a, x);  // v2.05 MOD page and v2.10 drum values count too
    packAll(b, y);
    for (uint8_t i = 0; i < kAllSize; i++) {
        if ((i != 20) && (x[i] != y[i])) return false;  // 20 = padHold
    }
    return true;
}

// Factory preset with exactly this sound, or -1.
inline int16_t findFactoryPreset(const Params& p) {
    for (uint8_t i = 0; i < kFactoryPresetCount; i++) {
        if (sameSound(p, kFactoryPresets[i].params)) return i;
    }
    return -1;
}

// xorshift32: the same small generator as the melody generator (never returns 0 for seed != 0).
inline uint32_t soundRandom(uint32_t& seed) {
    if (seed == 0) seed = 0x9E3779B9u;
    seed ^= seed << 13;
    seed ^= seed >> 17;
    seed ^= seed << 5;
    return seed;
}

inline uint8_t randomBetween(uint32_t& seed, uint8_t lo, uint8_t hi) {
    return static_cast<uint8_t>(lo + (soundRandom(seed) % static_cast<uint32_t>(hi - lo + 1)));
}

inline bool chance(uint32_t& seed, uint8_t percent) { return (soundRandom(seed) % 100) < percent; }

// A new random sound that still makes musical sense: first a family (bass, lead, pluck, pad or
// effect), then values inside that family's useful ranges. Never WAVE = SAMPLE.
inline Params randomSound(uint32_t& seed) {
    Params p;
    const uint8_t family = randomBetween(seed, 0, 4);
    const uint8_t waves[6] = {kSaw, kSaw, kSquare, kTriangle, kSine, kSaw};
    p.wave = waves[soundRandom(seed) % 6];
    p.lfoDepth = 0;
    p.noise = 0;
    switch (family) {
        case 0:  // bass
            if (p.wave == kTriangle) p.wave = kSaw;
            p.cutoff = randomBetween(seed, 15, 40);
            p.resonance = randomBetween(seed, 20, 80);
            p.envAmount = randomBetween(seed, 40, 85);
            p.decay = randomBetween(seed, 10, 45);
            p.gate = randomBetween(seed, 30, 70);
            p.drive = randomBetween(seed, 20, 70);
            p.detune = chance(seed, 40) ? randomBetween(seed, 10, 60) : 0;
            p.sub = chance(seed, 50) ? randomBetween(seed, 20, 70) : 0;
            p.attack = randomBetween(seed, 0, 15);
            p.ampDecay = randomBetween(seed, 30, 60);
            p.sustain = chance(seed, 30) ? randomBetween(seed, 0, 20) : randomBetween(seed, 60, 100);
            p.release = randomBetween(seed, 10, 25);
            p.filterType = kLowPass24;
            break;
        case 1:  // lead
            p.cutoff = randomBetween(seed, 45, 75);
            p.resonance = randomBetween(seed, 10, 60);
            p.envAmount = randomBetween(seed, 10, 50);
            p.decay = randomBetween(seed, 30, 60);
            p.gate = randomBetween(seed, 60, 95);
            p.drive = randomBetween(seed, 10, 60);
            p.detune = randomBetween(seed, 20, 70);
            if (chance(seed, 40)) {  // vibrato
                p.lfoShape = kLfoSine;
                p.lfoRate = randomBetween(seed, 3, 5);
                p.lfoDepth = randomBetween(seed, 15, 30);
                p.lfoTarget = kLfoPitch;
            }
            p.attack = randomBetween(seed, 5, 35);
            p.sustain = randomBetween(seed, 70, 100);
            p.release = randomBetween(seed, 20, 45);
            p.filterType = chance(seed, 70) ? kLowPass24 : kLowPass12;
            break;
        case 2:  // pluck / keys
            p.cutoff = randomBetween(seed, 25, 60);
            p.resonance = randomBetween(seed, 10, 60);
            p.envAmount = randomBetween(seed, 50, 90);
            p.decay = randomBetween(seed, 10, 35);
            p.gate = randomBetween(seed, 30, 60);
            p.drive = randomBetween(seed, 0, 40);
            p.detune = chance(seed, 50) ? randomBetween(seed, 10, 40) : 0;
            p.attack = randomBetween(seed, 0, 10);
            p.ampDecay = randomBetween(seed, 30, 70);
            p.sustain = randomBetween(seed, 0, 20);
            p.release = randomBetween(seed, 25, 60);
            p.filterType = kLowPass24;
            break;
        case 3:  // pad
            if ((p.wave == kSquare) || (p.wave == kSine)) p.wave = chance(seed, 50) ? kSaw : kTriangle;
            p.cutoff = randomBetween(seed, 30, 60);
            p.resonance = randomBetween(seed, 5, 40);
            p.envAmount = randomBetween(seed, 0, 30);
            p.decay = randomBetween(seed, 50, 90);
            p.gate = 100;
            p.drive = randomBetween(seed, 0, 25);
            p.detune = randomBetween(seed, 50, 90);
            if (chance(seed, 60)) {
                p.lfoShape = chance(seed, 50) ? kLfoTriangle : kLfoSine;
                p.lfoRate = randomBetween(seed, 7, 10);
                p.lfoDepth = randomBetween(seed, 20, 50);
                p.lfoTarget = kLfoCutoff;
            }
            p.attack = randomBetween(seed, 60, 85);
            p.ampDecay = randomBetween(seed, 60, 80);
            p.sustain = randomBetween(seed, 60, 100);
            p.release = randomBetween(seed, 65, 90);
            p.filterType = chance(seed, 20) ? kBandPass : (chance(seed, 50) ? kLowPass12 : kLowPass24);
            break;
        default:  // effect
            p.cutoff = randomBetween(seed, 30, 90);
            p.resonance = randomBetween(seed, 30, 85);
            p.envAmount = randomBetween(seed, 0, 80);
            p.decay = randomBetween(seed, 10, 60);
            p.gate = randomBetween(seed, 20, 80);
            p.drive = randomBetween(seed, 0, 80);
            p.detune = randomBetween(seed, 0, 80);
            p.noise = chance(seed, 50) ? randomBetween(seed, 20, 100) : 0;
            p.lfoShape = randomBetween(seed, 0, kLfoShapeCount - 1);
            p.lfoRate = randomBetween(seed, 0, 6);
            p.lfoDepth = randomBetween(seed, 50, 100);
            p.lfoTarget = randomBetween(seed, 0, kLfoTargetCount - 1);
            p.lfoRetrig = chance(seed, 50) ? 1 : 0;
            p.attack = randomBetween(seed, 0, 30);
            p.ampDecay = randomBetween(seed, 20, 60);
            p.sustain = randomBetween(seed, 0, 50);
            p.release = randomBetween(seed, 15, 50);
            p.filterType = randomBetween(seed, 0, kFilterTypeCount - 1);
            // A HIGH or BAND filter set far above a note without noise filters it all away.
            if (((p.filterType == kHighPass) || (p.filterType == kBandPass)) && (p.noise == 0) && (p.cutoff > 60)) {
                p.cutoff = randomBetween(seed, 25, 60);
            }
            // v2.05: half of the effects get a pitch envelope (zaps, drops, blips).
            if (chance(seed, 50)) {
                p.pitchEnv = randomBetween(seed, 30, 100);
                p.pitchDecay = randomBetween(seed, 5, 50);
            }
            break;
    }

    // v2.05 FM: some basses, leads and plucks become FM sounds (keeping their envelopes), with a
    // harmonic ratio most of the time and an inharmonic (bell / metal) one now and then.
    if ((family <= 2) && chance(seed, 25)) {
        static constexpr uint8_t kHarmonic[6] = {0, 1, 1, 4, 7, 9};  // 0.5, 1, 1, 2, 3, 4
        static constexpr uint8_t kInharmonic[3] = {2, 6, 8};         // 1.41, 2.76, 3.5
        p.wave = kFm;
        p.fmRatio = chance(seed, 75) ? kHarmonic[soundRandom(seed) % 6] : kInharmonic[soundRandom(seed) % 3];
        p.fmAmount = randomBetween(seed, 20, 75);
        p.fmDecay = randomBetween(seed, 10, 70);
        p.cutoff = randomBetween(seed, 55, 100);  // FM makes its own brightness
    }
    // v2.11 ...and some plucks a real plucked string (PLUCK: PICK, BRIGHT, SUSTAIN).
    if ((family == 2) && (p.wave != kFm) && chance(seed, 30)) {
        p.wave = kPluck;
        p.fmRatio = randomBetween(seed, 0, 15);
        p.fmAmount = randomBetween(seed, 25, 95);
        p.fmDecay = randomBetween(seed, 20, 70);
        p.attack = 0;
        p.sustain = 100;
        if (p.release < 50) p.release = randomBetween(seed, 50, 75);
        p.cutoff = randomBetween(seed, 70, 100);  // the string makes its own brightness
    }
    // ...and some basses and plucks a short pitch drop at the start.
    if (((family == 0) || (family == 2)) && chance(seed, 15)) {
        p.pitchEnv = randomBetween(seed, 10, 40);
        p.pitchDecay = randomBetween(seed, 5, 30);
    }
    // ...and some pads a filter that blooms open.
    if ((family == 3) && chance(seed, 35)) p.filterAttack = randomBetween(seed, 40, 85);
    return sanitize(p);
}

// v2.10: a random drum of a model (kModelCount = any model), inside each model's useful ranges.
// Keeps the filter open most of the time; sometimes a filter sweep or some drive for colour.
inline Params randomDrum(uint32_t& seed, uint8_t model) {
    if (model >= drum::kModelCount) model = static_cast<uint8_t>(soundRandom(seed) % drum::kModelCount);
    Params p = drumNeutral(Params{});
    p.wave = static_cast<uint8_t>(kDrumFirst + model);
    drum::Settings& d = p.drum;
    d.tune = randomBetween(seed, 30, 70);
    d.tone = randomBetween(seed, 10, 90);
    d.snap = randomBetween(seed, 10, 85);
    d.a = randomBetween(seed, 5, 95);
    d.b = randomBetween(seed, 5, 95);
    d.c = randomBetween(seed, 0, 80);
    d.variance = chance(seed, 50) ? randomBetween(seed, 5, 35) : 0;
    d.accent = randomBetween(seed, 30, 80);
    d.choke = 0;
    switch (model) {
        case drum::kKick: d.decay = randomBetween(seed, 25, 85); d.tune = randomBetween(seed, 38, 62); break;
        case drum::kHat: d.decay = chance(seed, 65) ? randomBetween(seed, 5, 35) : randomBetween(seed, 55, 85); break;
        case drum::kCymbal: d.decay = randomBetween(seed, 45, 90); break;
        case drum::kRim: d.decay = randomBetween(seed, 15, 60); break;
        case drum::kZap: d.decay = randomBetween(seed, 10, 50); d.tune = randomBetween(seed, 40, 90); break;
        default: d.decay = randomBetween(seed, 20, 70); break;
    }
    if (chance(seed, 25)) p.drive = randomBetween(seed, 10, 50);
    if (chance(seed, 15)) {  // a filter that closes after the hit
        p.cutoff = randomBetween(seed, 40, 75);
        p.envAmount = randomBetween(seed, 30, 70);
        p.decay = randomBetween(seed, 10, 50);
        p.resonance = randomBetween(seed, 0, 50);
    }
    return sanitize(p);
}

// A small variation: three of the continuous settings move 5..15 steps (clamped to 0..100), and
// now and then the waveform changes. Returns how many settings changed.
inline uint8_t mutateSound(Params& p, uint32_t& seed) {
    if (isDrum(p.wave)) {  // v2.10: a drum moves its drum knobs (TUNE gently) and keeps its model
        uint8_t* fields[8] = {&p.drum.tune, &p.drum.decay, &p.drum.tone, &p.drum.snap, &p.drum.a, &p.drum.b, &p.drum.c, &p.drive};
        uint8_t changed = 0;
        uint8_t used = 0;
        for (uint8_t c = 0; c < 3; c++) {
            uint8_t index = static_cast<uint8_t>(soundRandom(seed) % 8);
            while (used & (1u << index)) index = static_cast<uint8_t>((index + 1) % 8);
            used = static_cast<uint8_t>(used | (1u << index));
            const int step = (index == 0) ? (2 + static_cast<int>(soundRandom(seed) % 5)) : (5 + static_cast<int>(soundRandom(seed) % 11));
            int value = *fields[index] + ((soundRandom(seed) & 1u) ? step : -step);
            if (value < 0) value = 0;
            if (value > kMaxParam) value = kMaxParam;
            if (value != *fields[index]) changed++;
            *fields[index] = static_cast<uint8_t>(value);
        }
        p = sanitize(p);
        return changed;
    }
    // v2.05: an FM sound may also move its FM depth and decay (v2.11: PLUCK its BRIGHT and SUSTAIN).
    uint8_t* fields[14] = {&p.cutoff, &p.resonance, &p.envAmount, &p.decay, &p.drive, &p.detune, &p.sub,
                           &p.attack, &p.ampDecay, &p.sustain, &p.release, &p.lfoDepth, &p.fmAmount, &p.fmDecay};
    const uint8_t fieldCount = usesModKnobs(p.wave) ? 14 : 12;
    uint8_t changed = 0;
    uint16_t used = 0;
    for (uint8_t c = 0; c < 3; c++) {
        uint8_t index = static_cast<uint8_t>(soundRandom(seed) % fieldCount);
        while (used & (1u << index)) index = static_cast<uint8_t>((index + 1) % fieldCount);
        used = static_cast<uint16_t>(used | (1u << index));
        const int step = 5 + static_cast<int>(soundRandom(seed) % 11);
        int value = *fields[index] + ((soundRandom(seed) & 1u) ? step : -step);
        if (value < 0) value = 0;
        if (value > kMaxParam) value = kMaxParam;
        if (value != *fields[index]) changed++;
        *fields[index] = static_cast<uint8_t>(value);
    }
    if (chance(seed, 15) && (p.wave < kSample)) {  // SAMPLE and FM keep their waveform
        const uint8_t wave = randomBetween(seed, 0, kSample - 1);
        if (wave != p.wave) changed++;
        p.wave = wave;
    }
    p = sanitize(p);
    return changed;
}

}  // namespace synth

#endif
