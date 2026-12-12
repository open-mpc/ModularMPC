# 292 LOPASS GATE: circuit notes

Source: Buchla Associates' schematic of the 292B (drawn 10/12/70, revised 5/71 and 7/76), as reproduced on modularsynthesis.com. The
drawing is **not** in this repository. These notes are my own reading of it. The panel follows the four-knob 292 layout.

## One channel

Control side:
- CV jack through **62 k**, and the knob's wiper (10 k pot, 0 to +15 V) through 62 k, into an inverting amplifier with **15 k**
  feedback; its + input sits at about +0.15 V, so the lamps stay dark under about 0.9 V.
- The amplifier drives the LEDs of two vactrols (VT1, VT2) in series, with 1 uF, a 3.9 V zener and 4.7 k on the return.

Audio side:
- Input through **15 k**, 0.47 uF into 47 k, amplifier gain 1 + 33 k / 68 k = 1.49.
- VT1 and VT2 in series to the gate of a JFET follower. 220 pF to ground between them; 910 pF and 2.2 M to ground at the gate.
- 0.47 uF into 47 k, amplifier gain 2, out. The four outputs also go through 33 k each into an inverting stage with 22 k: ALL OUT.

Modes (the lever):
- **LOPASS**: 12 k to ground at the input, and 4.7 nF from between the vactrols to the follower's source.
- **GATE**: 15 k to ground at the gate, so the vactrols and the resistor divide.
- **COMBO**: neither. The 1970 drawing has a two-way switch (filter / gate); combo is the centre-off position that later 292s and the
  three-position switch on this layout have. It is about 6 dB louder than the other two, as the circuit then has no resistor to ground.

## What the model does

- The two capacitor nodes, solved with the trapezoidal rule, updated for the vactrol resistance about 6000 times a second.
- The LED current from the curve measured on a built copy of the circuit (modularsynthesis.com): about 75 uA per volt up to 8.5 V,
  360 uA per volt to 11 V, 1.25 mA per volt above.
- Vactrol resistance `3.464 / I^1.4 + 1136` ohm and its 12 ms rise, 250 ms fall: Parker and D'Angelo, "A Digital Model of the Buchla
  Lowpass-Gate", DAFx-13.
- Up to 16 voices on each channel, each with its own pair of vactrols.

## Assumed, or left out

- The 292 used VTL2C3 vactrols; the law above was measured on a VTL5C3. Not re-measured.
- The follower's gain, 0.96.
- The amplifiers are ideal but for their swing (13 V). No noise, no bleed of the control signal into the audio.
- The 292's remote (CMOS switch) control of the mode.
