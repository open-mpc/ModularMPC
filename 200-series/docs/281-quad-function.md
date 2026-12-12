# 281 QUAD FUNCTION: circuit notes

Sources: Buchla Associates' schematic of the 281A (with a builder's later corrections marked on it) and the build notes beside it, both
on modularsynthesis.com; the description of quadrature in the Buchla user guide of 1981 and Allen Strange's "Electronic Music". None of
them is in this repository. The panel follows the eight-knob 281 layout.

## One generator

- An integrator (0.18 uF) fed by an OTA whose current comes from an exponential converter. A comparator turns it round at the top.
  Both slopes are **straight lines**, 0 to 10 V.
- Each time is set by its knob (10 k, 0 to +15 V) and its CV jack on equal 49.9 k resistors into the converter. So **15 V of control
  voltage is the whole scale**, and a positive voltage makes the time longer.
- Times printed round the knob: .001, .03, .3 and 10 s, a third of the travel apart.
- **CYCLE** runs by itself; **ONCE** runs once per pulse; **HOLD** (sustained) waits at the top while the pulse lasts. A pulse during the
  attack or at the top is ignored; during the decay it starts the attack again from where the voltage is.
- PULSE: a pulse when the decay reaches zero. Patch it to another generator's TRIG to chain them.

## Quadrature (A-B, and C-D)

A starts B at A's peak. A waits at the top until B reaches its peak; B waits at the top until A has come down; then B decays.

## AB OUT and CD OUT

The higher of the two generators (the panel's OR), the second through its knob.

## What the model does and does not do

- The shape and the logic above, not the transistors: no converter drift or mistracking between the four, no 150 us pulse (ours is
  2 ms at 10 V, the rack's standard), no curvature at the ends of the slopes.
- Times are read between the printed marks on a logarithm, and about 4000 times a second.
- A trigger is a rise above 1.5 V; HOLD releases below 0.7 V. The original takes a two-level pulse (sustain level and trigger spike).
- Left out: the remote control switch and its connector.
- Up to 16 voices on each generator; quadrature pairs them voice by voice.
