# 284 QUAD ENVELOPE: circuit notes

Sources: Buchla Associates' schematic of the 284 (B2840, 10-16-70), as scanned in Magnus Danielson's collection, and the panel's
arrangement. Neither is in this repository.

## What the circuit does

Each of the four channels has two capacitors fed by constant currents. The first times the delay and then the duration; the second is
the envelope itself, charged for the attack and discharged for the decay, so both are straight lines. Four op-amp comparators hand over
from one stage to the next. The control voltage, through its ± knob, biases the current sources of all four stages together. With
SUSTAIN on, the first capacitor's discharge is set to nothing, so the duration lasts as long as the pulse is held.

The model is that behaviour: a state machine and two ramps, not the transistors.

- A short pulse with SUSTAIN on gives delay, attack, decay. A long one gives delay, attack, sustain, decay. With SUSTAIN off the
  duration knob sets the middle.
- The envelope is 0 to 10 V. A new pulse starts again from wherever the voltage is.
- The pulse output fires for 2 ms when the decay has finished, so channels can chain or cycle.
- Each channel is polyphonic (up to 16).

## Departures and assumptions

- **The times** follow the panel's marks (.002, .025, .5 and 10 seconds, a third of the travel apart, on a logarithm between them).
- **The control voltage:** 15 V moves a time by the whole knob, a positive voltage lengthening it, and it carries on past the marks (10
  V on the longest gives about 15 minutes; the original's builder reports longer still).
- **Pulses** count from 1.5 V (the rack's standard). The hardware's separate thresholds for a pulse and a sustaining voltage are not
  kept apart.
- **One output jack for each envelope:** the panel has two, wired through diodes; a rack output takes any number of cables.
