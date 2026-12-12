# Drumboy Pro – Moffe Edition

[![Firmware CI](https://github.com/daupuck/Drumboy-Pro-Moffe-Edition/actions/workflows/firmware.yml/badge.svg)](https://github.com/daupuck/Drumboy-Pro-Moffe-Edition/actions/workflows/firmware.yml)
[![Latest release](https://img.shields.io/github/v/release/daupuck/Drumboy-Pro-Moffe-Edition?label=release)](https://github.com/daupuck/Drumboy-Pro-Moffe-Edition/releases/latest)
[![License: MIT](https://img.shields.io/badge/license-MIT-blue.svg)](LICENSE)

**Unofficial community firmware for the Randomwaves Drumboy Pro.** Same hardware, more groove —
and the boot screen now wears sunglasses. 😎

Built on the open-source [Randomwaves/Drumboy-Pro](https://github.com/Randomwaves/Drumboy-Pro)
project. Installs from the SD card in about five minutes, keeps all your projects, and can be
rolled back to the factory firmware the same way.

> [!IMPORTANT]
> This is **not an official Randomwaves release** and is **not affiliated with or endorsed by
> Randomwaves**. "Drumboy Pro" is Randomwaves' product name, used here only to say which device this
> firmware is for. Please report problems with this firmware in this repository's
> [Issues](../../issues), **not** to Randomwaves.

> [!WARNING]
> **Use at your own risk.** This firmware is provided "as is", without warranty of any kind (see
> [LICENSE](LICENSE)). Installing it is your own decision and responsibility. **Back up your whole
> SD card first** and keep the factory firmware for rolling back. Modifying the firmware may affect
> your warranty with Randomwaves.

## 📈 New in v2.11: live graphs, swing and new synth voices

- **Live graphs** of your sound in the middle of the screen: filter and EQ curves, delay repeats,
  compressor and drive curves, the reverb tail, LFO waves, mixer, rhythm, metronome and the SYNC
  clocks, redrawn as you turn a knob (from the official Randomwaves firmware V1.10).
- **DSP view and ABOUT:** in GLOBAL, hold ADD and press HOME for an overview of the whole sound
  engine (all ten LFOs and the signal chain, each with a little live graph), again for ABOUT.
- **SWING** (METRONOME menu, knobs 7 and 8): 50–75 % on a 1:4 … 1:32 grid; beats stay where you
  put them and only play later, so you can change it any time. **LOOP** (hold ADD, turn BAR)
  repeats the bars you are playing.
- **Three new synth voices:** **PLUCK** (a plucked string: banjo, harp, koto, nylon, steel),
  **RING** (ring modulation: bells, metal, robots) and **FOLD** (a wavefolder for west-coast
  leads and basses), with 9 new presets. Plus a **24 dB** setting for both master filters.
- **14 classic-synth presets**, a tribute to the legends: `MINI MOOSE` (Minimoog bass), `PROFIT 5`
  (Prophet-5), `JOOPITER` (Jupiter-8), `BLADE RUNS` (CS-80), `HARP 2600` (ARP 2600), `OBI-WAN X`
  (OB-X), `JUNE-O 106` (Juno-106), `MS. TWENTY` (MS-20), `DX7 UP` (DX7), `TB-3PO` (TB-303),
  `FAIRYLIGHT` (Fairlight CMI), `PUTNEY PAL` (EMS VCS 3), `BUCHLA-LA` (Buchla 100) and `PPG WAVEY` (PPG Wave).
- **18 deep bass presets** after classic bass synths, from `TAURUS MOO` and `SUB FATTY` to `SHY 101`
  and `HOOVER UP`. 120 synth presets in all.
- **Two new VISUALS:** **VOXEL CANYON** (a 90s voxel flight over endless mountains under an aurora
  and a ringed planet) and **HYPERSPACE** (a warp starfield streaking past a wireframe planet).

→ **[How to use it](MOFFE-EDITION.md#14-live-graphs-swing-and-new-voices-v211)**

## 🥁 New in v2.10: DRUM SYNTH

- **Ten synthesized drums** on any SYNTH layer: KICK, SNARE, TOM, CLAP, HAT, CYMBAL, RIM, COWBELL,
  CONGA and ZAP. Pick them with WAVE (after FM): the OSC page becomes the **DRUM** page (TUNE,
  DECAY, TONE, SNAP) and the MOD page the **SHAPE** page with each drum's own knobs (PUNCH, WIRES,
  METAL, HANDS, BEND...).
- **Alive and playable:** VARIANCE makes every hit a little different, CHOKE lets a closed hat cut
  the open hat, ACCENT makes ghost notes softer and darker, and the NOTE page plays tom and conga
  melodies. Filter, DRIVE and the layer LFO work on drums too. The page draws the actual hit.
- **22 drum presets** (TSST, TSSSSHH, DOOF DOOF, MORE BELL...), random drums (hold ADD) and
  variations (tap ADD). Saved in projects, drumkits and USER slots.

→ **[How to use it](MOFFE-EDITION.md#13-drum-synth--synthesized-drums-v210)**

## 🧯 New in v2.09: no more random freezes

- Fixes the bugs behind the device sometimes **freezing** (pads and buttons dead, or the whole
  screen stuck): the button and codec bus now recovers properly, and nothing waits forever any
  more. Most of these bugs were in the factory firmware too.
- If it still **crashes or hangs**, it restarts by itself and tells you at start-up
  (*RESTARTED AFTER A CRASH* plus a code). With AUTOSAVE on you can resume your session.
  Please report the code in [Issues](../../issues).

→ **[What changed](MOFFE-EDITION.md#whats-new-in-v209--no-more-random-freezes)**

## 🎹 New in v2.08: MIDI keyboard and arpeggiator

- **Play the synth from a MIDI keyboard:** on the NOTE page (or a SYNTH layer's sound pages) a
  connected keyboard plays the layer – snapped to its scale, with velocity, held as long as you
  hold the key, recorded with REC.
- **ARP page** (Layer Song, after NOTE): every note becomes an arpeggio – UP, DOWN, UP/DOWN or
  RANDOM, 1/8 to 1/32 with triplets, 1–3 octaves, triad / 7th / power / sus4 / octave, GATE.
  Works from the song, the pads and the keyboard; harmony layers follow every arp note.
- MIDI in now understands running status and velocity-0 note offs, as most keyboards send them.

→ **[How to use it](MOFFE-EDITION.md#12-midi-keyboard-and-arpeggiator-v208)**

## 📼 New in v2.06 + v2.07: a new light show

- **20 VISUALS**, many brand new: **CLASSIC** (the late-90s media-player look with spectrum bars, peak dots,
  scope and marquee), **MOUTH** (the teeth are level meters!), **EYEBALLS**, **SPEAKER**, **DEMO SCENE**
  (copper bars, sine scroller), **SUNSET DRIVE** (80s neon sunset), **SUPERSCOPE**, **STEP GRID**, and in v2.07 **GEISS** (feedback plasma), **MILK TUNNEL**, **ROBOT DJ**,
  **DISCO CROWD**, **PIANO ROLL** and **KEY WHEEL** (circle of fifths following your song).
- **AUTO** (ADD): a new style every 16 bars, on the bar. **INFO** (CLEAR): project, tempo and bar on screen.
- New colour themes **WINAMP** and **C64**.

→ **[All styles](MOFFE-EDITION.md#8-visuals--full-screen-music-visuals-v200-all-new-line-up-in-v206)**

## 🔔 New in v2.05: FM and synth drums

- **FM voice:** set WAVE to **FM** for DX-style e-pianos, glassy bells, gongs, rubbery basses and
  metallic hits. A new **MOD** synth page has FM RATIO, FM AMOUNT and FM DECAY.
- **PITCH ENV:** every note can start higher and drop to its pitch – 808 kicks, toms, zaps.
- **FILTER ATTACK:** the filter can swell open slowly – wahs and blooming pads.
- **13 new presets** (79 in all): `808 BOOM`, `DX PIANO`, `BELL TOWER`, `GONG SHOW`, `FM BRUISER`, `ZAP ATTACK`…

→ **[How it works](MOFFE-EDITION.md#7-synth-layers--a-built-in-synth-voice-v200)**

## 🎶 New in v2.04: harmony layers

- A melody layer can **FOLLOW** another and play every note it plays a 3rd, 4th, 5th, 6th or
  octave higher or lower – **always in key**. A pad a 3rd over your bassline, or two layers on a
  3rd and a 5th for full chords. Edit the melody and the harmony follows. NOTE page, knob 4.

→ **[How it works](MOFFE-EDITION.md#harmony-layers-v204)**

## 🎼 New in v2.03: song transpose

- Each step of the **song chain** can move all melody layers up or down **their scale**: hold ADD
  and turn knob 7 in the Rhythm menu. One bassline becomes verse, chorus and bridge – I–IV–V
  from a single pattern, always in key. Drums stay where they are.

→ **[How it works](MOFFE-EDITION.md#5-song-mode--arrange-parts-into-a-song-v107)**

## 🏷️ New in v2.02: names for your projects and drumkits

- LOAD, SAVE and CLEAR show your projects and drumkits **by name** (`NEON YAK`, `DJ BLOOP`)
  instead of FILE_007.
- Every new project and drumkit gets a **random synth-flavoured name**; turn knob 8 for another.
- Or type your own with knobs 6 and 7: up to 10 letters, digits and `! - + . ? #`.

→ **[How it works](MOFFE-EDITION.md#11-names-for-projects-and-drumkits-v202)**

## 🛟 New in v2.01: never lose a session

- **AUTOSAVE:** the Drumboy saves your session by itself when you've changed something and then
  leave it alone for a moment (10 s stopped, 30 s playing, never while recording). On by default,
  File menu knob 5.
- **Resume:** after a power cut, a freeze or just switching off, the next power-on asks
  **RESUME LAST SESSION?** – ADD = yes, CLEAR = no.
- **Crash-safe saving:** every save writes a complete new copy before it replaces the old one, so
  a power cut mid-save can't wreck your project any more.

→ **[How it works](MOFFE-EDITION.md#10-autosave-and-resume-v201)**

## ✨ New in v2.00: a synth, a light show and a new look

The biggest Moffe Edition update yet, big enough for a new major version. Highlights:

- 🎛️ **A real synthesizer on any layer.** Saw, square, triangle, sine or your own single-cycle
  WAVs, with detune, sub oscillator, noise, a resonant filter in four flavours, DRIVE, an ADSR
  envelope, a tempo-synced LFO, 303-style slides and glide.
- 🎁 **66 presets with names that make you smile**, `ACID TRIP` to `ZOMBIE` (try `WUBZILLA`,
  `COWBELL!` and `DING DONG`), plus 16 slots for your own. Your synth layers show their sound by
  name in the track list.
- 🎲 **Endless new sounds:** hold ADD for a random sound that still makes musical sense, tap it for
  a variation, tap CLEAR to undo.
- 🎹 **Play it like a keyboard:** the pads play the synth in your scale, PAD HOLD keeps a note
  sounding while you hold the pad, and recorded notes keep their length.
- 🌈 **VISUALS:** 13 full-screen visuals that dance to your music. Fireworks for every hit, a Game of
  Life seeded by your drums, digital rain, a kaleidoscope, a disco floor, "Unknown Pleasures" ridges,
  spectrum, oscilloscope, VU needles and more. Press **HOME** on the home screen.
- 🏆 **The Moffe Edition look:** a gold-and-orange "Gold Rush" style throughout, and a boot
  screen with a golden MOFFE. Works with any SD card.

→ **[What's new, explained](MOFFE-EDITION.md#whats-new-in-v200--the-big-one)** ·
**[Full user guide](MOFFE-EDITION.md)** · **[Changelog](CHANGELOG.md)**

> [!NOTE]
> Everything in v2.00 is built, unit-tested and verified by CI. The synth basics have been played on
> a device by the maintainer; presets, random sounds, the AMP and LFO pages, PAD HOLD, VISUALS and
> the new look have not yet. Please report anything odd in [Issues](../../issues).

## Everything you get

| | Feature | In one sentence |
|---|---|---|
| 🎛️ | [**SYNTH layers**](MOFFE-EDITION.md#7-synth-layers--a-built-in-synth-voice-v200) | A built-in synth on any layer – subtractive or **FM** – with 120 presets, random sounds, envelopes, pitch envelope, LFO, filter types and PAD HOLD. Acid basslines without a single sample. |
| 🌈 | [**VISUALS**](MOFFE-EDITION.md#8-visuals--full-screen-music-visuals-v200-all-new-line-up-in-v206) | 20 full-screen music visuals (retro media-player, feedback plasma, demo scene, cartoon mouth and eyes, robot DJ …) in 9 colour themes, with AUTO; keep playing while they run. |
| 🎶 | [**Harmony layers**](MOFFE-EDITION.md#harmony-layers-v204) | One layer follows another a 3rd or 5th above – instant chords, always in key. |
| 🔁 | [**Arpeggiator and MIDI keyboard**](MOFFE-EDITION.md#12-midi-keyboard-and-arpeggiator-v208) | Turn every note into a running arpeggio in key, and play the synth from a MIDI keyboard with velocity. |
| 🎹 | [**Melody layers**](MOFFE-EDITION.md#6-melody-layers--note-page-in-layer-song-v109) | Turn any layer into an instrument: give each beat a note in a key and scale, add glide and slides, play the pads as a keyboard, or hold ADD and let it write a melody. Your kick just became an 808 bassline. |
| 🥁 | [**Euclidean rhythms**](MOFFE-EDITION.md#4-euclidean-rhythms--euclid-page-in-layer-song-v106) | Pick steps and hits, turn a knob, hear the pattern change live. |
| 🎼 | [**Song mode**](MOFFE-EDITION.md#5-song-mode--arrange-parts-into-a-song-v107) | Chain the 5 song banks into intro → verse → chorus, with repeats, looped or played once – and transpose each step along the scale. |
| 🎯 | [**Precise beat placement**](MOFFE-EDITION.md#1-place-beats-precisely--layer-song-menu-v103) | Move a single beat, shift a whole layer, or add one beat exactly where you want it. |
| 🎧 | [**Sample preview**](MOFFE-EDITION.md#3-sample-preview--layer-instrument-menu-v105) | Hear a sample *before* you load it. Your ears will thank you. |
| 📊 | [**CPU meter**](MOFFE-EDITION.md#audio-cpu-meter-v109) | See how busy the audio engine is (IO menu), so you know how much room is left. |
| 🏷️ | [**Names**](MOFFE-EDITION.md#11-names-for-projects-and-drumkits-v202) | Projects and drumkits by name – your own, or a random one like `TURBO DUCK`. |
| 🛟 | [**AUTOSAVE and resume**](MOFFE-EDITION.md#10-autosave-and-resume-v201) | Your session saves itself and comes back after a power cut or freeze; every save is crash-safe. |
| 🧰 | [**Fixes**](MOFFE-EDITION.md#improvements-and-fixes) | A full card or a failed save no longer leaves half-written files, plus a stack of bug fixes. |
| 🏆 | [**The look and the boot screen**](MOFFE-EDITION.md#9-the-moffe-edition-look-v200) | Gold and orange, sunglasses with a golden rim. Purely cosmetic. Deeply important. |

## Version history

Always install the newest version: it contains everything below. The full technical history is in
the **[CHANGELOG](CHANGELOG.md)**, and each published version has its firmware file on the
**[Releases](https://github.com/daupuck/Drumboy-Pro-Moffe-Edition/releases)** page.

| Version | Highlights |
|---|---|
| **v2.11** (latest) | Live graphs in the menus · GLOBAL DSP view and ABOUT · SYNC panel · SWING · LOOP · PLUCK, RING and FOLD voices (9 presets) · 14 classic-synth and 18 deep bass presets · 24 dB filter slope · 66 KB smaller firmware |
| v2.10 | DRUM SYNTH: ten synthesized drums on SYNTH layers (DRUM + SHAPE pages, VARIANCE, CHOKE, ACCENT), 22 drum presets, random drums |
| v2.09 | Freeze fixes: button/codec bus recovery, no endless waits, crashes and hangs restart the device and say so |
| v2.08 | MIDI keyboard plays the melody layers (in key, velocity, held, recorded) · ARP page: arpeggiator · better MIDI in |
| v2.07 | VISUALS batch 2: GEISS, MILK TUNNEL, ROBOT DJ, DISCO CROWD, PIANO ROLL, KEY WHEEL (20 styles) |
| v2.06 | 16 VISUALS incl. CLASSIC, MOUTH, EYEBALLS, SPEAKER, DEMO SCENE, SUNSET DRIVE, SUPERSCOPE, STEP GRID · AUTO + INFO · WINAMP and C64 themes |
| v2.05 | FM voice and MOD page (FM ratio / amount / decay, pitch envelope, filter attack) · 13 new presets (79) |
| v2.04 | Harmony layers: FOLLOW another layer at a 3rd, 4th, 5th, 6th or octave, always in key |
| v2.03 | Song mode TRANSPOSE per chain step: melody layers move along their scale |
| v2.02 | Names for projects and drumkits: shown in LOAD / SAVE / CLEAR, your own or random |
| v2.01 | AUTOSAVE and RESUME LAST SESSION? at power-on · crash-safe saving for projects and drumkits · File menu starts at your project's slot |
| v2.00 | SYNTH layers with 66 presets, random sounds, envelope, LFO, filter types and PAD HOLD · 13 VISUALS · the gold-and-orange Moffe Edition look and boot screen · NOTE page and file improvements (developed as test builds v1.11–v1.14) |
| v1.10 | The pads as a scale keyboard: step entry and live recording; melody generator and variations |
| v1.09 | Melody layers (TONE) on the NOTE page; audio CPU meter |
| v1.08 | EUCLID page shows the CLEAR: UNDO hint |
| v1.07 | Song mode: chain the 5 song banks into a song |
| v1.06 | EUCLID page: Euclidean rhythms |
| v1.05 | Sample preview in the Layer Instrument menu |
| v1.04 | Moffe Edition boot screen 😎 |
| v1.03 | Layer Song: MOVE, SHIFT ALL and single-beat ADD |
| v1.02 | Safer firmware updates, more reliable SD saving, bug fixes |
| v1.01 | Factory firmware from Randomwaves (for rolling back) |

## Install

### What you need

- A Drumboy Pro (factory firmware v1.01 or any Moffe Edition version).
- Its microSD card and a computer that can read it.
- About five minutes. No ST-Link, no soldering, no programming.

### Step 1 — Back up your SD card

Power off the Drumboy Pro, take out the microSD card, put it in your computer and copy **the whole
card** to a folder on your computer. Your projects (`System/File`), drumkits (`System/Drumkit`)
and settings (`System/Preset`) live there. Updating does not touch them, but a backup costs
a minute, and future you will be very grateful in the unlikely event it's needed.

### Step 2 — Download the right file

1. Open **[Releases → latest](https://github.com/daupuck/Drumboy-Pro-Moffe-Edition/releases/latest)**.
2. Scroll down to **Assets** and click **`Drumboy_Pro_Fw_Moffe_02_08.bin`** (the numbers are the
   version: `02_08` = v2.08).

What the files in Assets are:

| File | Who needs it |
|---|---|
| `Drumboy_Pro_Fw_Moffe_XX_YY.bin` | **Everyone.** This is the firmware update. |
| `Drumboy_Pro_Fw_01_01.bin` | Only if you want to go back to the factory firmware. |
| `*.sha256` | Optional, to check that the download is intact (see below). |
| `Drumboy-Pro-Moffe-Bootloader-vX.YY.bin` | **Not needed, and not for the SD card.** Advanced users with an ST-Link only. |
| Source code (zip / tar.gz) | Added automatically by GitHub. Not needed to install. |

<details>
<summary>Optional: check the download</summary>

Open the matching `.sha256` file in a text editor and compare its long number with the output of:

- **Windows:** `certutil -hashfile Drumboy_Pro_Fw_Moffe_02_08.bin SHA256`
- **macOS:** `shasum -a 256 Drumboy_Pro_Fw_Moffe_02_08.bin`
- **Linux:** `sha256sum -c Drumboy_Pro_Fw_Moffe_02_08.bin.sha256`

If they differ, download it again. The bootloader also checks a CRC before it writes anything, so
a damaged file is refused rather than installed.
</details>

### Step 3 — Copy it to the card

Copy the file to the **root** of the card: the top level, next to the `Sample` and `System`
folders, **not** inside them.

```
SD card
├── Drumboy_Pro_Fw_Moffe_02_08.bin   ← here
├── Sample/
└── System/
```

- **Keep the exact file name.** The bootloader only looks for names that start with
  `Drumboy_Pro_Fw` and are at most 32 characters long. It is very literal-minded. If your
  browser saved it as `Drumboy_Pro_Fw_Moffe_02_08 (1).bin`, rename it back.
- **Make it the only `Drumboy_Pro_Fw…bin` file in the root.** The bootloader installs the first
  one it finds.
- Don't change anything else on the card. Eject the card safely before you pull it out.

### Step 4 — Power on

Put the card back in the Drumboy Pro and switch it on. You should see:

1. **UPDATING FIRMWARE** with the version (e.g. **V2.08**) and a line that fills up.
2. **FIRMWARE UPDATED** for a few seconds.
3. The normal start-up, now with **sunglasses and a golden MOFFE EDITION** on the logo. If you see
   the sunglasses, it worked. The sunglasses don't lie.

The bootloader then moves the package to `System/Firmware/` on the card, so the next start-ups are
normal and quick. That's it, go make some noise.

### If something goes wrong

| What you see | What it means | What to do |
|---|---|---|
| Normal start-up, no update screen, no sunglasses | The bootloader didn't find the file. | Check step 3: in the root, exact name, nothing in front of it. |
| **FIRMWARE ERROR** + **FORMAT-CHECK**, **SIZE-CHECK** or **CRC-CHECK** | The file is damaged, incomplete or not a firmware package (for example the bootloader file). Nothing was written, and your old firmware still runs. | Download the package again and repeat steps 3–4. |
| **FIRMWARE ERROR** + **VERIFY-CHECK** or **FLASH-CHECK**, or the screen stays dark after a failed update | Writing to the chip failed. | Copy the package to the root again and switch on. The bootloader always starts first and simply tries again. |

> [!NOTE]
> The factory bootloader **deletes** a package from the card when an update fails. If the file is
> gone after an error, that's why: copy it again.

Still stuck? Open an [issue](../../issues) with the firmware version and what the screen showed.

### Roll back to the factory firmware

Download **`Drumboy_Pro_Fw_01_01.bin`** from the release Assets (it is also in
[`02 Software/Firmware/`](<02 Software/Firmware>)) and install it exactly like steps 3–4, with the
Moffe package removed from the root. Your projects keep working; the factory firmware simply
ignores the new song-mode and preview settings, and plays SYNTH and TONE layers as normal drum
layers (the extra `.rwn` file next to a project is left alone). No hard feelings.

## Where to find things

| You want… | Go to |
|---|---|
| The firmware | [Releases → latest](https://github.com/daupuck/Drumboy-Pro-Moffe-Edition/releases/latest) → Assets |
| How to use the new features | [MOFFE-EDITION.md](MOFFE-EDITION.md) |
| What changed in each version | [CHANGELOG.md](CHANGELOG.md) |
| The original user manual | [randomwaves.io](https://www.randomwaves.io) (Randomwaves; describes the factory firmware) |
| Hardware details, schematics, memory map | [Developer Wiki](https://www.randomwaves.io/drumboy-pro/drumboy-pro-wiki.html) (Randomwaves) |
| To report a bug or suggest a feature | [Issues](../../issues) |
| To build it yourself or contribute | [DEVELOPMENT.md](<02 Software/DEVELOPMENT.md>) · [CONTRIBUTING.md](CONTRIBUTING.md) |

---

## About the Drumboy Pro

*This section describes the Drumboy Pro hardware and firmware as published by Randomwaves.*

**An open-source hardware groovebox** — sequencer, sampler, and DSP effects engine built around an STM32H723 (Cortex-M7 @ 550 MHz), with a 540×960 touch-free color display, 42 keys, 8 rotary encoders, and full MIDI/Sync I/O.

This repository holds the complete hardware design (KiCad) and firmware (STM32CubeIDE / C++) for Drumboy Pro, released by [Randomwaves](https://randomwaves.io) as an open hardware/software project, together with the Moffe Edition firmware changes.

![Drumboy Pro](<01 Hardware/Drawing/Drumboy Pro.png>)

---

## Overview

The MCU sits at the center of six subsystems: an NT35510 display driven over a 16-bit parallel GPIO bus, 16 MB of external SDRAM for sample streaming, an SGTL5000 audio codec over I2S/I2C, a microSD card for storage, a control surface fanned out over six MCP23017 I/O expanders, and external connectivity (MIDI, Sync, USB-C power).

| | |
|---|---|
| **MCU** | STM32H723ZGT6 — Cortex-M7 @ 550 MHz (VOS0), LQFP-144 |
| **Display** | NT35510, 540×960, 16-bit parallel |
| **SDRAM** | 16 MB (IS42S16800J-7TL-TR), FMC bus |
| **Audio codec** | SGTL5000 — I2S3 audio / I2C3 control |
| **Storage** | microSD (TF-01A), SDMMC2, FAT filesystem |
| **Control surface** | 42 keys, 42 LEDs, 8 rotary encoders — 6× MCP23017 over I2C |
| **Connectivity** | MIDI In/Out, Sync In/Out, USB-C power |
| **Flash** | 1024 KB, split between bootloader and application |

## Features

- **10 sample layers**, each independently modulated by a 10-slot LFO matrix (sample-and-hold at note-trigger time)
- **Per-layer routing** into a shared DSP chain: parametric EQ → 2× multimode filter → 2× send effect → stereo reverb
- **9 effect types** per send slot: Delay, Chorus, Flanger, Phaser, Compressor, Expander, Overdrive, Distortion, Bitcrusher
- **Freeverb/Schroeder-Moorer style reverb** with pre-delay and stereo surround derivation
- **Sequencer** with 5 song banks per layer, 64 beats per bank, and algorithmic complex-fill generation (timing alignment × level curve templates)
- **MIDI In/Out** (opto-isolated input) and **Sync In/Out** for external clock/gate sync
- **SD-card firmware updates** via a dedicated bootloader with CRC-32 verified staged writes
- Fully open hardware (KiCad) and firmware (C/C++ against the STM32 HAL) — no CMSIS-DSP or external DSP library, all hand-rolled biquad/delay-line DSP on the Cortex-M7 FPU

## Repository structure

```
01 Hardware/
  Main/       KiCad project — main board (Drumboy_Main)
  Top/        KiCad project — top/control-surface board (Drumboy_Top)
  Drawing/    Mechanical drawings, enclosure models, graphics, fonts

02 Software/
  Drumboy-Pro-Boot-H723/   Bootloader — STM32CubeIDE project
  Drumboy-Pro-App-H723/    Application firmware — STM32CubeIDE project
  Firmware/                 Prebuilt firmware binaries + SD-package tools (make_fw_package.py)
  Sd Card/                  Reference SD card contents (samples, presets, drumkits, system data)
  Tests/                    Host unit tests (run in CI)
  DEVELOPMENT.md            Build, test and SD-card update workflow

MOFFE-EDITION.md, CHANGELOG.md              What the Moffe Edition adds, version history
CONTRIBUTING.md, NOTICE                     How to contribute; third-party licenses

CMakeLists.txt, CMakePresets.json, cmake/   Command-line build (same settings as the IDE)
.github/workflows/firmware.yml              CI: builds and verifies every push and pull request
.github/workflows/release.yml               Builds and publishes a release for every version tag
```

### Firmware projects

Firmware is split into two independently-built projects that share one flash device — a bad application build can never brick the update path. Both live in this repository, as in the upstream [Randomwaves/Drumboy-Pro](https://github.com/Randomwaves/Drumboy-Pro):

| Project | Responsibility |
|---|---|
| `02 Software/Drumboy-Pro-Boot-H723` | Checks the SD card for a firmware package, validates and programs it, then jumps to the application (only if the application image is valid) |
| `02 Software/Drumboy-Pro-App-H723` | The sequencer, DSP engine, UI, and all runtime behavior. The `Controller` class is split by subsystem across `Core/Library/Controller/Controller*.cpp`; the real-time audio path is in `ControllerAudio.cpp` |

## Hardware

Designed in **KiCad 7**. Open `01 Hardware/Main/Drumboy_Main.kicad_pro` for the main board, or `01 Hardware/Top/Drumboy_Top.kicad_pro` for the control-surface board. All third-party symbols, footprints, and 3D models are vendored under each project's `Library/` folder.

Mechanical design (enclosure and 3D model) lives in `01 Hardware/Drawing/` as **Rhinoceros 8** files — `Drumboy Pro 2D.3dm` and `Drumboy Pro 3D.zip` (zipped to keep it under GitHub's file size limit; unzip to get the `.3dm`).

A full BOM is generated from KiCad at `01 Hardware/Main/Production/bom.csv`. See the [wiki](https://www.randomwaves.io/drumboy-pro/drumboy-pro-wiki.html) for the annotated schematic walkthrough, clock tree, power-domain isolation scheme, and key component reference.

## Firmware

Built with **STM32CubeIDE**, written in C/C++ against the STM32 HAL.

- Bootloader owns flash sector 0 (`0x08000000`–`0x0801FFFF`)
- Application owns sectors 1–7 (`0x08020000`–`0x080FFFFF`), with the vector table relocated at startup

To flash over SWD, wire an ST-Link V2 to the board's `SWDIO` (PA13), `SWCLK` (PA14), and `GND` pins, then build and flash from STM32CubeIDE. See the wiki's [Build, Flash & Debug](https://www.randomwaves.io/drumboy-pro/drumboy-pro-wiki.html) section for details.

### Building from the command line

The same sources build without the IDE (this is what CI runs):

```sh
# needs Arm GNU Toolchain 13.3.rel1, CMake >= 3.22, Ninja, Python 3
export ARM_TOOLCHAIN_DIR=/path/to/arm-gnu-toolchain-13.3.rel1   # or put arm-none-eabi-gcc on PATH
cmake --preset firmware
cmake --build --preset firmware
```

This produces `build/Drumboy-Pro-Boot-H723.bin`, `build/Drumboy-Pro-App-H723.bin` and the SD-card update package `build/firmware/Drumboy_Pro_Fw_Moffe_MM_mm.bin` (version taken from `kVersionMajor`/`kVersionMinor` in the app's `Global.h`; the `Moffe` in the name keeps it apart from official Randomwaves packages).

See **[02 Software/DEVELOPMENT.md](<02 Software/DEVELOPMENT.md>)** for the full workflow: making changes safely, testing a build from the SD card, and rolling back. Contributions are welcome — see [CONTRIBUTING.md](CONTRIBUTING.md).

## License and credits

- Released under the [MIT License](LICENSE). The original Drumboy Pro hardware and firmware are
  © Randomwaves; the Moffe Edition changes are © daupuck. Both are covered by the same MIT license.
- Third-party components (STM32 HAL, CMSIS, FatFs, KiCad libraries) keep their own licenses — see
  [NOTICE](NOTICE).
- Sample library, fonts, drawings and the factory firmware binaries are as published by Randomwaves in
  [Randomwaves/Drumboy-Pro](https://github.com/Randomwaves/Drumboy-Pro).
- Thanks to Randomwaves for designing the Drumboy Pro and releasing it as open hardware and software.

## Community and support

- **Moffe Edition** (this firmware): use this repository's [Issues](../../issues).
- **Original Drumboy Pro** (hardware, factory firmware): Randomwaves —
  🌐 [randomwaves.io](https://www.randomwaves.io) · 💬 [Discord](https://discord.gg/5atevNH6UU).
  Please don't contact Randomwaves about problems with this modified firmware; they didn't make it,
  and it isn't fair to make them fix it.
