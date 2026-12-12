# Changelog

Application firmware versions (`kVersionMajor.kVersionMinor` in the app's `Global.h`; the
SD-card package is named after it). Rolling back = installing an older package.

## v2.11

Center panel graphs, GLOBAL DSP view and ABOUT, SYNC panel, SWING, LOOP, PLUCK / RING / FOLD, 24 dB filter,
VOXEL CANYON and HYPERSPACE visuals, 32 new synth presets (120 in all). `kVersionMinor` 11.
Released together with v2.09 and v2.10. Tested on a device except LOOP, the two new visuals and the new presets.

- **`Core/Library/Panel/`**: the panel renderer and shared graphs of the official Randomwaves
  firmware V1.10 (`common/panel`, MIT; credited in NOTICE), recoloured to Gold Rush (`kAccent` gold,
  `kAccent2` orange). Column compositor: only changed pixels are written (`Lcd::drawColumn`, new).
- **`ControllerPanel.cpp`**: `panel_service()` (main loop, every 40 ms) opens the panel over the
  beat grid (x 305-939, y 131-439; layer names stay) in the FILTER 1/2, EQ, EFFECT 1/2, REVERB,
  LFO, MIXER, RHYTHM and METRONOME menus, updates it when a value changed and gives the grid back
  in the other menus. No setter knows about it. While it is open, the grid functions
  (`lcd_drawBeat/clearBeat/drawSong/clearSong/drawMeasureBar`) draw nothing and the layer lines
  stop at x 300. VISUALS and the centre alert box make it redraw.
- **`panel_buildView()`** (in `ControllerLcdMenu.cpp`, which already holds the value tables:
  Global.h tables are copied into every file that uses them) converts the v1.01 settings into
  physical units. The LFO table (64 KB) is reached through `lfo_table()` in `ControllerLayer.cpp`
  for the same reason. Rhythm has no swing or loop in this firmware (shown straight, whole song).
- **GLOBAL DSP view** (`Panel/FlowGraph.*`, new): in GLOBAL, hold ADD and press HOME to swap the
  songs for an overview of the whole sound engine (pressed again: ABOUT, then the songs; HOME alone
  still starts VISUALS). Ten LFO boxes (wave, rate, on/off) and the signal chain FIL 1 / FIL 2 ->
  EFF 1 / EFF 2 / REVERB -> EQ -> MIX, each box with a small live graph of its settings (filter
  and EQ response, delay repeats, compressor curve, drive, reverb tail, master/limiter) and
  greyed out while off. Layout after the V1.10 GLOBAL DSP view, rewritten as a hardware-free
  renderer; only boxes whose settings changed are redrawn. `panel_buildView()` now shares its
  filter / EQ / reverb / effect conversion with `panel_buildFlow()`. Flash +8 KB (874/896 KB),
  RAM_D1 +0.4 KB.
