# Centum-M: the circuits, and where each value comes from

Sources: System 100M Service Notes, first edition (15 Dec 1980): schematics p.2-11, adjustment p.12-14. Values marked
**assumed** have no source in them. Nothing here has been compared with a real unit.

## 110: VCO - VCF - VCA (p.2; `src/cm/m110.h`)

### Controls and normals (front view p.1)
VCO OUT -> VCF SIG IN 1; VCF -> VCA SIG IN 1; keyboard CV -> VCO MOD IN 1 and VCF MOD IN 1; **VCF MOD IN 2's jack -> VCA MOD
IN 1**; MANUAL -> EXT PW MOD. Pot tapers as printed: A on VCO MOD, both SIG IN pairs; B on the VCF / VCA MOD, PW, CUTOFF, INITIAL
GAIN. Each pot's wiper is loaded by its summing resistor (`potCurrent`). The A law (15 % at mid travel) is **assumed**.

### VCO (`vco110.h`)
- Summer: 100k per volt on MOD IN 1 / 2 is 1 V/oct. RANGE taps a 4 x 1k string on +10 V: 2.5 V per step into R9 250k, one octave.
  PITCH: VR3 across the +-15 V rails into R3 2.2M, **+-0.68 oct** (the rails at the pot are read from the arrows).
- Tuning: 8' with 1 V = 130.8 Hz (adjustment p.12), so 0 V = 65.4 Hz.
- Core: uA726 converter, integrator on 2200 pF, comparator at 5 V (R25 / R26). Reset time and the R18 high-end trim are taken as
  adjusted out.
- Saw: IC5B, 5 - 2 s (falls, +-5 V). Pulse: IC5A, D2: -0.6 / +9.4 V. MANUAL: 50 % at the bottom, 10 % at the top (VR10 / VR11
  trims); an external CV moves it through VR4 and R4 220k against R45 47k.
- Triangle: Q4 / Q5 fold with slopes -0.657 and +0.758 per volt of saw (R28 / R29, R32 - R35), IC3B x -5.73. The resistors predict
  1.745 V of fold for +-5 V out, and the fold gives 1.76 V: the reading is consistent. The turn is at 53.6 % of the cycle.
- Band limiting: polyBLEP / polyBLAMP.

### VCF (`vcf110.h`)
- IC7A: -27k / 100k per SIG IN, after C8.
- Four BA662A stages, 470 pF, JFET followers. Input node of each: its input resistor, its feedback resistor and 560. Stages 1 and 4
  gain 68/33, stages 2 and 3 unity; the four poles are equal. Passband from IC7A: (68/33)^2.
- Resonance: after C9, R140 10k, RES (100k A), R66 100; wiper: R139 10k, D10 / D11 (1S2473), R94 6.8k / R71 560 into stage 1's +
  input. **No level compensation**: the bass falls 13 dB by RES 6.
- **RES is an A pot with the signal on terminal 1** (the reverse of the other A pots on the drawing). Wired that way, self-oscillation
  starts at RES 7.2, matching the adjustment's "oscillates when RES knob around 7-8th line"; the other way round it would start near 10.
- R139, R140, D10, D11 are marked as later surface-mounted changes; the model is that later version.
- CUTOFF: VR17 (B) from +15 V through R65 150k, 100k per volt on the MOD INs: 1 V/oct at MOD 10, 10 octaves on the slider. Top =
  20 kHz (adjustment), so the bottom is about 20 Hz (spec 25 Hz - 20 kHz). VCF WIDTH and the thermistor are taken as adjusted.
- Solver: trapezoidal, Newton round the loop. Against ngspice (`tools/spice/vcf110_check.py`, 2026-12-04, offline): error -40 to
  -50 dB at 96 kHz over five cases; self-oscillation level within 0.07 dB.
- Assumed: follower gain 1, BA662 as an ideal tanh at 25 C, input noise (about -100 dB) to start oscillation.

### VCA (`m110.h`)
- SIG IN: 100k A into R105 / R106 180k, C10, R111 560; BA662 into R113 33k, follower, C12. HIGH, and LOW through R115 39k / R116 3.9k.
- CV: IC13, R119 68k // C13 0.01 uF (0.68 ms), 100k per volt, INITIAL GAIN from +15 V through R109 150k; Q15 / Q16 make a linear
  current in R124 6.8k, trimmed to cut off at 0 V.
- Gain with INITIAL GAIN at 10: **1.28** (spec: 1). Output limit 15 Vpp (spec), its shape **assumed**.

## 140: two ADSRs and an LFO (p.8; `m140.h`)

Behaviour computed from the circuit's values, not solved node by node.

### ADSR
- C1 3.3 uF. ATTACK 1M (D) charges it from about 11.5 V (Q3 / Q5 / D7, **estimated**) to the comparator's 10.2 V (R12 47k over
  SUSTAIN 100k on +15 V); DECAY 2M (D) + 330 discharges to the SUSTAIN voltage through Q6 / Q8, RELEASE 2M (D) + 330 to ground
  through Q10. Q8 only sinks, so raising SUSTAIN during a held note does not raise the level.
- Against the printed times: attack 1.6 ms - 7.2 s (1.5 ms - 7.5 s); decay to 10 % 2.5 ms - 15.2 s (4 ms - 15 s); release 15.3 s
  (15 s). The attack's 220 ohm minimum is **set from the spec**; the D law (10 % at mid) is **assumed**.
- Gate inputs switch above 3.25 V (Q1; "3 V min"). GATE+TRIG restarts the attack on each TRIG. OUT 1 / 2 and the inverted OUT.

### LFO
- Frequency: FREQ 100k via R62 390k, RANGE H R60 270k / M R61 470k / L none, FREQ CV R63 100k, 1 V/oct; 30 Hz at the top (adjustment).
  The currents alone give **0.044 Hz** at the bottom (spec 0.05).
- Waves: sine +-5 (triangle through D17 / D18, IC6A x11 with C5), triangle +-5, square 0..10, ramp up and saw down 0..10. OUTPUT
  LEVEL x1/10 is R121 47k / R122 5.6k. KYBD TRIG restarts the wave on the bus gate.
- DELAY: C7 4.7 uF through 2M (A). The fade's law through Q30 is **assumed** (half level at 7 s at 10, the spec's "0 - 7 s").
- The diode sine's shape (rms / peak 0.68) has not been compared with a unit.

## MIDI-CV and OUTPUT (our own; `midicv.h`, `output.h`)
Not circuits. 0 V = MIDI note 36; GATE / TRIG 15 V (as DESIGN.md; **assumed** for the real keyboards); TRIG 4 ms. OUTPUT: 5 V = half
of full scale at LEVEL 10.

## The rack (`rack.h`)
Runs at 2x the host rate, half-band decimator at the output. Cables make nets; outputs on one net average (equal 1k outputs);
modules run in patch order, loops close with one sample of delay.

## Checks and cost
`tests/engine_test.cpp` (2026-12-04, offline, x86): tuning, wave levels, PW, filter gain / slope / resonance / tracking, VCA gain,
MIDI to output through the rack, the 140's times and LFO. Cost: about **4 % of one core of the development PC per 110** at 48 kHz (2x inside); on an MPC this
will be several times more, to be measured. Most of it is the filter solver; a 1x ECO mode is the first saving to try.

## Next
121, 112, 130, 150 ... (DESIGN.md section 8).
