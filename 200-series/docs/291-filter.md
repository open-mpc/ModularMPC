# 291 DUAL FILTER: circuit notes

Sources: Buchla Associates' schematic of the 291 (B2910, 12-16-70, revised 12-75), as scanned in Magnus Danielson's collection, and the
panel's arrangement. Neither is in this repository.

## The model

The sheet's audio path, with its values, is solved as one circuit (nodal analysis, trapezoidal): an input amplifier, two more op-amps,
two FET followers (taken as ideal buffers), seven capacitors, and four vactrols. Two of the vactrols tune the peak and two set how wide it
is. The Q control is the 100 k pot at the input. Nothing is a textbook filter, so the circuit's own habits come with it:

- The peak moves as the bandwidth is opened, most at the ends of the range.
- The gain at the peak rises as the band narrows and falls as it widens.
- It rings hard when narrow but never oscillates by itself (the trimmer in the feedback path is set for that).

Each filter is polyphonic (up to 16 voices).

## Departures and assumptions

- **The vactrols' law** is not on the sheet. The tuning resistance is read backwards from the circuit's response so that the knob
  matches the panel's scale (30 Hz to 15 kHz) at a middling bandwidth; the bandwidth pair runs from 1 M (narrow) to 1.5 k (wide). Both
  light in 4 ms and go dark in 40 ms.
- **At the bottom of the range** the circuit cannot reach the printed 30 Hz at every bandwidth.
- **The control voltage** is 1 V an octave with the CF attenuator full (the original's law is not exact).
- **F.M.** goes through the same slow vactrols, so it fades as the modulation gets faster, as it must.
- **Level:** the output is at half the sheet's gain, which is meant for inputs near 3 V, and limits softly at 10 V.
- The FET followers' noise, offsets and distortion are not modelled.
