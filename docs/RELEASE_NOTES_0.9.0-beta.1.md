# ModularMPC 0.9.0 beta 1

A modular synthesizer plugin for Akai MPC OS standalone devices. This is the first beta. It needs **MPC OS 3.10.1 or later** and has been tested on an
**MPC Live III** only. Save your project before you try it.

## A note before you dive in

This one is for the synth heads and the modular heads, the people who love to noodle: patch something odd, turn a knob, and lose an evening.

It's inspired by VCV Rack and the others that made modular open to anyone with a computer. ModularMPC is built from the ground up around what the MPC already does well. You patch with your finger, the Q-Links follow whatever module you touch, and you play it from the pads.

I see it as an ecosystem more than a single synth. There's the rack, the series that live in it, the presets people build with them, and an SDK so you can add modules of your own. Today it's 43 modules in three series. Where it goes next depends a lot on what you patch, ask for and build. Downloading modules from inside the plugin is on the way.

Have a play, and tell me what you make.

## What you get

- **A rack of up to 64 module places**, patched with real cables on the touchscreen. Drag a plug from a jack to a jack, or tap two jacks. Cables are numbered at both ends and coloured, and the jacks a cable can reach light up.
- **43 modules in three series**: 21 modelled on the System-100M, 16 on a 1970s studio modular, and 6 open-source polyphonic modules (code from VCV Fundamental). Cables carry real volts, so patching across series behaves as it would on hardware.
- **Patch Mode** (dims the panels and locks the controls so you can read the whole patch), **undo and redo** for cable changes, and a **probe panel** that reads a picked jack's voltage live.
- **Q-Links** that follow the module you touch, with numbered badges on the controls.
- **Presets**: save the whole rack, with factory presets to start from, and favourites.
- **Cable colours** in turn, at random, or by what the cable carries (audio, CV, gate, pitch), and **Clear** for the cables or the whole rack.
- **Polyphonic cables**: up to 16 voices on a cable.
- **A Modules page** that lists every module and counts the module types you have installed (up to 64).
- **An SDK** for writing your own modules: a template, a contract, a checker and a card preview. See `sdk/` in the source.

## Install

See `INSTALL.txt` in the zip.

## Known limits

- Only tested on the MPC Live III. Other MPC models and Force are not tested.
- CV OUT (the module that sends signals to the MPC's CV and gate outputs) has not been measured on hardware.
- Modules ship with the plugin. Downloading community modules from the Modules page is not built yet.
- The rack's play-from-pads sound depends on the patch: the starter patch is a simple synth, and some other presets are quiet until you set the knobs.

## Licence

AGPL-3.0-only. Third-party code and the parts that are not under the AGPL are listed in `NOTICE.md`. The source for this build is the repository at the tag `v0.9.0-beta.1`.
