# 258 DUAL OSC: circuit notes

Sources: Buchla Associates' schematic of the 258 (B2580, 1970), as scanned in Magnus Danielson's collection, and the panel's
arrangement. Neither is in this repository.

## The model

| Part of the circuit | What the model does |
| --- | --- |
| Core | A triangle between the comparator's two thresholds, +1.96 and -2.14 V (from R29, R30, R31). |
| Sine shaper | The JFET with its 680 ohm resistors and diodes, solved for a table, then the amplifier with its sine trimmer. |
| Second waveform | What the last amplifier but one makes from the comparator: from the transistors' shared emitters for oscillator 1 (which builds a sawtooth with the sine), from the threshold itself for oscillator 2 (a square). |
| Wave shape | The JFET that lets that second waveform into the output amplifier, opened by the knob and CV. |

The turns are smoothed (polyBLEP) and the engine runs twice oversampled. Both oscillators are polyphonic (up to 16 voices). The sine
keeps a few per cent of harmonics, as this shaper does.

## Departures and assumptions

- **Two additions:** a FINE knob (a seven-semitone span) and a KEY IN at 1 V an octave, which follows the case's keyboard when nothing
  is patched in. With the FREQ knob at its default the pitch is C4 and tracks exactly.
- **The control inputs** are 1 V an octave with their attenuators full; the middle of the attenuator is nothing.
- **F.M.** is exponential, AC-coupled, 1.5 octaves a volt with the knob full.
- **The sine trimmer** is set where the sine distorts least in the model (5 k).
- **The JFET** is taken as the 259's: 1.2 V pinch-off, 0.8 mA.
- **Level:** the output is freed of its standing voltage and kept within ±5 V whatever the shape.
- One output jack for each oscillator: the panel's three are the same signal.
