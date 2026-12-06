# BASICS

A polyphonic modular synthesizer on the ModularMPC rack, made of open-source modules: the first pack to host them
([`../core`](../core/README.md)). **State: PC-tested; a build without CV OUT is on an MPC Live III, awaiting a
verdict.** Private, like the rest of the repository.

| Module | Width | What | Code |
| --- | --- | --- | --- |
| KEYS | 1/2 unit | the MPC's MIDI as polyphonic CV, GATE, VELOCITY (1-16 voices), MOD | ModularMPC core |
| VCO | 1 unit | oscillator: sine, triangle, saw, square; FM, PWM, sync | VCV Fundamental `VCO` |
| VCF | 1 unit | ladder filter, low and high pass, drive | VCV Fundamental `VCF` |
| ADSR | 1 unit | envelope with CV over every stage and a gate button | VCV Fundamental `ADSR` |
| VCA | 1/2 unit | amplifier, exponential or linear CV | VCV Fundamental `VCA-1` |
| CV OUT | 1 unit | four inputs to the MPC's rear CV / Gate outputs (below) | ModularMPC core |

A new instance holds a six-voice synth: KEYS, VCO, VCF, ADSR, VCA, out through the bottom row; the five are four units wide
and fit one screen. Presets: Init, Pluck, Slow Eight.
Cables carry all voices; patching, scrolling, Q-Links and presets work as in [SYSM-100](../sysm-100/README.md).

## Credits and licences
The VCO, VCF, ADSR and VCA are the code of **Fundamental** by VCV, copyright VCV, GPL-3.0-or-later, built against the headers
of VCV Rack (GPL-3.0-or-later), unchanged but for the removal of their panel code. Sources are fetched at pinned commits
(`../core/rack-compat/fetch.sh`). This plugin as a whole is under the AGPL-3.0 (see [`LICENSE`](../LICENSE)), which GPL-3.0
section 13 allows.

**Not used:** Fundamental's panel artwork (CC BY-NC-ND 4.0) and the VCV name and logo (trademarks). The panels and layouts here
are our own (the studio theme, `../core/tools/studio.py`). BASICS is not affiliated with or endorsed by VCV.

## Building
    ./build.sh test     # fetch, check, skin, plugin (needs the SDK and zig), host test
    ./render.sh         # Blender bottom row and empty case (Docker; once also: ./render.sh plugs 48), then ./build.sh again

The plugin is in `build/stage/pack/build/sd88me - VST - BASICS/` (the build is staged because the SDK only searches a plugin's
`src/` for headers).

## CV OUT: the MPC's own CV / Gate outputs
**Experimental: tested on the PC only; no voltage has been measured yet.** Four channels, each with a PORT (OFF, 1-8) and a MODE:
CV (0 to 5 V as it is, below 0 V is 0), GATE (5 V while the input is above 1 V, at least 10 ms) or BIP (2.5 V added, for pitch
and bipolar signals). Voltages are the rack's: 1 V per octave into a 5 V output, so about five octaves.

It writes to the port MPC itself feeds the jacks with (mpc-vst-plugins `docs/CV_OUTPUTS.md`), and only once a PORT is chosen. A
port turned off, a removed module or a closed plugin leaves it at 0 V. Give it ports no CV track uses: MPC rewrites its own
about every 4 ms. If two channels pick one port, the first has it. A machine without the port does nothing (the plugin's log
says so). Not yet measured: which PORT number is which jack (only PORT 1 = MPC's first slot has been seen), the real voltage
range and its calibration, and delay and jitter (it updates about every 4 ms).
