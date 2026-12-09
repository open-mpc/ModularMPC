# SYS-55

SYS-55 is the self-contained plugin of the **900 Series**: the series is the modules (Moog's 900 series), and the System 55 was Moog's full
cabinet of them, preconfigured. In ModularMPC the same modules are the **900 Series** pack.

A modular synthesizer on the ModularMPC rack ([`../core`](../core/README.md)), modelled on the voltage-controlled modules of a 1970s
studio modular system: oscillators, transistor-ladder filters, amplifiers, envelopes, a sequencer and its helpers, filter banks, noise
and a spring reverb. **State: 17 module types; engine and plugin tested offline (engine tests, host test under ASan, 12 factory
presets); cards rendered in Blender; also in ModularMPC; not on a device.** Not affiliated
with or endorsed by the maker of the originals; module numbers are used only to say what is modelled.

| Module | Width | What |
| --- | --- | --- |
| 921 | 1 unit | oscillator: sine, triangle, saw, pulse; two 1 V/oct inputs, RANGE (LO, 32' .. 1'), FREQUENCY, width, sync |
| 904A | 1 unit | 24 dB low-pass ladder: three ranges, fixed control voltage, three control inputs, regeneration (sings from 7.5) |
| 904B | 1 unit | 24 dB high-pass, LOW and HIGH ranges |
| 902 | 1 unit | amplifier: differential inputs and outputs, three control inputs, linear or exponential; gain 2 at 6 V |
| 911 | 1 unit | envelope: T1, T2, E SUS, T3 (2 ms .. 10 s) |
| 911A | 1 unit | two trigger delays (2 ms .. 10 s): independent, parallel or in series |
| 912 | 1 unit | envelope follower (on the original's log law) and a trigger comparator |
| 960 | 4 units | sequencer: three rows of eight steps, a voltage-controlled clock, row C can time the steps, a lamp per step |
| 961 | 1 unit | interface: audio to trigger, and two trigger-length converters (40 ms .. 4 s) |
| 962 | 1 unit | sequential switch: two or three inputs in turn |
| CP3A | 1 unit | four-input mixer with + and - outputs (the console panel's) |
| 903A | 1/2 unit | white and pink noise |
| 907 | 2 units | fixed filter bank: low-pass, eight bands (250 Hz .. 2.8 kHz), high-pass |
| 914 | 3 units | fixed filter bank: low-pass, twelve bands (125 Hz .. 5.6 kHz) at 12 dB/oct, high-pass |
| 905 | 1/2 unit | spring reverb |
| 995 | 1/2 unit | three attenuators |
| MIDI-CV | 1/2 unit | the MPC's MIDI as CV, GATE, TRIG, VEL, MOD, BEND |

Nothing is wired inside the modules: patch it (the first patch and the factory presets show how; *Eight Steps* plays the 960 by itself).
Triggers the modules make are 5 V; the original's S-triggers are plain gates here.

What is modelled, from which source (the Technical Service Manual, the maker's functional descriptions, measured restorations) and
what is only assumed: [`docs/circuit.md`](docs/circuit.md). Name, look and what comes next: [`docs/DESIGN.md`](docs/DESIGN.md).

## Building
    ./build.sh test     # engine tests, panel check, skin, plugin (needs the SDK and zig), engine and host tests (ASan)
    ./render.sh         # Blender: the cards and their parts, the bottom row, the empty case (Docker); then ./build.sh again

The plugin is in `build/sd88me - VST - SYS-55/`. Licence: AGPL-3.0 ([`../LICENSE`](../LICENSE)). The manuals and downloaded references
are not in the repository (`docs/ref/` is ignored).
