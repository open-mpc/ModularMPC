# 259 COMPLEX OSC: circuit notes

Sources: Buchla Associates' sheets B2590 of the 259 (rev. 11/78; the owner's copy), the 259 section of the Buchla user guide of 1981,
and the panel and scope pictures of built copies on modularsynthesis.com. None of them is in this repository.

## Modelled from the sheets, in circuit volts

| Part | Sheet | What is solved |
|---|---|---|
| Triangle core | 2 | Comparator thresholds: +-2.57 V. PHASE LOCK IN moves the upper one (R160, diodes, gain pot, x4.3, R164). |
| Sine shaper | 2 | R147 / R148 and the JFET Q9 with its clamped gate, less the trimmer's share of the triangle: 1.8 % distortion. |
| Wavefolder | 3 | Five clipping amplifiers and the summers, then 1.2 M with 100 pF (1.33 kHz). The circuit as analysed by Esqueda, Pontynen, Valimaki, Parker and Bilbao, "Virtual analog models of the Buchla 259 wavefolder" (DAFx-17). |
| Its drive | 3 | IC29 with Q10 / Q11: the JFETs' gate follows the current of TIMBRE's lamp. 33 k with 470 pF. |
| High-order stage | 3 | IC25, IC26 and the switches: the triangle less a diode drop, turned over by the square (a ramp on each half), and Symmetry's gain on every other half. |
| Symmetry | 3 | Vactrol D's servo (IC27) sets that gain from +1 (even harmonics) to about -1.2 (odd), and the same voltage offsets the folder. |
| Timbre | 3 | Vactrol B crossfades from the sine to the switched ramps (22 k and 2 nF between its halves). TIMBRE MOD takes lamp current through vactrol C. |
| Order | 4 | Q12 / Q13 share 6.1 mA between vactrols E (folder) and F (ramps). |
| Mod Index | 2-4 | One lamp current (7 mA full) through vactrols C, FM and H in series. |
| AMPL MOD | 4 | The balanced modulator with vactrol G's servo, its level through vactrol H, beside the dry path. |
| Modulation oscillator | 1 | The triangle runs from 0 V to its comparator's high output (4.6 V). Square: that output. Saw: IC2 with the triangle switched into it on the falling half. These are the 5 V modulation voltage; C.V. OUT is 2.24 times it, SIGNAL the same through 56 uF. |
| PHASE LOCK switch | 1 | The principal square moves the modulation comparator's upper threshold between 4.44 and 4.81 V (R82 39 k from the gates): it pulls in an oscillator already close. |
| FM | 1, 2 | Linear: currents into the oscillator's 43 uA reference, through the coupling capacitors. |

The oscillators are anti-aliased (polyBLEP), the folder with its first antiderivative, everything at 2x the host rate.

## Assumed

- The vactrols: all taken to behave as the 292's (R = 3.464 / i^1.4 + 1136, 12 ms up, 250 ms down). The sheets name no type.
- Q9 (a "selected" 2N4339): pinch-off 1.2 V, Idss 0.8 mA, the sine trimmer at 20 k. Q10 / Q11 add up to 44.5 to the drive stage's gain
  (the sheet's "add to adj. max timbre" resistor), and conduct in proportion to the lamp current.
- Trimmers: the modulator's R277 at its middle.
- TIMBRE's knob starts where its lamp starts to glow (no dead travel).
- FINAL is 1.5 times the sheet's level, for the rack's +-5 V, and bends over above 8 V.

## Not from the circuit

- **Pitch**: exactly 1 V per octave. No drift, no tracking error.
- The analog switches and gates themselves are ideal (no resistance, no delay), and so is the auto tune (left out).
- The limiter across the folder's summer, and the transistors' temperature behaviour.

## Controls and jacks

- PITCH and the modulation oscillator's high range: 27.5 to 7040 Hz; low range: .25 to 64 Hz. FINE: about a fifth.
- **KEY IN is 1 V per octave** (the rack's standard, not the original keyboard's) and follows the case's keyboard when nothing is patched
  in. PITCH at its default (C4) plays in tune.
- The CV attenuators invert left of the middle.
- Up to 16 voices.

## Left out

The autotune switch and the remote / local switch.
