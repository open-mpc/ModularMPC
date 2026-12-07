# SYS-100M

A patchable modular synthesizer for Akai MPC OS standalone devices, modelled circuit by circuit from the 1980s Roland System 100M
service notes. A 24-slot rack, 21 module types, real patch cables on the touchscreen, Q-Links that follow whichever section you
tap, and MPC presets. (Named SYSM-100, then SYS-M100, until 2026-12-07. The module ids `sysm100.*` and the uid keep the old spelling, so saved patches still load.)

![The rack as it starts: MIDI-CV, the 110 voice and an envelope / LFO](docs/img/rack.jpg)

> **Private repository. Do not publish it, or a release, yet.** `../core/src/xpl_presets.h` and the preset files rest on Akai's preview
> SDK. The name is also close to Roland's "SYSTEM-100" and needs another look before any release. Not affiliated with or
> endorsed by Roland or Akai.

The pictures here are composed offline from the plugin's skin and its running state (`tools/screenshots.sh`). They match the
layout on the device, but they are not device screen captures.

**Contents:** [Status](#status) · [Install](#install) · [Quick start](#quick-start) · [The screen](#the-screen) ·
[Patching](#patching) · [Q-Links](#q-links) · [Settings and presets](#settings-and-presets) · [MIDI and polyphony](#midi-and-polyphony) ·
[Modules](#modules) · [Factory presets](#factory-presets) · [Accuracy](#accuracy-and-limits) · [Building](#building)

## Status

Version 0.1.0, in development.

- **Tried on an MPC Live III:** loading, drag and tap patching, the module picker, held buttons, Q-Link banks, the settings pages
  and cables.
- **Not yet confirmed on a device:** the newest single-width modules, the fix for a sound glitch when scrolling with cables shown,
  and many of the factory presets by ear.
- **Built but never run:** the 32-bit build (Force and other Gen1 hardware).

## Install

Needs an MPC OS version that loads plugins from `VST2 Plugins` folders. The preset files need the newer OS with MPC preset support.

1. Build (see [Building](#building)). The result is the folder `build/sd88me - VST - SYS-100M/`.
2. Copy that folder into `VST2 Plugins/` on one of the device's drives, or use the SDK's installer:
   `python3 $SDK/tools/mpc_remote.py <device> --drive <n> update "build/sd88me - VST - SYS-100M"`
3. A first install needs MPC restarted. After an update, removing the plugin from its track and adding it again is enough.

## Quick start

Load SYS-100M on a plugin track and play. The starting patch is one voice that needs no other setup:

| Slot | Module | Job |
| --- | --- | --- |
| 1 | MIDI-CV | your pads and keys as voltages |
| 2 | 110 | oscillator, filter and amplifier |
| 3 | 140 (single) | envelope and LFO |

Much of the wiring is built in, as on the real units. The keyboard already drives the oscillator pitch and filter tracking, the
oscillator feeds the filter, and the filter feeds the amplifier. Only two cables are needed: **ENV-1 OUT** to the filter's
**MOD IN 2** (which also opens the amplifier), and **VCA OUT HIGH** to **L** in the bottom row.

Tap the **VCF** heading, then turn Q-Link 1 (cutoff) and Q-Link 2 (resonance).

## The screen

![Cables as short tails](docs/img/tails.jpg)

**The rack** fills the upper part. It has 24 slots in a row; each module is between half a unit and four units wide, and an empty
slot shows the open case. The screen is four units wide, so cards can run off the right edge.

**The bottom row** stays put:

| Control | What it does |
| --- | --- |
| KEY BOARD BUS: CV, GATE, TRIG | OUT jacks carry the keyboard bus; a cable into an IN jack takes that line over |
| `<` `>` | scroll the rack by one module |
| Rack bar | a map of the 24 slots; tap a cell to jump there |
| LEVEL | the output level (a knob) |
| L / MONO, R | patch your sound here; with nothing in R, L plays on both sides |
| CABLES | draw every cable in full |

### Adding and changing modules

Tap the **top strip** of a card, or of an empty slot, to open the picker. Dual modules have **DUAL** and **SINGLE** buttons: the
single version is one half of the module and saves rack space. Changing a slot's module pulls out the cables on the old one.

![The module picker](docs/img/picker.jpg)

## Patching

- **Drag** from one jack to another to make a cable.
- **Tap** a jack, then a second jack. While a jack is selected, the far ends of its cables light up.
- **Move or remove** a cable: drag from a patched jack. That end comes loose; drop it on another jack, or on empty panel to remove
  the cable.
- **Reach off screen:** hold a plug at the left or right edge and the rack scrolls.
- Jacks accept stacked cables. Two outputs cannot be joined directly; if several outputs meet on one net, they average.

There are three ways to look at the cables. Plugs with short tails that point toward the other end are the default.

| CABLES | MAP |
| --- | --- |
| ![Every cable in full](docs/img/cables.jpg) | ![Panels dimmed behind the cables](docs/img/map.jpg) |

While cables are drawn in full, the knobs and sliders under them do not respond to touch, and a bar at the bottom says so. Tap bare
panel (not a jack) to go back to playing, or turn CABLES off. Each cable carries a number on both plugs, so its two ends can be
matched, also when one is off screen. A drag along bare panel turns the rack, a module at a time.

## Q-Links

Tap a section's **heading** (VCO, VCF, ENV-1 and so on) and the 16 Q-Links move to that module. Orange corners mark the section,
numbered badges show which control each Q-Link turns, and the Q-Links take the controls' names. The badges can be turned off on the SETTINGS tab.

| Bank | Badge colour | Usually holds |
| --- | --- | --- |
| A (1-4) | yellow | the main controls: pitch, range, wave; cutoff, resonance; attack, decay, sustain, release |
| B (5-8) | green | that section's modulation |
| C (9-12) | blue | a neighbouring section or the other half |
| D (13-16) | pink | the rest |

Modules differ, so follow the badges. Double-tapping a knob or slider opens MPC's large value overlay. Slot controls and the
output level can be automated.

## Settings and presets

![The SETTINGS tab](docs/img/settings.jpg)

| Setting | Choices |
| --- | --- |
| CABLES | draw every cable in full |
| MAP | CABLES with the panels dimmed behind them (both lock the controls) |
| PATCHING | BOTH, DRAG only, or TAP only |
| CLEAR | pull every cable out (in ModularMPC: Clear has Cables and Modules) |
| Q-LINKS: NUMBERS | show or hide the numbered badges on the controls (on to begin with; the orange corners and Q-Link names stay) |

**Presets** save the whole rack: modules, every control, cables and the Q-Link section.

- **Load:** tap a name, then LOAD. `< PAGE` and `PAGE >` page through eight at a time.
- **Save:** tap SAVE, type a name, tap SAVE again. Replacing an existing name asks for one more tap.
- **Delete:** tap a name, then DELETE twice.

![Naming a preset](docs/img/keyboard.jpg)

Files go to the MPC's own `Plugin Presets/Instruments/` folder for the plugin, the same place MPC's save icon uses. Your presets
also appear in MPC's PRESET picker under **User**, from the next time the plugin is loaded.

## MIDI and polyphony

| MIDI | Becomes |
| --- | --- |
| Notes | CV (1 V per octave), GATE, a TRIG pulse per new note, VEL |
| Pitch bend | added to CV by BEND RANGE (0-12 semitones), and the BEND jack |
| Mod wheel (CC 1) | the MOD jack |
| All notes off (CC 120, 123) | releases everything |

**MIDI-CV** is one voice with last-note priority. Its PORTAMENTO and TRANSPOSE (-2 to +2 octaves) sit on the card. The jacks framed
**KYBD BUS** are what every "KYBD" input in the case receives when nothing is plugged into it.

**CV EXP** adds CV and GATE for voices 2 to 4. In POLY each note takes a free voice; in MONO all four follow the last note. Each
extra voice needs its own oscillator, filter and envelope patched; the factory presets *Pad / Two Voices* and *Four Voices* show
how, and cost CPU accordingly.

## Modules

Sliders and knobs read 0 to 10 as on the originals. A boxed tag on a panel (KYBD, MANUAL, VCF, NOISE, LFO) names the signal an
input receives while nothing is plugged into it. The badges in these pictures show the Q-Link layout.

### MIDI-CV and CV EXP (half a unit each)

<img src="docs/img/module_midi-cv.jpg" height="330" alt="MIDI-CV"> <img src="docs/img/module_cv_exp.jpg" height="330" alt="CV EXP">

The keyboard interface, in the manner of the system's keyboard controllers. See [MIDI and polyphony](#midi-and-polyphony).

### 110: VCO, VCF, VCA (3 units)

![110](docs/img/module_110.jpg)

A complete voice. Wired inside: VCO OUT to VCF SIG IN 1, VCF to VCA SIG IN 1, keyboard CV to the VCO and VCF MOD IN 1, and the
VCF MOD IN 2 jack on to VCA MOD IN 1. Range 32' to 2'; triangle, saw or pulse with manual or external pulse width. The 24 dB
filter self-oscillates from about resonance 7, and loses bass as resonance rises, as the circuit does.

### 112: VCO (dual 3 units, single 1.5)

![112 dual](docs/img/module_112.jpg)

<img src="docs/img/module_112s.jpg" width="49%" alt="112 single">

The 110's oscillator with three modulation inputs, an external pulse width slider, SYNC OUT, and SYNC IN with WEAK or STRONG sync.
MOD IN 1 is wired to the keyboard.

### 121: VCF (dual 3 units, single 1.5)

![121 dual](docs/img/module_121.jpg)

<img src="docs/img/module_121s.jpg" width="49%" alt="121 single">

The same filter with three signal inputs, three modulation inputs, a fixed high-pass (off, 1, 2.2 or 4.7 kHz) and signal lamps
(green for signal, red near overload).

### 130: VCA (dual 3 units, single 1.5)

![130 dual](docs/img/module_130.jpg)

<img src="docs/img/module_130s.jpg" width="49%" alt="130 single">

Three signal and three modulation inputs, initial gain, linear or exponential response, HIGH and LOW outputs.

### 131: output mixer (2 units)

<img src="docs/img/module_131.jpg" width="49%" alt="131">

Four inputs with level and pan, master volume, L / R / MONO outputs, and a tuning oscillator (220, 440, 880 Hz). Its L and R also
go straight to the plugin's output.

### 132: mixer and voltage source (dual 2 units, single 1)

<img src="docs/img/module_132.jpg" width="49%" alt="132 dual"> <img src="docs/img/module_132s.jpg" width="24%" alt="132 single">

Four-input mixers for audio or control voltages, with inverted and non-inverted outputs. Inputs 3 and 4 are wired to +10 V and
-10 V, so unplugged their sliders act as offsets. The dual version also has variable +10 V and -10 V outputs.

### 140: envelopes and LFO (dual 3 units, single 2)

![140 dual](docs/img/module_140.jpg)

<img src="docs/img/module_140s.jpg" width="66%" alt="140 single">

ADSR envelopes with normal and inverted outputs, gated by the keyboard (GATE+TRIG or GATE) or by EXT GATE, with a held MANUAL GATE
button that works in any switch position. The LFO has sine, triangle, square, rising and falling waves, delay, key trigger, and a
frequency CV input. The single version has one envelope.

### 150: ring modulator, noise, sample and hold, LFO (3 units)

![150](docs/img/module_150.jpg)

White and pink noise, a ring modulator, a sample and hold with its own clock and lag, and a second LFO. Unplugged, the ring
modulator takes noise and the LFO, and the sample and hold's source is chosen by its switch.

### 165: portamento (dual 2 units, single 1)

<img src="docs/img/module_165.jpg" width="49%" alt="165 dual"> <img src="docs/img/module_165s.jpg" width="24%" alt="165 single">

Linear glides with two times: INITIAL, and MPX while the MPX IN gate is high. PORTAMENTO CV lengthens the glide. CV IN is wired to
the keyboard.

### 172: phaser, audio delay, gate delay (4 units)

![172](docs/img/module_172.jpg)

A six-stage phase shifter and a short bucket-brigade delay (0.5 to 7 ms), both swept by the module's LFO unless EXT CV is patched,
plus a gate delay with threshold, delay time and gate time.

### 173: signal gates and multiples (2 units)

<img src="docs/img/module_173.jpg" width="49%" alt="173">

Four gated signal switches (GATE or inverted GATE) and six columns of four linked jacks.

### 174: parametric equaliser (3 units)

![174](docs/img/module_174.jpg)

Four bands, each with level (±12 dB), bandwidth and frequency, with a bypass switch.

### 182: analog sequencer (4 units)

![182](docs/img/module_182.jpg)

Two channels of eight steps, in parallel or in series as sixteen, with single, step and repeat modes, tempo, gate time,
portamento, and trigger and tempo CV inputs. To play a voice with it, patch **CV 1** to the bottom row's **CV IN** and **GATE** to
**GATE IN**, then press START.

![A sequencer preset](docs/img/sequencer.jpg)

## Factory presets

33 presets, in MPC's PRESET picker:

| Folder | Presets |
| --- | --- |
| (top) | Init |
| Init | Dual VCO Dual ADSR, Triple VCO |
| FM | Bell, Bass, Reed, Three Operator Metal, Filter Growl |
| Experimental (play by themselves) | Random Walker, Drip Cave, Cross Talk, Stumbling Machine, Slow Weather |
| Bass | Round Bass, Squelch, Pulse Sub |
| Lead | Vibrato Square, Glide Saw, Sync Sweep |
| Keys | Pluck, Brass Pair, Hollow Organ |
| Pad | Two Voices, Four Voices, Phased Strings |
| FX | Wind, Ring Bells, Sample And Hold, Echo Pluck, Slow Glide 165 |
| Sequence (play by themselves) | Step Bass, Rising Line |
| Case | Empty Rack |

![An experimental self-playing patch](docs/img/experimental.jpg)

The FM patches use the modules' own exponential FM, so pitch shifts as the depth rises.

## Accuracy and limits

- The engine is built from the service notes' schematics and parts lists. **Nothing has been compared with a real unit.**
  [`docs/circuit.md`](docs/circuit.md) gives the source of each value and marks what is assumed or scaled to a published figure.
- The 110 filter solver agrees with an ngspice model to -40 dB or better (offline).
- Peak lamps and the headphone output of some modules are not modelled. The 172's delay has no clock noise.
- The 131, 132 and 182 panels were drawn without sharp reference photos.
- The rack runs at twice the host sample rate. Feedback loops close with one oversampled sample of delay.

CPU, from an engine benchmark on devices (one core, 48 kHz, before the plugin existed):

| Patch | MPC Live III (fast core) | MPC Live III (small core) | Force |
| --- | --- | --- | --- |
| one 110, resonance 3 | 4.5 % | 16 % | 17 % |
| 110 + 140, self-oscillating | 9.5 % | 28 % | 34 % |
| four voices (110 + 140) | 18 % | 66 % | 71 % |

## Building

Needs:

- Akai's MPC Plugin SDK (preview version, not included), at `~/mpc-plugin-builder-sdk-next` or `$SDK`
- g++, Python 3 with Pillow, and the SDK's own cross-build tools
- Docker with a Blender image tagged `analogspice-blender`, for the panel renders (not included)

```sh
./render.sh all 48     # Blender renders into build/skin/render (not in git; the full set takes a while)
./build.sh             # panel check, skin, plugin (native, arm32, arm64), factory presets
./build.sh test        # the same, plus engine tests and the plugin host test under ASan / UBSan
./tools/screenshots.sh # the pictures in docs/img
```

Without the renders, the skin falls back to flat artwork. `./build.sh` also rewrites `skins/`, `src/params.h` and `src/layout.h`.

| Path | Contents |
| --- | --- |
| `src/cm/` | the engine: one header per module and the circuit parts they share (`rack.h`, `module.h`, `midicv.h`, `output.h` forward to the core). No MPC dependency |
| `src/pack.h`, `src/CentumPlugin.cpp` | what makes the shared rack plugin SYS-100M: identity and first patch |
| `tools/cards.py` | every module's panel layout, in millimetres |
| `tools/pack.py` | names, descriptions and Q-Link layouts |
| `tools/factory_presets.h` | the factory bank |
| [`../core/`](../core/README.md) | shared with other series: rack, plugin (patching, scrolling, Q-Links, state, presets), skin builder and renders |

## Licence and credits

AGPL-3.0-only (see [`LICENSE`](../LICENSE)). Panel lettering uses Liberation Sans (SIL Open Font License, `../core/tools/fonts/`). Service
notes and photographs used as references are not part of this repository. Product names belong to their owners and are used only
to say what was modelled.
