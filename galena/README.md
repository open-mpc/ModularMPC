# GALENA-900

A modular synthesizer on the ModularMPC rack ([`../core`](../core/README.md)), modelled on the voltage-controlled modules of a 1970s
studio modular system: an oscillator, a four-stage transistor-ladder filter with regeneration, an amplifier, an envelope generator,
mixer, noise, a fixed filter bank and attenuators. **State: engine built and tested offline; the plugin builds (arm32 and arm64) and
passes its host test; not on a device; the 3D card art waits for the core's Blender studio route.** Private, like the rest of the
repository. Not affiliated with or endorsed by the maker of the originals; module numbers are used only to say what is modelled.

| Module | Width | What |
| --- | --- | --- |
| 921 | 1 unit | oscillator: sine, triangle, saw, pulse; two 1 V/oct inputs, RANGE, FREQUENCY, width, sync |
| 904A | 1 unit | 24 dB low-pass ladder: range, fixed control voltage, three control inputs, regeneration (rings from about 8) |
| 904B | 1 unit | the same as a high-pass |
| 902 | 1 unit | amplifier: two signals, three control inputs, linear or exponential |
| 911 | 1 unit | envelope: attack, decay, sustain, release (2 ms .. 10 s) |
| 984 | 1 unit | four-channel mixer with an inverted output |
| 903A | 1/2 unit | white and pink noise |
| 907 | 2 units | fixed filter bank: low-pass, eight bands (250 Hz .. 2.8 kHz), high-pass |
| 995 | 1/2 unit | three attenuators |
| MIDI-CV | 1/2 unit | the MPC's MIDI as CV, GATE, TRIG, VEL, MOD, BEND |

Nothing is wired inside the modules: patch it (the first patch and the 10 factory presets show how). What is modelled, from which
page of the Technical Service Manual, and what is only assumed: [`docs/circuit.md`](docs/circuit.md). Recommendation, name, look and
what comes next: [`docs/DESIGN.md`](docs/DESIGN.md).

## Building
    ./build.sh test     # engine tests, panel check, skin, plugin (needs the SDK and zig), engine and host tests (ASan)
    ./render.sh         # Blender: the bottom row, empty case, cards and their parts (Docker); then ./build.sh again

The plugin is in `build/sd88me - VST - GALENA-900/`. Licence: AGPL-3.0 ([`../LICENSE`](../LICENSE)). The manuals used as references are
not in the repository (`docs/ref/` is ignored).
