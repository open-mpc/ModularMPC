# Signals between families

ModularMPC puts modules from different systems in one rack: SYS-M100 (after a 1980s Japanese modular), SYS-55 (after a 1970s
American studio modular), BASICS (open-source Rack modules) and, later, others. This is how their cables agree. Plan agreed with
the user on 2026-12-06; the code below the "Now" column is how things stand today (offline, not measured on a device).

## The rule: real volts, each family true to its original

A cable carries volts (`cm::Jack`, doubles). There is no hidden scaling between families: a module puts out what its original
did and reads its inputs the way its original did. Patching a SYS-55 envelope into a SYS-M100 VCA then behaves as it would with
the real hardware side by side, including the "wrong" patches people make on purpose.

The common ground the families already share, and that new families must keep:

| Signal | Convention | Notes |
| --- | --- | --- |
| Audio | about ±5 V | ±10 V peaks are fine; the bottom row's L / R read ±5 V as full scale |
| Pitch | 1 V per octave | every family here; see "Where 0 V is" below |
| Gates | high above about 1 V; sources give 5 V or more | SYS-M100's gate inputs switch at 3.5 V (their originals' comparators), which every source here clears |
| Triggers | a short gate | the 1970s system's S-triggers (a switch to ground) are plain gates here: no inverted logic |
| Modulation CV | 0..+5 V unipolar, ±5 V bipolar | each module's own range, as documented in its family's `docs/circuit.md` |

## Where 0 V is (the one real mismatch today)

| Family | Keyboard source | 0 V means | Oscillators at 0 V |
| --- | --- | --- | --- |
| SYS-M100 | MIDI-CV | C2 (MIDI note 36) | the 110 / 112 at 8': C2, 65.4 Hz |
| SYS-55 | MIDI-CV | C2 | the 921 at 8': C2 |
| BASICS | KEYS (Rack's MIDI-CV) | C4 (note 60) | the VCO: C4, 261.6 Hz |

Within a family the keyboard and the oscillators agree. Across the two groups a keyboard plays its oscillator two octaves off
(KEYS into a 921: two octaves low; MIDI-CV into the BASICS VCO: two octaves high). Each original was like this too: the hardware
families' 0 V sat low on the keyboard, the open-source world's sits at middle C.

**Plan:** keep each family's own reference (changing it would make the panels lie: footage switches, Rack's C4), and make the
crossing easy:
1. Both keyboard modules get a REFERENCE choice, C2 or C4, defaulting to their family's. A rack built round one keyboard can then
   drive every family's oscillators in tune.
2. The picker's tile and each keyboard module's manual entry say which reference a family uses.
3. Factory presets that mix families set the keyboard's reference to match the oscillators they use.

## Buchla-style families (if one is added)

The 1970s West Coast system used 1.2 V per octave on separate banana-jack pitch lines, and kept pulses, control voltages and
audio apart. Silently rescaling its cables would break patches that rely on the difference, so:
- its modules read and write their own levels (1.2 V/oct, its pulse levels) like any other family;
- a converter module (pitch 1.2 V/oct <-> 1 V/oct, pulse <-> gate) sits in the rack where the user wants to cross over;
- its jacks are drawn in its own style (banana) so a crossing is visible.

## Showing what a jack is

Each jack can be tagged with its kind (audio, pitch, gate, CV). Patch Mode already rings the jacks a picked one can go to; with the
tags it could tint the ring when a connection is unusual (a gate into a pitch input, a 1.2 V/oct line into a 1 V/oct one) without
ever refusing it. Not built yet.

## Now (2026-12-06, offline)

- Volts everywhere; no scaling at family boundaries. Engine tests check each module's levels against its family's sources.
- Gate thresholds: SYS-M100 3.5 V; SYS-55 1 V (sync, triggers); BASICS: Rack's Schmitt triggers (about 0.1 / 1-2 V).
- 0 V: C2 for SYS-M100 and SYS-55 (`core/src/cm/midicv.h`), C4 for BASICS (`core/src/cm/midipoly.h`). REFERENCE not built yet.
- The CV OUT module (BASICS) maps 0..5 V to the MPC's CV outputs; its pitch calibration is still to do (see `docs/HANDOFF.md`).