- **SWING** (`Global/Swing.h`, new; METRONOME menu knob 7 SWING 50-75 %, knob 8 SWING GRID
  1:4 / 1:8 / 1:16 / 1:32, default 1:16): every second grid step plays later (66 % ~ triplet feel).
  Beats stay stored straight; the sequencer plays each at its swung time (the mapping and the
  "due within a few ticks" rule follow V1.10, so hits a tick apart are never lost), the play
  pointer searches by play time, and live recording stores hits straight again, so changing SWING
  later moves them too. Pairs start at every bar line. Saved in the project in unused bytes
  784-786 (layer 3's asset entry tail, 'W' marker): older files and older firmware are unaffected.
  The RHYTHM panel shows the swing. `Tests/test_swing.cpp`: monotonic, bar-safe, inverse, and a
  simulated sequencer plays every beat once, in order, for every setting.
- **PLUCK** (`Global/PluckVoice.h`, new): a plucked string (Karplus-Strong) as a SYNTH WAVE, on
  the WAVE knob right after FM. The MOD page knobs become PICK (where the string is picked, 50 %
  round .. 5 % thin), BRIGHT and SUSTAIN (0.15-12 s ring). The loop filter is the symmetric 3-tap
  low-pass, exactly one sample of delay at any brightness, so the string is in tune (within 6 cents
  up to 1.3 kHz). The pick burst is made sample by sample during the first period (two noise
  generators, the second PICK samples behind, form the pick comb), so many layers picking on one
  tick cost no extra CPU. SLIDE glides the ringing string without a new pick. Filter, DRIVE, AMP
  and LFO work as usual; choosing PLUCK sets the AMP page to ring (status message). One delay line
  per voice plus one for the graph in free SDRAM (`RAM_PLUCK_ADDRESS`, 11 x 8 KB). Wave number 16,
  after the drums, so saved files keep their waves (older firmware plays it as a saw). OSC / MOD
  pages draw the real string over its ring time. Five presets (BANJO BOB, HARP SEAL, KOTO KID,
  NYLON NAP, STEEL TOE); random "pluck" sounds become strings now and then.
  `Tests/test_pluck.cpp`: tuning, ring time, brightness, bounds, level, voice life, SLIDE, knob order.
- **SYNC panel** in the IO menu (the V1.10 SyncGraph, now wired): SYNC IN / OUT and MIDI IN / OUT
  lanes over one bar with their PPQN, the role (INTERNAL / MASTER / SLAVE), the tempo, and live
  squares while a sync pulse or MIDI clock comes in.
- **GLOBAL ABOUT**: held ADD + HOME in GLOBAL now steps songs -> DSP view -> ABOUT -> songs. ABOUT
  shows firmware, base, processor, audio, SD card (cached space, no FAT scan), SYNC IN / OUT,
  MIDI IN / OUT and CPU load / peak (values redraw when they change), plus credits.
- **LOOP** (Rhythm menu, hold ADD and turn BAR): OFF, 1 .. BAR - 1 bars. Playback repeats the
  block of that many bars around the play position (blocks start on a multiple of their length;
  one past the song end moves back). The sequencer wraps at the block end, re-points every layer,
  applies a waiting bank change there, and stops / resets there if one was armed beyond it. Song
  mode waits while a loop is on. Shown in the BAR field ("8  L3-4", gold) and the RHYTHM panel.
  Changing BAR or MEASURE ends it; not saved (a live tool). ADD's long-press LOCK is cancelled.
- **RING and FOLD** synth waves (after FM on the WAVE knob, before PLUCK). RING: a sine
  ring-modulated by a sine at RATIO x the note; DEPTH goes plain -> AM -> ring (bells, metal,
  robots). FOLD: a sine through a smooth wavefolder (sin(pi/2 x)); FOLD drives it into more folds,
  SYMMETRY (16 steps on the RATIO knob) tilts it, with a DC blocker. Both use the MOD page knobs
  and the FM DECAY envelope (100 = HOLD) and follow velocity; the knobs are renamed for them, and
  OSC / MOD pages draw their shape. Presets FOLD GOLD, MEGA FOLD, RING THING, TIN ROBOT. Wave
  numbers 17 / 18 (older firmware: saw). Tests in `test_pluck.cpp`.
- **FILTER SLOPE 24 dB** (FILTER 1 / 2 menus, after 06 / 12): a second biquad of the same type at
  Q 0.707 after the first, so RESONANCE is not squared. Switching to 24 starts the second stage
  from the first stage's state (no click). The panel and DSP view draw the real response.
- **Flash -66 KB**: the tables in `Global.h` (and `Lfo.h`, `Metronome.h`) are now C++17 `inline`
  variables. A namespace-scope `const` table has internal linkage, so every .cpp that used one had
  its own copy (kNumberDataLibrary six times, sinTable four, ...). Same values, same code; the map
  file now shows no duplicated table. Flash 818/896 KB (was 883).
- **VISUALS: VOXEL CANYON and HYPERSPACE** (`Global/SpaceScenes.h`, new; host-tested and previewed
  as PNG in `Tests/test_space.cpp`) replace CLASSIC and DEMO SCENE, the two styles with the edition
  name in them (still 20 styles; SPEAKER's badge now reads DRUMBOY, the robot is DJ DRUMBOY, INFO
  without a project name shows UNTITLED). VOXEL CANYON: a 90s voxel flight (front-to-back column
  renderer with an occlusion line, bilinear height and light) over a tileable fractal map (5
  octaves of value noise, histogram-remapped to 22 % sea, steep peaks), a new world each time;
  space-age sky with a spectrum aurora, stars and a ringed planet turning with the heading. Hits
  roll shock waves across the land, the bass lifts it, bars flash. Drawn in the GEISS / MILK
  buffer (160 x 88, 6 x 6 blocks). HYPERSPACE: full-resolution vectors - warp streaks out from
  behind a rotating wireframe planet with rings (back half hidden, ring behind the planet hidden),
  photon rings per hit in the layer colour, a warp jump on every bar, WARP factor on the HUD. Drawn
  incrementally; the test checks that erasing leaves a black screen and nothing is drawn off it.
  Both use the shared pixel-buffer union (no new RAM; DTCM 113 KB with the old styles' state gone).
  Flash 836/896 KB.
- **32 new synth presets** in `Global/SynthPresets.h` (120 synth presets now), sorted in with the
  others. 14 classic-synth tributes: BLADE RUNS (CS-80), BUCHLA-LA (Buchla 100, FOLD), DX7 UP (DX7
  FM bass), FAIRYLIGHT (Fairlight orchestra hit), HARP 2600 (ARP 2600 ring lead), JOOPITER
  (Jupiter-8), JUNE-O 106 (Juno-106), MINI MOOSE (Minimoog), MS. TWENTY (MS-20), OBI-WAN X
  (OB-X/OB-Xa), PPG WAVEY (PPG Wave, FM 7:1), PROFIT 5 (Prophet-5), PUTNEY PAL (EMS VCS 3),
  TB-3PO (TB-303). 18 deep basses after classic bass synths (TAURUS MOO, SUB FATTY, SHY 101,
  HOOVER UP, ...). Covered by the preset checks in `test_synth_voice.cpp`.
- RAM: column tables and compose buffers in DTCM (`PANEL_RAM`, ~9.5 KB; DTCM 114/128 KB).
  Flash +30 KB (866/896 KB).
- `Tests/test_panel.cpp`: every panel (and the DSP view) stays inside its area, an update equals a fresh draw, and
  `./test_panel <folder>` writes PNG previews. `Tests/host/main.h` lets tests include the LCD fonts
  (CI adds `-I"02 Software/Tests/host"`).

## v2.10

DRUM SYNTH: ten synthesized drum models on SYNTH layers. `kVersionMinor` 10; the package is
`Drumboy_Pro_Fw_Moffe_02_10.bin`. Inspired by the drum engines of the official firmware V1.10
(KICK, SNARE, TOM, HAT, CLAP), written from scratch for the Moffe synth voice and extended.

- **`Global/DrumVoice.h`** (new, host-tested in `Tests/test_drum_voice.cpp`): KICK, SNARE, TOM,
  CLAP, HAT, CYMBAL, RIM, COWBELL, CONGA, ZAP. Per hit: sine bodies with pitch sweep and TONE
  waveshaping, noise through state-variable filters, six-square metal bank (classic hat/cymbal
  ratios, SPREAD detunes them), clap bursts + room tail, a click transient (SNAP). Everything
  knob-dependent is computed at the trigger; per sample a few oscillators, one-multiply
  envelopes and at most two SVFs. Retrigger declick (old output fades over ~1 ms).
- **Shared knobs for every model:** TUNE (+-24 semitones, 0.48 per step), DECAY, TONE, SNAP; three
  model knobs A/B/C with the model's own names (PUNCH, WIRES, METAL...); VARIANCE (random
  pitch/decay/tone/level per hit), CHOKE (groups 1-4, a hit fades the other drum layers of the
  group in a few ms; done in `processAudioLayer()` when a voice starts) and ACCENT (a GHOST beat or
  soft MIDI key is darker and less snappy).
- **Synth integration** (`SynthVoice.h`): WAVE values `kDrumFirst..` after FM (`synth::isDrum`).
  `render()` has a drum path that replaces the oscillators and the AMP envelope (the hit always
  rings to its end; the gate only drives MIDI Note Off) but keeps the ladder filter + its
  envelope, DRIVE and the layer LFO (PITCH scales the drum, LEVEL, CUTOFF). The beat's note tunes
  the drum (ratio to C4), so the NOTE page, harmony and the arpeggiator work on drums.
- **Pages:** with a drum WAVE the OSC page becomes **DRUM** (WAVE, TUNE, DECAY, TONE, SNAP, LEVEL)
  and the MOD page **SHAPE** (A, B, C, VARIANCE, CHOKE, ACCENT) via `Controller::synthFunctionAt()`
  and `kEncoderDrumFunction`. Both show one hit drawn by the real engine (`lcd_drawDrumGraph`, at a
  reduced rate, ~20k samples). Entering the drums opens the filter (`drumNeutral`); changing the
  model loads its A/B/C defaults. The AMP page says drums ignore it.
- **22 drum presets** (alphabetical, after the synth presets); the PRESET knob steps through the
  family of the current sound (drums or synth sounds, also USER slots). ADD hold on a drum page =
  random drum of the same model (`randomDrum`), ADD tap = variation that keeps the model.
- **Files:** drum values (10 bytes per sound, `synth::packDrum`) in a new "SYD1" block after ARP1
  in the project's `.rwn`, after SYX1 in drumkits and in `SynthUser.rws`. Older firmware stops
  before it (and plays a drum WAVE as SAW).
- New encoder functions `ENC_DRUM_*` (0x9E-0xA7); `ENC_FNC_NONE` = 0xA8.

## v2.09

Freeze fixes: the device could stop responding at random. `kVersionMinor` 9; the package is
`Drumboy_Pro_Fw_Moffe_02_09.bin`. Most of these bugs are in the factory code (v1.01) too.

- **I2C3 recovery re-initialises the bus** (`I2C3_BusRecover()` in `Core/Src/i2c.c`). The old
  `keyboard_resetI2C()` only pulsed the RCC reset, which left I2C3 disabled with `TIMINGR = 0` while
  the HAL handle stayed READY. The next keypad read never finished, so pads and buttons were dead.
  The codec (same bus) then hung for good on the next volume / mute / line-in change. The recovery
  now de-inits, clocks up to 9 SCL pulses as GPIO until SDA is released, sends a STOP, resets the
  peripheral and runs the full init again. It never calls `Error_Handler`. `i2c3RecoverCount`
  lets an in-flight keypad read know its buffer is stale.
- **Keypad scanner timeouts** (`keyboard_read`): a read that has not finished after 20 ms, or a bus
  that is not ready after 50 ms, triggers the recovery and retries the same keypad. A transfer that
  ends with an error (NACK, bus error), or one interrupted by a recovery, is retried instead of
  parsed, so it can no longer invent key presses.
- **Lost MCP23017 interrupts**: INT lines are edge-triggered, so one missed edge left INT low and
  that keypad dead. The scanner now also reads a keypad whose INT pin has been low for 5 ms with no
  read pending.
- **Codec transfers are bounded** (`Dac.cpp`): `HAL_MAX_DELAY` replaced by 10 ms, and the
  ready-wait by 20 ms. A timeout recovers the bus. `readRegister()` reports failure, so
  `writeRegisterMask()` no longer writes a random value back, and the headphone / line-out
  ramps jump straight to the target instead of stepping up to 255 times from garbage
  (up to ~25 s stall before).
- **Beat generator out of the ISR**: holding ADD in Layer Song ran `layerSong_generateBeat()`
  inside TIM14 (top priority, same as audio), rewriting the beat list under the sequencer and
  drawing on the bit-banged LCD over the main loop. The ISR now only sets
  `layerBeatGenerateType`; `update()` runs it with TIM15 masked. A stage waits until the previous
  one has run.
- **SD removal out of the ISR**: TIM17 used to `f_close`, unmount and draw the alert itself
  (FatFs is not re-entrant). It now sets `sdRemovedFlag`; `update()` does the shutdown, leaves
  the VISUALS first (they mute the UI, so the "insert SD" wait looked like a freeze) and shows
  the alert.
- **Bitcrusher FOLD**: the reflect loop in the audio ISR never ended for an infinite sample and
  took huge numbers of passes for a very loud one. Now the same fold in closed form
  (`fmodf`, period 4 × limit), with NaN / inf / >1e6 samples zeroed.
- **Crashes restart instead of freezing** (`Core/Src/crash_log.c`): HardFault, MemManage,
  BusFault, UsageFault, NMI (clock failure) and `Error_Handler` write a record (type, PC, LR,
  CFSR, HFSR, fault address) to DTCM (NOLOAD, unused by the bootloader) and reset. The next boot
  shows *RESTARTED AFTER A CRASH* and e.g. *HARDFAULT 0801A2B4* for ~5 s, before the RESUME
  question.
- **Watchdog**: IWDG1 at ~32 s (LSI, /256, reload 4095), started at the end of boot and kicked by
  `update()` and the long SD loops (card wait, library scan, sample loading). Frozen while a
  debugger halts the core. A watchdog restart is shown as *RESTARTED: IT FROZE*.

## v2.08

MIDI keyboard for melody layers and an arpeggiator. `kVersionMinor` 8; the package is
`Drumboy_Pro_Fw_Moffe_02_08.bin`.

- **MIDI IN parser rewritten** (`Global/MidiNoteIn.h`, host-tested by `test_midi_in.cpp`, 2,042
  checks): one Note On / Note Off state machine with running status and Note On velocity 0 = Note
  Off, fed every non-real-time byte before the SysEx handler (a status byte ends running status,
  so SysEx data is never taken for notes). Complete notes go into a 32-entry single-producer /
  single-consumer ring (UART ISR → main loop) instead of one flag per message, so chords and fast
  releases are not lost. The old two parallel parsers could take a Note Off status byte for a key
  and played velocity-0 note ons as hits.
- **MIDI keyboard plays the selected layer** (`note_midiIn`) whenever `noteKeysActive()` (NOTE or
  ARP page of a TONE / SYNTH layer, or a SYNTH layer's Layer Instrument pages): key → nearest scale
  degree (`tone::degreeForSemitone`, MIDI 60 = C4 = degree 0 at ROOT C; ties go down) in the key of
  `layer_keyLayer`; gain = (velocity / 127)²; always held until its Note Off (`kPlayHold`), so it
  records with its held length like PAD HOLD. Otherwise the old drum mapping (key % 12 → layer).
  A Note Off ends its note even after the page changed.
- **`note_keyDown`**: `note_padPressed` split into the pad-to-degree part and a shared key-down
  (play / hold / record / ADD step entry) for pads and MIDI keys. `padHoldKey` is now `int16_t`
  (pads 0..9, MIDI keys 1000 + key). A held note on another layer is released first.
- **`kPlayVelocity`** (0x40): MIDI notes set the synth's brightness (`NoteOn::velocity`) to
  0.5 + 0.5 × velocity instead of the FLAT / GHOST switch (sequencer beats unchanged).
- **Arpeggiator** (`Global/Arpeggio.h`, host-tested by `test_arpeggio.cpp`, 16,415 checks incl.
  the MIDI mapping in every scale and key): modes OFF / UP / DOWN / UP/DOWN (no repeated ends) /
  RANDOM; rates 400 / 267 / 200 / 133 / 100 intervals (1/8 … 1/32 with triplets); 1–3 octaves of
  the scale's size; chords TRIAD, 7TH, POWER, SUS4, OCTAVE in scale steps; GATE 10–100 %.
  `layer_playBeat` hands a note of an arpeggiating layer (ARP on, TONE / SYNTH, not FOLLOWing) to
  `arp_start` unless it is a harmony or arp note (`kPlayArp` 0x20). The run lasts the beat's length
  (sequencer; ends when the transport stops), until release (`kPlayHold`; 60 s cap) or 800
  intervals (a pad tap / audition). `arp_tick()` at the top of `interruptPlay()` (runs while stopped
  too) plays each note through `layer_playBeat(..., kPlayArp | kPlayHeld)`, so harmony layers follow
  every arp note and synth notes get exactly the GATE length; TONE notes are faded by the tick.
  Notes above the range fold down an octave. Main-loop writes to the run are made with interrupts
  off; the first note plays on the next tick.
- **ARP page** = Layer Song page 3 (edit → EUCLID → NOTE → ARP): knobs 1 ARP, 2 RATE, 5 OCTAVES,
  6 CHORD, 7 GATE, 8 PAD HOLD (`kEncoderArpFunction`, `ENC_ARP_*` 0x99–0x9D, `ENC_FNC_NONE` 0x9E);
  a pattern preview in the graph area; the pads are a keyboard, UP/DOWN the octave, CLEAR tap = ARP
  OFF, CLEAR hold erases the bank's beats.
- **Saved** per layer in the `.rwn` file as `ARP1` (5 bytes × 10 + `EOF`) after `SYX1`, sanitized
  on load; kept when a layer switches to DRUM and back; reset by `tone_resetLayer`. Older firmware
  stops reading before it and plays plain notes.
- Not yet tested on hardware.

## v2.07

VISUALS batch 2 (20 styles). `kVersionMinor` 7; the package is `Drumboy_Pro_Fw_Moffe_02_07.bin`.
Contains v2.05 and v2.06, which were not released on their own.

- **`Lcd::drawIndexedScaled`:** an 8-bit buffer through a 256-colour palette, each pixel a
  scale × scale block, in one address window: the colour goes on the bus once per screen row and
  is strobed `scale` times, so a full frame is one bus write per screen pixel.
- **GEISS:** 160 × 88 feedback buffer (two frames, DTCM) drawn as 6 × 6 blocks under the hint band:
  fixed-point zoom (0.955 − bass) + slow rotation, 2 × 2 blur, fade 3/frame; waveform, hit sparks
  and a ring on every bar painted in; palette black → theme (cycling) → white, flashing on the bar.
- **MILK TUNNEL** (replaces TUNNEL): distance / angle / shade tables built once, XOR texture
  scrolled by the bass (zoom) and the top bands (twist), per-depth sine warp; same buffer memory as
  GEISS (a union).
- **ROBOT DJ:** turntables spinning with the tempo (jitter while scratching), mixer meters
  (segment bars), body with a bass light, head nodding on the beat phase, arms on the decks or up on
  a loud bar, laser eyes on accents; moving parts are erased in black and the static ones redrawn.
- **DISCO CROWD** (replaces DISCO): mirror ball, sparkles, 8 dancers (layers 1–8) jumping with
  their flash and waving with the beat and highs, a stage-diver every 4 bars, a 16 × 4 floor.
- **PIANO ROLL:** up to 200 notes of the bank's leader melody layers (+ their harmony layers,
  outlined), pitch from `tone::semitones` incl. song transpose, re-collected every 12 frames and
  redrawn on a change (FNV signature); notes flash when the head passes their start (also across
  the loop wrap); a TRANSPOSE banner.
- **KEY WHEEL:** circle of fifths (majors outside, relative minors inside); key from the first
  leader melody layer (minor if the scale's 3rd is 3 semitones), chord = the scale step of the
  song transpose with its third deciding major / minor, roman numeral for 7-note scales; needle
  easing to the chord, bass heart.
- DTCM: 107 KB of 128 KB (the pixel buffers are 56 KB). Not yet tested on hardware.

## v2.06

A new VISUALS line-up. `kVersionMinor` 6; the package is `Drumboy_Pro_Fw_Moffe_02_06.bin`. Contains
v2.05 (FM voice), which was not released on its own.

- **Scenes** (`ControllerVisual.cpp`, `enum Scene`, 16): new **CLASSIC** (bevelled media-player
  window: ribbed title bar, LCD time from the play time, 62-character marquee with the project name,
  info line, L/R level bars, triggered oscilloscope, position bar from `playInterval/songInterval`,
  transport buttons lit by the transport state, SHUFFLE = AUTO and REPEAT = song mode lights, volume
  slider from MASTER, 32-bar analyser with 42 segments and falling peak dots), **SUPERSCOPE**
  (160-point polyline from the waveform, four shapes switching every bar, Y/X tumble with
  perspective, erased by redrawing the previous polyline in black), **MOUTH** (jaw quantised from
  the bass, drawn in 120 six-pixel columns that only repaint what changed; upper teeth = layer meters
  with hit flashes, lower teeth = spectrum, tongue), **EYEBALLS** (10 eyes looking at the loudest
  layer, pop on hits, pupils with the bass, blinks in quiet parts, red veins while
  `limitAlertActive`), **SPEAKER** (cone rings and dust cap quantised from the bass, glitter on
  accents kept clear of the cabinet, tweeter fizz from the top 10 bands, port rings on kicks),
  **DEMO SCENE** (5 copper bars composed per row and only changed rows drawn, FONT_14x18 x2 sine
  scroller, 3-speed starfield kept off the logo, MOFFE logo x4 bouncing on the beat phase),
  **SUNSET DRIVE** (static sky/mountains/palms, sun rows repainted only when their half-width or
  stripe state changes, horizon flash, beat-locked road lines passing behind the palm trunks,
  twinkling stars) and **STEP GRID** (the active bank's beats per 1/16 step, up to 64 columns, beat
  map re-read every 8 frames, play-head flashes). Kept: SHOWTIME, SPECTRO, TUNNEL, KALEIDO (was
  MANDALA), ORBIT, DISCO, RIDGES, LIFE. Removed: PHASE, SPECTRUM, METERS, RAIN, FIREWORKS.
- **Themes:** 9; WINAMP (green → yellow → red, a negative hue spread) and C64 (blue → purple).
- **Keys:** ADD = AUTO (random other style every 16 bars on the bar, 20 s when stopped), CLEAR =
  INFO overlay (`visual_drawOverlay`, every 6 frames). With MUTE/FILL/STYLE held they pass through.
  The hint line is at most 104 characters.
- DTCM use fell from 57 KB to 50 KB (RAIN/FIREWORKS buffers were bigger than the new state).
  Not yet tested on hardware.

## v2.05

FM voice, pitch envelope and filter attack. `kVersionMinor` 5; the package is
`Drumboy_Pro_Fw_Moffe_02_05.bin`. Existing sounds, projects, drumkits and USER presets load and
sound unchanged.

- **SynthVoice.h:** `Wave::kFm` (after `kSample`): a sine carrier phase-modulated by a sine at
  `kFmRatios[fmRatio]` × the note (16 ratios incl. inharmonic 1.41, 2.76, 3.5), index
  `fmIndexFor(fmAmount)` = 10·a² rad × (0.6 + 0.4·velocity) × the FM envelope (1 at the note,
  decaying with `decaySeconds(fmDecay)`; 100 = hold), ramped per sample. DETUNE's second carrier
  shares the modulator. `pitchEnv` (0..100 → up to +48 semitones at the note) decays per block with
  `pitchDecaySeconds(pitchDecay)` (2 ms … 1 s). `filterAttack`: the filter envelope rises linearly
  (`attackSeconds`) from its level before the note, then decays as before; 0 = unchanged
  behaviour (the existing tests pass untouched). Cost: FM adds one sine and a phase wrap per sample.
- **Storage:** the 21-value sound format is unchanged; the 6 new values (`kExtSize`,
  `packExt`/`unpackExt`) follow as an extra `SYX1` block: in the `.rwn` after `HRM1`, in drumkits
  after the `SYK4` tail, in `SynthUser.rws` after the slots. Older firmware stops before it.
  `isDefault` and `sameSound` include them.
- **UI:** a **MOD** synth page after OSC (`SYNTH_PAGE_MOD`, three pages now share LAYER_INST_0):
  1 FM RATIO, 2 FM AMOUNT, 5 FM DECAY (`HOLD` at 100), 6 PITCH ENV, 7 PITCH DEC, 8 FILT ATK. Its
  display shows one FM cycle at full depth and the pitch drop / filter rise over 0.5 s; OSC draws
  the FM shape for WAVE = FM.
- **Presets:** 13 new (79): `808 BOOM`, `BELL TOWER`, `DX PIANO`, `FM BRUISER`, `GONG SHOW`,
  `ICE PALACE`, `KALIMBA`, `LOG DRUM`, `METAL GURU`, `SLOW BLOOM`, `TOM TOM`, `WAH WAH`,
  `ZAP ATTACK`. `randomSound` makes ~25 % of basses/leads/plucks FM, adds pitch drops to some
  basses/plucks and half the effects, and blooming filters to some pads; it also no longer makes
  near-silent HIGH/BAND effects (cutoff far above a noiseless note). `mutateSound` varies FM depth
  and decay on FM sounds and never changes FM/SAMPLE waveforms.
- Host tests: `test_synth_voice.cpp` gained `testModPage` (FM = sine at depth 0, brighter with
  depth, bounded at every ratio/pitch, FM DECAY fades/holds, pitch envelope starts high and settles,
  filter attack rises from the current level, file block round trip). Not yet tested on hardware.

## v2.04

Harmony layers. `kVersionMinor` 4; the package is `Drumboy_Pro_Fw_Moffe_02_04.bin`. Existing
projects load unchanged (no layer follows another).

- `Layer` gained `followLayer` (−1 = off, 0..9) and `harmonyInterval`
  (`harmony::Interval`: 3RD/4TH/5TH/6TH/OCT, UP/DN). Rules in `Global/Harmony.h`: intervals in
  scale steps (an octave = the scale's size), clamped to the range; `stepFollow` never offers the
  layer itself; host-tested by `test_harmony.cpp` (3,257 checks, incl. diatonic thirds in C major
  and exact octaves in every scale).
- **Playback:** the old `layer_playBeat` body is now `layer_playVoice` (one layer). The new
  `layer_playBeat` plays it, then, for a TONE/SYNTH source, every unmuted TONE/SYNTH layer that
  follows it with `harmony::note(note, interval, source scale)` and `kPlayHarmony` (which never
  triggers further harmony, so chains stop after one level). Sequencer beats, pads, auditions,
  slides, PAD HOLD and recorded held notes all go through it; `note_releaseHeld` releases the
  followers' held notes too. `layer_keyLayer()` makes a follower's TONE/SYNTH pitch (and its NOTE
  page pads) use the followed layer's ROOT/SCALE. The sequencer skips a follower's own beats
  (`layer_follows`). Song TRANSPOSE applies on top.
- **UI:** NOTE page knob 4 (`ENC_NOTE_FOLLOW`, no label: the area belongs to the note strip, like
  knob 3 PAD HOLD) = FOLLOW; ADD + knob 4 = interval (ADD as modifier cancels the melody
  generator). The strip shows `FOLLOW L3  3RD UP` in gold and draws the notes the layer will play;
  the NOTE value is greyed while following.
- **Storage:** `.rwn` section `HRM1` + 10 × [follow + 1, interval] + `EOF` after `HLD1`; a project
  with a follower always gets a `.rwn`. `tone_resetLayer` clears it; switching a layer to DRUM keeps
  it for later (inactive on a DRUM layer).
- Not yet tested on hardware.

## v2.03

Song mode TRANSPOSE. `kVersionMinor` 3; the package is `Drumboy_Pro_Fw_Moffe_02_03.bin`.
Existing projects load unchanged (no transpose).

- `songchain::Step` gained `transpose` (scale steps, −7…+7). `currentTranspose(chain, pos,
  running)` gives the playing step's value while the chain runs, 0 otherwise.
- **Playback:** `layer_playBeat` (TONE) and `synth_playBeat` (SYNTH) add `song_transposeNow()`
  to the beat's scale degree before `tone::semitones`, so the move stays in the layer's scale and
  is clamped to its range; the MIDI out note follows. It is read when each note starts, and the
  ISR changes the chain position at the loop end, so a part's transpose starts with its first
  loop and ringing notes keep their pitch. Stored notes are never changed. Pads played while the
  chain runs are transposed too, so recordings stay relative to the pattern.
- **UI:** Rhythm menu, ADD + knob 7 (PART) sets the edited step's transpose (not for END); PART
  shows e.g. `  2  KEY+3`. Using ADD as a modifier cancels its long-press LOCK action.
- **Storage:** 16 signed bytes at `kSongTransposeOffset` = 684 of the project's drumkit block
  (the unused tail of layer 2's asset entry; names are read up to byte 683), written with the
  chain and read only when the chain header is valid. Older files hold zeros (no transpose); a
  cleared slot's filler is out of range and reads as 0.
- Host tests: `test_song_chain.cpp` 21 → 336 checks. Tested on a device by the maintainer.

## v2.02

Names for projects and drumkits. `kVersionMinor` 2; the package is
`Drumboy_Pro_Fw_Moffe_02_02.bin`. Existing projects, drumkits and settings load unchanged.

**Storage.** The name is 10 characters at bytes 490–499 of the 1500-byte drumkit block of
`.rwf` and `.rwd` files (`pname::kNameOffset`), which no firmware used (the layer settings end
at 487, the AUTOSAVE origin is at 488–489, asset references start at 500). Old saved slots hold
zeros there, cleared slots spaces (`kDataDrumkit`): both decode as "no name", as does anything
outside the font's character set. File names on the card are unchanged, so the factory firmware
still loads the files.

**Session names.** `projectName` / `kitName`: random at power-on (`name_initialize`, seeded from
the cycle counter, tick and card serial) and after NEW; read by `sd_loadFile` / `sd_loadDrumkit`
(so also by resume), written by `sd_saveFile` / `sd_saveDrumkit` (so also by AUTOSAVE).
`sd_checkFile` / `sd_checkDrumkit` read the name of the slot under the cursor
(`fileSlotName` / `kitSlotName`; not for the auto-save).

**Menus.** File and Drumkit menu knobs 6–8: `ENC_NAME_CHAR` (the character at `nameCursor`,
drawn in the accent colour, `_` on a space), `ENC_NAME_CURSOR`, `ENC_NAME_RANDOM`. The
LOAD/SAVE/CLEAR values are drawn by `lcd_drawSlotLabel`: the slot's name, or `FILE_007` /
`DRUM_007` without one; the active tab's header carries the slot number (`LOAD   007`).

**Random names.** `Global/ProjectName.h`: ADJECTIVE THING ("NEON YAK"), TITLE THING ("DJ
BLOOP") or THING NUMBER ("YAK 303"), always 10 characters or fewer and never the same twice in a
row; host-tested by `test_project_name.cpp` (120,160 checks). The six `lcd_draw*_Load/Save/
ClearData` functions lost their `sprintf`s: warnings 464 → 440. Tested on a device by the maintainer.

## v2.01

AUTOSAVE with resume at power-on, and crash-safe saving. `kVersionMinor` 1; the package is
`Drumboy_Pro_Fw_Moffe_02_01.bin`. Existing projects, drumkits and settings load unchanged.

**Crash-safe saving.** `sd_saveFile`, `sd_clearFile`, `sd_saveDrumkit` and `sd_clearDrumkit`
no longer open the slot's file with `FA_CREATE_ALWAYS` (which truncated the old version before
the new one was written). They write complete temporary files (`System/Save.tmf`, and
`System/Save.tmn` for a project's `.rwn`), then a 93-byte commit record `System/Save.cmt`
(magic, destination paths, what to do with the `.rwn`, checksum, end marker), then replace the
real files (unlink + `f_rename`; the `.rwn` first, the main file last). `sd_applyCommit` runs
before every save and at power-on (`sd_recoverSave`): with a valid record it finishes the
replace (idempotent), without one it deletes the temporary files, so a power cut leaves either
the old or the new version. Record format and the recovery plan are in `Global/Autosave.h`,
host-tested by `test_autosave.cpp` (every torn or bit-flipped record is rejected).
`sd_saveNotes` now writes to a given path and reports whether a `.rwn` is needed; the old
`sd_deleteNotes` is replaced by the commit's "delete side file" mode.

**AUTOSAVE.** `autosave_service()` in the main loop saves the session as an extra project,
`System/File/Autosave.rwf` + `.rwn` (slot number `kAutosaveFileNum` = 0xFE; the File menu
never shows it), when it is dirty (any key or knob event; recording keeps it dirty) and idle:
10 s stopped, 30 s playing, at most every 30 s, never while recording, during an alert, a file
load/save or the test screen. The auto-save stores the project's slot in bytes 488–489 of the
drumkit block (`'S'`, slot + 1), which no firmware uses. File menu knob 5 `AUTOSAVE` ON/OFF
(`ENC_FILE_AUTOSAVE`); System.rwp grows to 25 data bytes: [23] on/off and [24] "resume pending",
both tagged (0xA0|on, 0xA5) so old or factory bytes read as ON / not pending.

**Resume.** At the end of boot `autosave_askResume()` shows **RESUME LAST SESSION?**
(`ALERT_RESUME`) when AUTOSAVE is on, an auto-save is pending and the file is valid. ADD loads
it like LOAD (no auto-play) and restores the slot; CLEAR starts fresh. Either answer clears the
pending flag until the next auto-save.

**File menu.** `currentFileSlot` follows LOAD, SAVE, NEW and resume; the LOAD/SAVE/CLEAR tabs
start at it instead of FILE_001.

Also: `lcd_drawAlert` has a default text (fixes a maybe-uninitialized warning). Warnings
467 → 464. AUTOSAVE and resume confirmed working on a device by the maintainer.

## v2.00

The biggest update so far, and the first release since v1.10: a new major version. It contains
the test builds v1.11 (SYNTH layers), v1.12 (synth sound design) and v1.13 (presets, envelope,
LFO, PAD HOLD), which were not released on their own and are described below, plus what was
built as v1.14: VISUALS, the Moffe Edition look, 66 alphabetical presets, synth names in the
track list and recorded PAD HOLD lengths (this section). `kVersionMajor` 2, `kVersionMinor`
0; the package is `Drumboy_Pro_Fw_Moffe_02_00.bin`. Nothing about the files changes with the
number: projects, drumkits and settings from every earlier version load.

**The Moffe Edition look ("Gold Rush").** `kAccentColor` (gold #FFC21A, `0xFE03`) replaces the
factory cyan everywhere in the UI (menu headers, play bar, active values), `kAccent2Color`
(orange #FF8A1F, `0xFC43`) replaces magenta, and `kLayerSelectedColor` is light gold #FFE27A. The KNOB /
SONG footer labels are drawn in orange (`lcd_drawFooterLabel`). The SD card's panel images
still carry the factory cyan play bar and magenta footer labels; `lcd_drawPage` paints over
them, so no new images are needed. Boot screen: MOFFE in gold with a deep ruby (#8A1028) drop shadow, gold
shades rim, EDITION fading in to ruby with a gold line under it (`kEditionShadow*`,
`kEditionLabelColor`, `kEditionUnderline*`). The factory test screens are unchanged. VISUALS
gets a GOLD RUSH theme (now the default; seven themes). The selected beat in Layer Song is ruby (`kBeatSelectedColor`) and its marker 4 px wide instead of 2, so it stands out from the light gold beats of the selected layer. The panel and icon images on the SD card are recoloured in their RAM palettes right after loading (`vis::recolor`: cyan and green to gold, magenta to orange, shading kept, the red record icon untouched), so the play icon is gold too. Also fixed: two `sprintf` overflows
into 3-byte buffers in the footer bank numbers.

**VISUALS mode: full-screen music visuals.** HOME (CENTER) on the home screen turns it on;
LEFT/RIGHT = style, UP/DOWN = colour theme, HOME = off, any menu-panel key leaves and opens its
menu. Pads, transport, MUTE/FILL/STYLE and the home-screen knobs keep working.

- Thirteen styles. Added later in v1.14: RAIN (digital rain, one column per band, hit
  bursts), FIREWORKS (a rocket per hit, bursting in the layer's colour), MANDALA (waveform and
  spectrum mirrored into eight turning wedges), DISCO (light-up floor: eighth-note patterns,
  bar checkerboard, tiles per hit), RIDGES (stacked spectrum ridge lines, painter's algorithm
  for hidden lines), LIFE (Game of Life per eighth note, gliders / R-pentominoes per hit).
  DTCM use 57 KB of 128 KB.
- The first seven: SHOWTIME (layer lights + VU + spectrum + triggered scope + beat-synced neon
  floor), ORBIT (layers as planets, hit ripples and lightning, bass core, one planet per bar),
  PHASE (phase portrait of the output with a three-generation trail), SPECTRUM (32 mirrored
  bars with caps), SPECTRO (scrolling spectrogram with beat ticks), TUNNEL (frames per eighth
  note, bold on the bar, starfield), METERS (two VU needle meters + ten layer ladders). Six
  themes: SYNTHWAVE, ACID, OCEAN, FIRE, ICE, RAINBOW.
- Drawing: the panel has no frame buffer, so each style erases exactly what it drew the frame
  before; ~30 fps from the main loop. While VISUALS is on the LCD driver is **muted**
  (`Lcd::setMuted`, every public draw call returns at once), so the normal UI keeps its state
  but draws nothing; leaving redraws the home screen in full (page, layer rows, songs, tabs,
  icons, play bar, home menu, a pending alert). An alert ends VISUALS.
- Data: while VISUALS is on, the audio ISR copies the output (1024-sample stereo ring) and peak
  levels (master and per layer) into `visTap`; `layer_playBeat` records hits. The main loop runs
  a 1024-point FFT (32/64 log bands, 40 Hz–16 kHz). Maths in `Global/Visuals.h`, host-tested by
  `test_visuals.cpp`.
- Memory: the visuals live in **DTCM** (new `.DTCM` NOLOAD section in the linker script, 30 KB of
  128 KB; it was unused). RAM_D1 is unchanged. Flash +25 KB.
- Also in this version: recording with PAD HOLD keeps the held note lengths (see v1.13 below;
  it was added after the v1.13 test build).

**SYNTH presets: 66, alphabetical.** 34 new factory sounds (ALIEN SPA, BEE SWARM, BIG FUZZ,
COWBELL!, DEEP SPACE, DISCO DUCK, FAIRY DUST, HYPERDRIVE, KAZOO KING, NINJA STAR, TOY PIANO,
UFO LANDED, VIKING, ZOMBIE, …); the PRESET knob lists them A–Z, then USER 01..16. EMPTY MIND is
still the default sound (found by `synth::defaultPresetIndex()`, no longer index 0). Presets
are not stored by index anywhere, so old projects are unaffected.

**Track list shows the synth sound.** A SYNTH layer's row on the main screen shows its sound
like a sample name: the preset name (`USER nn` for a saved sound), `NAME*` once edited, `SYNTH`
for a sound of its own. Found by comparing the sound with the presets (`synth::sameSound`,
PAD HOLD ignored), so it also works after loading a project or drumkit; the PRESET knob and the
SOUND page start from that preset too. Updated on preset/random/undo/knob changes, MODE
changes, paste, project and drumkit loading.

## v1.13 (test build, released in v2.00)

**SYNTH: presets, random sounds, AMP envelope, filter types, its own LFO page, synth sounds in
drumkits and the instrument copy (step 4d)**

- **Six synth pages** (Layer Instrument of a SYNTH layer; the layer key steps through them):
  SOUND → OSC → FILTER → AMP → LFO → routing. Two pages share each `LAYER_INST_x_MENU`
  (`kSynthPageMenu`, `Controller::synthPage`); the menu opens on SOUND.
- **SOUND page:** **PRESET** (knob 1) browses 32 factory sounds with epic and silly names
  (`ACID TRIP`, `WUBZILLA`, `DRAGONROAR`, `BOOMSTICK`, `TSS TSS`, …; basses, leads, plucks, keys,
  pads, strings, brass, drums and effects) and then the USER slots; every step plays a note.
  **SAVE TO** (knob 2) picks USER 01–16; **ADD** saves the sound there
  (`System/Preset/SynthUser.rws`, "RWSYNUSR" + 16 × [used, 20 values], loaded at start-up).
- **Random sounds:** on OSC / FILTER / AMP / LFO, **ADD hold** = a new random sound on release
  (a bass, lead, pluck, pad or effect with values in that family's useful ranges), **ADD tap** = a
  variation (three settings move 5–15 steps, sometimes the waveform). ADD used with a knob or
  UP/DOWN does nothing on release.
- **Undo:** a **CLEAR tap** on any synth page brings back the sound from when the Layer
  Instrument menu was opened. CLEAR hold still resets.
- **AMP page:** **ATTACK** (1 ms–3 s), **AMP DECAY** (5 ms–5 s) to **SUSTAIN**, **RELEASE**
  (5 ms–5 s), and **GATE** (moved here from FILTER). The defaults reproduce the old fixed 2 ms /
  full / 12 ms envelope, so existing sounds are unchanged. The display draws the envelope.
- **PAD HOLD** (AMP page knob 8; NOTE page knob 3 for TONE and SYNTH layers, shown as `HOLD` in
  the strip): ON = a pad note sounds while the pad is pressed and is released when you let go
  (SYNTH: gate held up to 60 s, then RELEASE; TONE: the sample fades out in ~1 ms). The newest
  pad owns the note. Stored with the sound (21st value) but kept when presets, random sounds or
  undo change the sound. Files: "SYN6", "SYK4", "RWSYNUS2" (older v1.13 test-build files load).
  **Recording with PAD HOLD keeps the note length**: the release stores how long the pad was
  held (per beat, in sequencer intervals), and playback sounds the note exactly that long
  instead of GATE % (SYNTH: gate = held length; TONE: fades out after it). A SLIDE into the next
  note still wins. While the pad is still down the sequencer does not retrigger the new beat.
  Saved in the `.rwn` file as "HLD1" after the slides. `Beat` grew from 8 to 10 bytes
  (RAM_D1 92.1% → 94.2%).
- **FILT TYPE** (FILTER page, knob 7): LP 24 (as before), LP 12, BAND, HIGH, tapped from the same
  ladder (classic mode mixing), so it costs a few multiplies per sample.

- **LFO page** for SYNTH layers: pressing the layer key in the Layer Instrument menu now goes OSC
  → FILTER → **LFO** → routing. Knobs: **1 LFO SHAPE** (SINE, TRIANGLE, SAW DOWN, SQUARE, RANDOM
  = sample & hold), **2 LFO RATE** (tempo-synced: 1/32, 1/16, 1/8T, 1/8, 1/4T, 1/4, 1/2, 1, 2, 4,
  8 bars; bars follow the Rhythm menu's MEASURE), **5 LFO DEPTH** (0 = OFF, the default),
  **6 LFO TARGET** (CUTOFF ±3 octaves, PITCH vibrato up to ±12 semitones with a cubic curve so
  low depths are a gentle vibrato, LEVEL tremolo down to silence), **7 LFO RETRIG** (FREE = runs
  on across notes, NOTE = restarts with every note except slides). The display shows the wave,
  as tall as DEPTH, with a marker that follows the voice's LFO.
  Everything is on the synth's own page, so no setup in the global LFO menu is needed (an early
  test build used ADD + CUTOFF to pick a global LFO, which needed switching on in the LFO menu
  and was hard to discover; that was replaced before release).
- The LFO runs per voice in the audio interrupt, once per 32-sample block, and keeps running
  between notes; SQUARE/RANDOM steps are smoothed over ~2 blocks and LEVEL is ramped per sample,
  so nothing clicks. PITCH never pushes the oscillator past Nyquist.
- **Drumkits** now include each layer's MODE (DRUM / TONE / SYNTH) and its whole SYNTH sound,
  LFO included. Saved as a "SYK2" section after the kit's "EOF": older firmware reads a fixed
  size and never sees it. Kits saved by older versions have no such section: loading one leaves
  the layers' MODE and synth sound as they are, so an old drum kit never wipes a synth line.
- **Instrument copy/paste** (Layer Instrument menu) carries MODE and the SYNTH sound too: a synth
  layer pastes as the same synth, and the page swaps between sample and synth pages if needed.
- **NOTE page pads no longer edit by accident** (from hardware testing: trying sounds after a
  recording changed the track). While stopped, pads only play. Step entry is now **ADD + pad**
  (the strip shows `ADD+PAD: STEP`). ADD hold (new melody) now fires when ADD is released, and
  not at all if ADD was used with a pad or UP/DOWN, so holding ADD for step entry can never
  overwrite the melody.
- **Wider note range** (from hardware testing: "range too small"): UP/DOWN moves the pad
  keyboard 4 octaves down and 3 up (was 2 and 1), and notes may lie five octaves of the scale
  either side of the root (was two), so TRANSPOSE and the NOTE knob reach as far. The beat's
  note byte now uses its spare bit 7: degrees -64..63 (host-tested packing; it is never stored on
  SD, the `.rwn` file keeps one signed byte per note as before).
- Projects: the `.rwn` sound section is now "SYN6" (21 values per layer: sound, LFO, AMP,
  filter type, pad hold), drumkits "SYK4". v1.12 ("SYN2") and v1.11 ("SYN1") projects still load, as do
  the v1.13 test builds' files.

Under the hood: `synth::pack/unpack/isDefault` are the single place for the sound's file layout
(project, drumkit), host-tested for round trips, old shorter records and junk. `SynthVoice.h`
gained the LFO (`lfoValue`, `lfoIncrement`, `advanceLfo`; `render(..., lfoIncrement)`), tested
for shape ranges, tempo lock (1/4 at 120 BPM = 2 Hz, bars in 3/4 and 4/4), audible effect on all
three targets, click-free tremolo, retrigger/free/slide behaviour and bad input.
`tone_setMode()` is now the one click-free way to switch a layer's MODE (NOTE page, drumkit
load, paste). The LFO page shares `LAYER_INST_2_MENU` with routing (`synthLfoPage`), with its own
knob row in `kEncoderSynthFunction`. RAM_D1 92.0 %, app +8.6 KB. No new compiler warnings.
## v1.12 (test build, released in v2.00)

**SYNTH: DETUNE, SUB, NOISE, SLIDE and sample waveforms (steps 4b + 4c)**

- **OSC page** (Layer Instrument page 1 of a SYNTH layer) now uses all its knobs: **1 WAVE**,
  **2 DETUNE** (two oscillators spread up to ±40 cents around the note, the second one starting
  at a random phase like a free-running analog oscillator: thick, chorus-like), **5 LEVEL**,
  **6 PITCH**, **7 SUB** (a square one octave down), **8 NOISE**.
- **WAVE = SAMPLE:** the layer's loaded sample is played as one cycle of the waveform, so any
  single-cycle WAV on the card becomes an oscillator (load it while the layer is in TONE or DRUM
  mode, then switch to SYNTH). DETUNE, filter and everything else apply. The display shows the
  cycle, or `NO SAMPLE LOADED`.
- **SLIDE per beat** (NOTE page, **ADD + UP** = on, **ADD + DOWN** = off for the selected beat):
  the note slides in from the previous one, 303 style. On SYNTH layers the previous note is
  held until it and the envelopes keep running (true legato); on TONE layers the sample
  retriggers but the pitch slides. Slide time = GLIDE, at least about 36 ms. The NOTE value shows
  `SLIDE`, the strip joins the two notes, CLEAR (tap) undoes slides too, and MIDI out overlaps
  the notes so external mono synths play legato.
- Saved with the project (`.rwn`: "SYN2" with the new values, "SLD1" with the slides); projects
  saved by v1.11 still load. Older versions ignore both.
- **Fix: GLIDE on SYNTH layers** (found in hardware testing). The voice only glided if the
  previous note was still sounding; with GATE below 100 it had usually faded out (gate plus
  release) before the next beat, so the next note jumped. The voice now remembers its last pitch
  and GLIDE slides from it, as on TONE layers; only the very first note after a mode change jumps.
- **Fix: DRIVE was hardly audible** (found in hardware testing). It only clipped before the
  filter, which smoothed the harmonics away, and the level makeup cancelled the rest. DRIVE now
  also saturates after the filter (1–30× gain, normalised, fading in over 0–25): from warm to
  loud and square-ish. DRIVE 0 stays clean; the default (25) is a little warmer than before.
- **Fix: DETUNE was too subtle** in its first take (25 cents in one direction); now ±40 cents
  around the note with a random start phase for the second oscillator.

Under the hood: SLIDE shares the beat's note byte (bits 0-5 note, bit 6 slide; host-tested
packing), so it costs no RAM; snapshots carry it through MOVE, SHIFT ALL and EUCLID MERGE. The
sequencer passes "slides in" and "the next beat slides in" with each trigger. `SynthVoice.h`:
detune/sub/noise mix, linear-interpolated table oscillator, legato start; `test_synth_voice.cpp`
now 2.96 million checks (everything at maximum stays bounded, table accuracy < 0.001, legato
keeps the envelopes and glides). RAM_D1 +368 B (91.9 %), `processAudioLayer` +0.6 KB. No new
compiler warnings.

## v1.11 (test build, released in v2.00)

**SYNTH layers — a built-in synth voice (step 4a)**

- **MODE on the NOTE page has a third value: DRUM → TONE → SYNTH.** A SYNTH layer plays its notes
  with a built-in voice instead of a sample; no sample needs to be loaded. Everything from the
  NOTE page works the same: scale, root, GLIDE, TRANSPOSE, the pad keyboard and the melody
  generator. The layer goes through EQ, filters, effects, reverb, mixer and LFOs like any other.
- **Layer Instrument menu (I + layer) of a SYNTH layer:**
  - **Page 1 OSC:** **1 WAVE** (saw, square, triangle, sine), **5 LEVEL**, **6 PITCH** (as for
    samples, LFOs included). The display shows the waveform.
  - **Page 2 FILTER:** **1 CUTOFF**, **2 RESONANCE**, **5 ENV AMT** (how far each note opens the
    filter), **6 DECAY** (how fast it closes, 20 ms – 2 s), **7 GATE** (how long a note is held,
    as % of the time until the next beat), **8 DRIVE** (saturation). The display shows the filter
    envelope and the gate.
  - **Page 3** routing (EQ / FILTER / EFFECT / REVERB) as before.
- **Accent for free:** a beat's VELOCITY decides the accent. FLAT beats play full and bright;
  GHOST beats softer and darker.
- **MIDI out:** a SYNTH layer sends its notes with the real note length (Note Off when the gate
  ends).
- **Saved with the project** in the `.rwn` file, after the part older firmware reads: v1.09/v1.10
  open the project with the layer as a DRUM layer and its notes intact. CLEAR in the Layer
  Instrument menu and NEW FILE reset the sound. Not part of drumkits or the instrument copy.
- Coming next (4b/4c): DETUNE, SUB, NOISE, per-beat SLIDE, single-cycle WAVs from the card.

**Fix: erasing beats on the EUCLID and NOTE pages**

- On these pages CLEAR only undid, so a layer could not be erased there, including TONE and
  SYNTH layers, which are edited on the NOTE page (reported from a hardware test). Now, as on
  the edit page, **holding CLEAR erases all of the layer's beats** in the bank; a **tap** still
  undoes. After an erase the page starts over from the empty layer, so the next EUCLID knob turn
  or CLEAR tap can't bring the erased beats back. The hint reads **CLEAR: UNDO  HOLD: ERASE**.

Under the hood: the voice is a pure header, `Global/SynthVoice.h`, host-tested in
`test_synth_voice.cpp` (2.19 million checks). The tests cover every waveform at maximum resonance,
drive and envelope, filter stability, gate and release, click-free retrigger, glide and accent.
It uses a PolyBLEP saw/square, a 4-pole low-pass with soft-clipped resonance feedback (all states
provably inside ±1), a 2 ms attack and a 12 ms release. Filter coefficients are computed once per
32-sample block. The sequencer prepares each note (pitch, level, velocity, gate from the beat
length) and hands it to the audio ISR under a critical section; drum and TONE layers run the
same code as before. RAM_D1 +856 B (91.8 %), flash +8.6 KB, `processAudioLayer` +1.9 KB (the
voice is inlined). No new compiler warnings.

## v1.10

**Play and generate melodies (NOTE page of a TONE layer)**

- **The 10 pads are a scale keyboard** for the layer: pad 1 is the root, pads 2–10 the next
  notes of the scale, so every pad is in key. **UP/DOWN** move the keyboard an octave (two
  octaves down, one up); the strip shows the range, e.g. `PADS C4-E5`.
- **Stopped: step entry.** A pad gives the selected beat its note and moves on to the next beat:
  tap in a bassline note by note.
- **Playing:** the pads play along. **With REC** they record beats with those notes (on the
  quantize grid, like drum hits); recording over an existing beat replaces its note. A hit
  during the precount lands on the first beat with its note.
- **Hold ADD: new melody.** A random line through the scale over the bank's beats: mostly
  steps, sometimes a leap, within an octave of the root, starting and ending on the root. Every
  hold gives a different one.
- **Tap ADD: variation.** About a quarter of the notes (at least one) move one or two scale
  steps; keep tapping to let the melody evolve.
- **CLEAR** undoes all of it, back to the notes the page opened with.
- The modifier keys still work on the pads (S + layer to change page or layer, MUTE, FILL…).
  On DRUM layers, and outside the NOTE page, the pads are unchanged.

Under the hood: the generator, the variation and the pad mapping are pure functions in
`Global/ToneScale.h` (deterministic xorshift32, seeded from the cycle counter on the device),
host-tested in `test_tone_scale.cpp`. The long press only sets a flag in the long-key ISR; the
main loop generates and draws. `layerSong_setBeat()` takes an optional note. RAM_D1 +16 B, flash
+2.9 KB. Audio path unchanged; no new compiler warnings.

Tested on a Drumboy Pro: pad keyboard and melody generator.

## v1.09

**Melody layers (TONE) — play your samples as notes**

- **New NOTE page in Layer Song.** **S + layer** cycles **edit → EUCLID → NOTE → edit**.
  Knobs: **1 MODE** (DRUM / TONE), **2 NOTE** (the selected beat's note, e.g. `D#4`),
  **5 ROOT** (C–B), **6 SCALE** (chromatic, major, minor, dorian, phrygian, lydian, mixolydian,
  harmonic minor, pentatonic major/minor, blues), **7 GLIDE** (0–100), **8 TRANSPOSE** (every
  note of the bank, in scale steps; the melody moves as a whole and stops when its highest or
  lowest note reaches the edge of the range, so the intervals are never lost).
- **DRUM** layers play exactly as before. A **TONE** layer plays each beat at its own note.
  Notes snap to the scale, so a wrong note is impossible.
- Notes are stored as steps of the scale. Changing ROOT or SCALE later keeps the melody in key
  instead of leaving notes outside it. Two octaves either side of the root.
- The sample is taken to be a **C** (shown as C4) at the layer's PITCH; use PITCH to tune it.
- The strip shows a small piano roll of the bank (time → right, pitch ↑), with the selected
  beat in cyan. **LEFT/RIGHT** select a beat; turning **NOTE** plays it (while stopped). The
  layer's pad plays the selected beat's note. **CLEAR** undoes the note edits made since the
  page opened.
- **GLIDE** slides each note from the previous pitch (5 ms to 0.5 s): from a quick 303-style
  slide to a slow swoop.
- Notes travel with their beats: MOVE, SHIFT ALL, EUCLID MERGE, quantize and song copy/paste
  keep them; an ADD tap gives the new beat the note of the beat before it.
- **MIDI out:** TONE layers send the beat's own note (the sample's pitch is MIDI 60 = C4) and
  release the previous note first, so external synths get a clean monophonic line. Drum layers
  send what they always sent.
- **Saved with the project** in a small `File_NNN.rwn` next to `File_NNN.rwf`. The `.rwf`
  format and size are unchanged; older firmware ignores the new file and plays the layer as a
  drum. Projects without notes get no `.rwn`. NEW FILE and CLEAR FILE reset it. Not part of
  drumkits.
- Limits: one voice per layer (a new note retriggers the sample with the usual short
  crossfade); as on any sampler, higher notes play the sample faster and therefore shorter.
  Pads outside the NOTE page and MIDI in play the root.

**Audio CPU meter**

- **IO menu, knob 5 CPU LOAD** (average over about 0.1 s) and **knob 6 CPU PEAK** (the busiest
  single audio block since start-up; turn the knob to reset it; red from 80 %). Above 100 % the
  audio interrupt misses its deadline and the output clicks. It measures the audio interrupt
  against the real time between two blocks, including other interrupts that delay it.

Under the hood: pitch, scales, note names and glide are pure functions in
`Global/ToneScale.h`, host-tested (`test_tone_scale.cpp`, 8200 checks). The note uses a padding
byte of `Beat` (guarded by `static_assert(sizeof(Beat) == 8)`), so 3200 notes cost no RAM;
RAM_D1 grows by 656 B (91.3 → 91.5 %), flash by 11.5 KB. Glide is applied once per audio block,
outside the per-sample loops (`processAudioLayer` +64 B); the meter adds two cycle-counter
reads per block (`processAudioBlock` +164 B). No new compiler warnings.

Tested on a Drumboy Pro: notes, GLIDE, TRANSPOSE (after the fix below, part of v1.09) and the CPU
meter; CPU PEAK about 42 % with all 10 layers playing (two TONE) and chorus, delay, reverb and both
filters on. Fixed during testing: TRANSPOSE clamped every note on its own, so turning it far
squashed the melody into one note; it now moves the melody as a whole and stops at the edge.
Saving and reloading notes: still to be confirmed.

## v1.08

- **EUCLID page:** the step strip now shows **CLEAR: UNDO** at the bottom right, so it is
  visible that the CLEAR key restores the beats the layer had when the page opened. (The
  device font has no `=`, hence the colon.)
- **Package name:** SD packages are now called `Drumboy_Pro_Fw_Moffe_MM_mm.bin`, so they can't be
  confused with official Randomwaves updates. The bootloader (factory or Moffe) accepts both;
  `make_fw_package.py` checks the name against the bootloader's search pattern and its 32-character
  long-file-name limit.
- **Repository prepared for public sharing:** clear "unofficial, use at your own risk" notices,
  credits and a `NOTICE` file for third-party licenses, a release workflow (tag → draft release
  with package, bootloader and SHA-256 checksums), issue templates and `CONTRIBUTING.md`. The
  Randomwaves user manual is no longer included (it is not MIT-licensed); it is linked instead.
- **Install guide:** the README has a step-by-step install guide (which file to download, where
  it goes on the card, what the screen shows, troubleshooting, roll back). Releases also include
  the factory package for rolling back.

## v1.07

**Song mode — chain the 5 song banks into a whole song**

- **Rhythm menu, bottom row:** **5 SONG** (OFF / LOOP / ONCE), **6 STEP** (which chain step
  you edit, shown as `step/length`), **7 PART** (song bank 1–5 for that step, or END),
  **8 REPEAT** (how many loops that step plays, 1–16).
- Up to 16 steps, e.g. intro ×2 → verse ×4 → fill ×1 → chorus ×2 … The chain ends at the first
  END (or after step 16).
- With SONG on, **PLAY from the top starts at step 1** and switches to its part at once; parts
  then change automatically at the end of each loop, using the same mechanism as the manual
  SONG BANK trigger. **STOP** pauses and PLAY resumes in place; **RESET** returns to step 1.
- **LOOP** starts the chain again after the last step; **ONCE** stops (and returns to the top)
  exactly at the end of the last loop of the last step.
- While the chain runs, SONG shows the mode and the playing step, e.g. `LOOP 3/6`.
- Turning SONG on during playback starts the chain at the next loop end; turning it off keeps
  the current bank playing. Manual SONG BANK switching still works.
- **Saved with the project** (.rwf) in bytes of the file that nothing else uses — file size and
  format are unchanged, older firmware ignores them, and files from older firmware load with
  song mode OFF. Drumkit files are not affected. NEW FILE resets the chain.
- All parts share the song length set by BAR × MEASURE; use REPEAT for longer sections.

Under the hood: chain logic (start, advance, LOOP/ONCE, encode/decode) is a pure function set in
`Global/SongChain.h`, host-tested (`test_song_chain.cpp`). The sequencer ISR calls
`song_onLoopEnd()` once per loop, just before the existing bank shift; it never draws. The
audio engine is unchanged; `interruptPlay` grew by one call (+32 B).

## v1.06

**Layer Song EUCLID page — generate Euclidean rhythms**

- **S + layer** opens Layer Song as before; pressing **S + the same layer again** switches to the
  **EUCLID** page (and back).
- Knobs: **1 STEPS** (1–32), **2 HITS** (0–STEPS), **5 ROTATE** (wraps), **6 GRID** (1:32–1:4),
  **7 LENGTH** (REPEAT over the song / ONCE), **8 MODE** (REPLACE the layer's beats / MERGE with
  them, keeping their fills).
- Every turn rewrites the layer live, so you hear it while the sequencer plays. The pattern is
  always rebuilt from the beats the layer had when the page opened, so nothing accumulates, and
  **CLEAR** puts those beats back.
- The fill-graph area shows the pattern as a step strip, titled `EUCLID E(hits,steps)`; the step
  being played is marked in cyan. `MAX 64 BEATS` appears if the bank's 64-beat limit cut it.
- STEPS × GRID that does not fill a bar gives polymeters (e.g. 7 steps of 1:16).
- The result is ordinary beats, saved with the project; fine-tune them on the edit page with
  MOVE and fills. The knob settings are not saved (they are a tool, not song data).
- On the EUCLID page, UP/DOWN and the ADD tap are inactive (they edit things the page
  regenerates); everything else in Layer Song works as before.

Under the hood: Bjorklund's algorithm, rotation, expansion to song positions and REPLACE/MERGE
are pure functions in `Global/EuclidPattern.h`, host-tested (1607 checks, including the
patterns from Toussaint's paper and maximal evenness for every steps/hits up to 32). Writes go
through the same `layerSong_rebuildBank` as MOVE/SHIFT ALL (sequencer tick masked). The page is
a flag on `LAYER_SONG_MENU`, not a new menu, so all existing Layer Song handling is unchanged.
Audio path and sequencer ISR unchanged.

## v1.05

**Sample preview in the Layer Instrument menu — hear a sample before you load it**

- When the **INST** or **SAMPLE** knob stops for 150 ms, the selected sample plays once. Turning
  again stops it and starts the next. The loaded sample and the layer are not touched until you
  press **ADD** as before.
- The selected layer's **pad** replays the preview while the selected sample differs from the
  loaded one (outside recording; otherwise the pad plays the layer as before).
- **PREVIEW** appears where **LOADING** does while it plays.
- **Metronome menu, knob 5 PREVIEW** (on/off) and **knob 6 PREV LEVEL** (0–100). Saved in the
  system preset; defaults ON / 70.
- The preview is dry (no pitch/EQ/effects of the layer), mono, and goes through master
  mute/volume/limiter. It streams from the SD card, so even long samples start at once and the
  menus stay responsive.

Under the hood: own 960 KB SDRAM buffer in a previously unused gap (the 15 sample sectors are
untouched); the SD file is opened per chunk so FatFs' two-file limit is never held; the WAV
conversion is now shared by the loader and the preview (`Global/SampleFormat.h`, host-tested).
`System.rwp` grows from 21 to 23 data bytes inside the existing 48-byte file; older firmware
still reads it, and files from older firmware load with the preview defaults.

## v1.04 — Moffe Edition

- **Boot screen:** pixel sunglasses slide down onto the logo's eyes, then **MOFFE** appears in
  large magenta letters, letter by letter, with **EDITION** fading in below. Drawn by the
  firmware on top of the SD-card logo, so no SD files change and any card works. Boot time is
  unchanged (the animation runs inside the existing pause after the logo).
- The logo moved up 35 px and the SD statistics line down 20 px to make room.
- The name, colour and timing are constants in the app's `Global.h` (`kEdition*`).
- New `Lcd::drawTextScaled()` for large text built from the device fonts.

## v1.03

**Layer Song menu — place beats where you want them**

- **MOVE (knob 7, bottom row, 3rd from left)** — moves the selected beat one grid step left or
  right. The step is the Rhythm menu *quantize* value (1:64 … 1:1). Beats can pass their
  neighbours, keep their fill, and stop at the start/end of the song. A beat that was recorded
  between grid lines snaps to the grid on the first move. The value shows the position as
  `bar.beat.sixteenth` (a trailing `+` means between sixteenths).
- **SHIFT ALL (knob 8, bottom right)** — moves every beat of the layer one grid step. Beats that
  leave the end come back in at the start, so the pattern is never lost; turn the other way to
  undo. Fills and off-grid timing are kept. The value shows the current step size.
- **ADD tap** — a short press of ADD inserts one beat in the middle of the gap after the selected
  beat (on the grid) and selects it, ready to place with MOVE. On an empty layer it puts a beat
  at the start. Holding ADD on an empty layer still runs the pattern generator, and
  ADD + LEFT/RIGHT still moves the selected beat (now with the MOVE behaviour).

**Fixes**

- ADD + LEFT/RIGHT no longer erases the fill of the moved beat and the beat before it, and no
  longer stops at the neighbouring beat.
- Clearing a layer from another menu (e.g. pasting a song) no longer silently switches the
  internal menu state to Layer Song.
- Beat sorting after quantize/clear skipped the last beat, which could leave a bank out of order.
- Global menu: REVERB DAMPING and PREDELAY showed each other's names.
- Unused knobs read past the end of the encoder function table.

## v1.02

Firmware update and SD-card robustness fixes, `Controller.cpp` split into subsystems, command-line
build + CI. See pull requests #1–#3.

## v1.01

Factory firmware from Randomwaves (`02 Software/Firmware/Drumboy_Pro_Fw_01_01.bin`).
