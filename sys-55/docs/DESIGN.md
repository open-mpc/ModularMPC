# SYS-55: recommendation (2026-12-06)

## Name
Code name **SYS-55** (the folder `sys-55/`, ids `sys55.*`, plugin uid `GlN9`): a mineral name, no relation to any maker's
marks; "900" because the line's module numbers (904A, 911, 921 ...) are used on the panels, only to say what is modelled. Not
affiliated with or endorsed by the maker. The maker's name, logo and its panels' trade dress appear nowhere.

## First set (built 2026-12-06; seven more the same day: 911A, 912, 960, 961, 962, 905, 914)
| Module | Width | Why first |
| --- | --- | --- |
| 921 oscillator | 1 unit | the sound's start; four waves, sync |
| 904A low-pass, 904B high-pass | 1 unit each | the ladder filter is the line's signature; regeneration as the resonance |
| 902 amplifier | 1 unit | |
| 911 envelope | 1 unit | |
| CP3A mixer | 1 unit | (built first as "984": the 984 is a matrix mixer, see `circuit.md`) |
| 903A noise | 1/2 unit | |
| 907 fixed filter bank | 2 units | ten faders; vowels, EQ |
| 995 attenuators | 1/2 unit | the line patches level by cable, so a bank of attenuators is needed |
| MIDI-CV | 1/2 unit | the MPC's keyboard |

Next: the 984 matrix mixer (2 units), the 904C filter coupler, then the 921A driver with several oscillators and the Bode frequency
shifter (see `circuit.md`).

## Look
- **ModularMPC's studio theme, rendered in Blender** (the route the parent session built for BASICS: charcoal anodising, white
  Titillium lettering, a type colour bar per module, small black screws, 3D jacks, knobs, caps and levers). The original is black
  panels with white legends, so the studio look is already near it; no wood or the maker's lettering style is copied.
- Cards are our own layouts (`tools/cards.py`): one unit is 69.6 mm, inputs at the bottom, outputs on a plate at the top,
  as in BASICS. The layouts do not copy the original panels.
- The bottom row and empty slots are ModularMPC's.

## No wiring inside
Nothing is normalled except the keyboard bus (bottom row): as on the originals, every signal is a cable. The first patch (and each
factory preset) therefore carries its cables: MIDI-CV -> 921 and 904A, the gate -> 911, 921 -> 904A -> 902, the 911 -> 904A and 902.
This is a difference from SYS-M100 (the 100M's modules have normals) and means a user needs to patch to hear anything; the
picker and "cables" settings of the rack carry that.

## In the combined plugin
Every module has an id (`sys55.*`), a category and a description (`src/cm/entries.h`), so the picker lists SYS-55 as a family
by itself. Pitch convention: MIDI-CV is 0 V at C2 (as SYS-M100's), BASICS' KEYS 0 V at C4: retune across families (documented in
`../modular/README.md`).
