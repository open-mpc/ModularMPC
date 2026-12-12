# MATRIX MIXER (5 in x 4 out): circuit notes

Source: a 1970 schematic of a dual matrix mixer from the 200 series (owner's copy; **not** in this repository, and the panel art and
names are not reproduced). These notes are my own reading of it.

## Circuit (one matrix of the two on the sheet)

- 5 inputs, 4 summing buses, a 50 k audio-taper pot at each crossing (20 per matrix).
- At each crossing: the input goes through **33 k** to the pot's *wiper*; one end of the pot goes to the bus's summing junction (a
  virtual ground), the other end to ground. So the pot is a gain control, not a plain divider.
- Each bus ends in an inverting op-amp (741): **33 k** feedback, **100 pF** across it, + input to 0 V (through 4.7 k).
  Its output goes through 470 ohm to the panel.
- The second matrix on the sheet adds a second inverting stage (15 k / 15 k) per bus, so it gives each bus in both polarities.
  That is a later module; this one is the first matrix's circuit.
- Figures on the sheet: max gain 0 dB; noise at minimum gain -85 dB and at maximum -80 dB (re 1 V); overload margin 20 dB.

## Maths

With the wiper at fraction t of the pot's travel from the grounded end (P = 50 k, Rs = 33 k, Rf = 33 k):

    Rlow = t P,  Rtop = (1 - t) P
    gain = - Rf / ( Rtop (1 + Rs / Rlow) + Rs )

- t = 1 (wiper at the bus end): Rtop = 0, gain = -Rf / Rs = **-1 (0 dB)**, which matches the sheet's "max gain 0 dB".
- t = 0: gain = 0.
- Mid-travel the curve is not the pot's own taper: the 33 k and the two pot halves interact. The gain table is in `matrix.h`.

## What the model does and does not do

- Does: the exact gain above for each of the 20 crossings, summing, inversion, the feedback pole (1 / (2 pi 33 k 100 pF) = 48.2 kHz),
  a ±13.5 V swing limit (741 on ±15 V), 16 voices.
- Assumed: the pot's audio taper (the sheet says "audio taper" and nothing more): t = x^2 here (a pot reading 25 % of its resistance at
  half turn).
- Left out: op-amp noise (the sheet's figures are -80 to -85 dB re 1 V, inaudible at rack levels), offset, slew limiting, the 470 ohm
  output resistor (nothing loads it).
- The monitor: each input's switch feeds it through 68 k to an inverting stage with 68 k and 47 pF of feedback (gain -1, pole 49.8 kHz). On
  the original it goes to the 207 inside the cabinet; here it has a jack, MONITOR OUT.
- The card is **one half of the dual panel**: the whole has 40 pots and 10 switches, and a card holds 32 controls. Two cards make the pair.
