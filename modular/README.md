# ModularMPC (the combined plugin)

One rack that takes the modules of every pack: SYS-M100's 21, BASICS' 6 and SYS-55's 16 (its MIDI-CV is the same
module as SYS-M100's, so that one is shared). **State: PC-tested; a build without CV OUT is on an MPC
Live III, awaiting a verdict.** Private, like the rest of the repository.

- **Rack:** as the families' own ([SYS-M100's manual](../sysm-100/README.md) for patching, scrolling, Q-Links and presets), in the
  combined profile: 64 module places, and cards of 3 units and more start on whole-unit columns (a free half column goes before
  them).
- **Look:** the studio theme (`core/tools/studio.py`): near-black and crimson, Titillium Web, a colour per module type in the
  picker and rack bar; empty slots show the case with its inside out of focus; the bottom row is a rendered case section. The
  module cards keep their packs' own styles, and so do their tiles in the picker (a pack's `PICKER_TILE`: SYS-M100's grey
  plate and cream buttons, with a lamp in the type colour; BASICS' studio tiles under a bar in the type colour).
- **Picker:** tap a column's top plate. Filters: ALL, a family, or a type (oscillators, filters, ...); `< PREV` / `NEXT >` turn
  the pages; X closes. It reopens on the page it was left on.
- **Patches:** a new instance holds BASICS' six-voice synth. The factory presets of every pack are included (SYS-55's under folders
  named SYS-55) (the families' own
  plugins keep theirs).
- **Mixing families:** cables work between them. A SYS-M100 module anywhere in the rack puts the whole rack at twice the sample
  rate. Pitch voltages differ: SYS-M100's keyboard (MIDI-CV) has 0 V at note 36 and BASICS' KEYS at note 60, so feed each
  family's oscillators from its own keyboard module, or retune. A SYS-M100 module takes the first voice of a polyphonic cable.

## Building
    (cd ../sysm-100 && ./render.sh) && (cd ../basics && ./render.sh)   # the cards' renders, once
    ./build.sh test       # then ./render.sh (the picker and settings pages) and ./build.sh again

The plugin is in `build/stage/pack/build/OpenMPC - VST - ModularMPC/`. Licences: AGPL-3.0; the BASICS modules' code is GPL-3.0
(see [`../basics`](../basics/README.md)).

Not yet: installing and removing modules (the plugin rebuilding its own skin), the download catalog.
