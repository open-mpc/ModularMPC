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
- C1 3.3 uF. ATTACK 1M (D) charges it from 11.7 V (Q3's base at 15 V x R10 150k / (R9 22k + R10), less Q3's V_BE, Q5's saturation
  and D7; read 2026-12-04) to the comparator's 10.2 V (R12 47k over
  SUSTAIN 100k on +15 V); DECAY 2M (D) + 330 discharges to the SUSTAIN voltage through Q6 / Q8, RELEASE 2M (D) + 330 to ground
  through Q10. Q8 only sinks, so raising SUSTAIN during a held note does not raise the level.
- Against the printed times: attack 1.6 ms - 7.2 s (1.5 ms - 7.5 s); decay to 10 % 2.5 ms - 15.2 s (4 ms - 15 s); release 15.3 s
  (15 s). No series resistor is drawn, so the attack's 220 ohm minimum (pot end resistance) is **set from the spec**; the D law: 10 % at mid
  (JIS / EIAJ D taper: 6 - 15 %). Attack at 10: 6.8 s (spec 7.5; C1 is a 20 % tantalum).
- Gate inputs switch above 3.25 V (Q1; "3 V min"). GATE+TRIG restarts the attack on each TRIG. OUT 1 / 2 and the inverted OUT.

### LFO
- Frequency: FREQ 100k via R62 390k, RANGE H R60 270k / M R61 470k / L none, FREQ CV R63 100k, 1 V/oct; 30 Hz at the top (adjustment).
  The currents alone give **0.044 Hz** at the bottom (spec 0.05).
- Waves: sine +-5 (triangle through D17 / D18, IC6A x11 with C5), triangle +-5, square 0..10, ramp up and saw down 0..10. OUTPUT
  LEVEL x1/10 is R121 47k / R122 5.6k. KYBD TRIG restarts the wave on the bus gate.
- DELAY: C7 4.7 uF through 2M (A). The fade's law through Q30 is **assumed** (half level at 7 s at 10, the spec's "0 - 7 s").
- The diode sine's shape (rms / peak 0.68) has not been compared with a unit.

## 112: two VCOs (p.3; `m112.h`)
The 110's VCO twice (`vco110.h`) with three MOD INs each (all taken as A taper: the drawing marks one B, read as a slip),
an EXT PW MOD slider (100k B, R5 220k) adding its current to MANUAL's, and SYNC OUT = the pulse.
- SYNC IN: C4 100 pF / R30 100k pass only fast rising edges to Q4, which pulls the reset comparator's reference to ground
  (**STRONG**) or through R31 15k to 3.75 V (**WEAK**: resets only in the last quarter of the cycle).
- The sync edge's time within a sample is interpolated; Q4's threshold (0.65 V after C4) is **assumed**.

## 121: two VCFs (p.4; `m121.h`)
The 110's filter board (same values) twice, three SIG INs and three MOD INs each. HPF: C1 .0047 / C2 .0022 / C3 .001 uF in series
into R11 33k and its node: 1.0 / 2.2 / 4.7 kHz (spec 1 / 2 / 5). Peak lamps not modelled.

## 130: two VCAs (p.5; `m130.h`)
The 110's VCA board (180k SIG INs, 100k MOD INs, INITIAL GAIN 150k) twice. EXPONENTIAL: R18 22k / R20 1k into Q2 / Q3 gives
**10.0 dB per volt** (spec 10); VR9 is taken as set to equal the linear gain at 10 V.

## 150: ring modulator, noise, S&H, LFO (p.9; `m150.h`)
- LFO: the 140's circuit (`lfo140.h`).
- Noise: Q2 2SC828 (selected) reverse-biased, Q3, IC2B, C4. WHITE through C5 .001 uF into R29 + R30 100k each: an 800 Hz high-pass.
  C5 re-read at 600 dpi (2026-12-04): .001 as drawn; worth checking against a unit, PINK through R33 10k / C6 .01 uF (a 1.75 kHz low-pass, not true pink). WHITE's level from the adjustment's 18 Vp-p.
- Ring modulator: LM1496. X through C1, R1 100k into R2 / R3 1k (X / 201) on the carrier port; Y through Q1, C2, R6 1k on the signal
  port, degenerated by R11 5.6k (pins 2-3); loads R13 / R14 2.2k with IC2A (R15 / R16 10k): **out = -(20k / 5.6k) Y tanh(X / 201 / 2 V_T)**,
  derived from the parts (2026-12-04). +-5 V by +-5 V gives 3.8 V per sideband. Brochure: X + Y = 20 Vp-p. Balance trimmed.
- Clock: IC3A, C11 1 uF (re-read: "1/35" tantalum, and the parts list), CLOCK RATE 1M (A, rheostat) + R51 6.8k, R52 100k / R53 33k:
  0.25 - 38 Hz from these values (spec 0.2 - 25). Not a misread: the spec's ratio (125) suggests pot end resistance plus the
  tantalum's tolerance; kept as drawn. CLOCK OUT a 0.5 ms pulse (width **assumed**).
- S&H: IC3B buffer, Q6 JFET switch pulsed by C10 / R45 (.0022 uF, 100k: about 0.2 ms), C8 .022 uF, IC4B; LAG TIME 1M (A) into C9
  2.2 uF, IC4A. Samples on the clock's rising edge (> 2 V).

## MIDI-CV, CV EXP, STRIP and OUTPUT (our own; `midicv.h`, `output.h`)
Not circuits, but they copy the 180 keyboard (p.16, read 2026-12-04): CV 1 V/oct with 1 V = 130.8 Hz at 8' (0 V = MIDI 36), GATE
-0.96 / +13.6 V, TRIG +15 V for 2 ms, portamento VR1 2M (A) into C5 1 uF (180: "0 - 10 s"). MIDI-CV is one voice and feeds the
case's keyboard bus; CV EXP adds voices 2-4 (MONO / POLY). STRIP is the fixed bottom row, after the 191J's: L / R / MONO and LEVEL
(5 V = half of full scale at 10), a limit lamp, and the bus on jacks (a cable into CV / GATE / TRIG IN takes that line over, one
oversampled sample late; the OUT jacks carry the bus). OUTPUT is the strip's output alone, kept for the engine tests.

## The rack (`rack.h`)
Runs at 2x the host rate, half-band decimator at the output. Cables make nets; outputs on one net average (equal 1k outputs);
modules run in patch order, loops close with one sample of delay.

## Checks and cost
`tests/engine_test.cpp` (2026-12-04, offline, x86): tuning, wave levels, PW, filter gain / slope / resonance / tracking, VCA gain,
MIDI to output through the rack, the 140's times and LFO. Cost: about **4 % of one core of the development PC per 110** at 48 kHz (2x inside); on an MPC this
will be several times more, to be measured. Most of it is the filter solver; a 1x ECO mode is the first saving to try.

## CPU on the devices (2026-12-04, `tests/bench.cpp` over ssh with MPC running, zig -O3, one core, 48 kHz, 2x inside)

| patch | Live III (A76) | Live III (A55) | Force (A17) |
| --- | --- | --- | --- |
| 1 x 110, RES 3 | 4.5 % | 16 % | 17 % |
| 110 + 140, RES 9 (oscillating) | 9.5 % | 28 % | 34 % |
| 4 x (110 + 140), RES 3 | 18 % | 66 % | 71 % |

Mean of 4 s; the worst 128-frame block was about 1.2 x the mean (single outliers higher: 49 % on the A76, 124 % in the Force's first
run). Which core MPC gives the plugin's audio is not measured here. A 1x ECO mode is still worth having for the Force.

## 131: output mixer (p.6; `m131.h`)
INPUT VOLUME 100k B; PANPOT dual 100k (C gang to the right bus, A gang to the left, both 100k into IC1A / IC2A, 100k): **-2.2 dB a side
at the centre** with the pots' loading. MASTER VOLUME 100k B (ganged) into IC1B / IC2B (unity) and IC3 (56k from each: MONO = 0.56 (L+R));
each output through C and R16 2.2k / R17 1k. 10 Vp-p in at the centre gives 0.80 V rms (spec 0.775). STANDARD OSC: L1 400 mH, C9 .082 uF
(879 Hz, tuned to 880), TC4013 halves it twice; each square through its RC (R54 56k / .0047, R55 56k / .01, R56 120k / .01), R57 180k /
R58 1M, Q9, MIXING LEVEL into both buses. Phones and peak lamps not modelled. Its L / R also reach the plugin's output.

## 132: dual mixer and voltage processor (p.7; `m132.h`)
Each mixer: four 100k B pots, 100k into IC1 (100k, 22 pF): INV OUT; second half 100k / 100k: NON INV OUT. **Inputs 3 and 4 are
normalled to the fixed +10 V / -10 V references**, so their sliders are offsets when unplugged. +10V / -10V outputs: the references
across 100k B sliders, buffered. The adjustment's VR11 reads "10.5 +-10 mV" (kept at 10.0 here; check). Overload lamps not modelled.

## 182: analog sequencer (p.11, brochure; `m182.h`)
- 4022 counter, step lines into two 50k B pots per step, 120k into IC9 (82k; RANGE 3V adds R26 39k): 0 - 10 V / 0 - 3.2 V.
- SERIES: Q22 / Q23 switch channel 2 onto CH-1 for steps 9 - 16. CH-1 PORTAMENTO: VR18 1M (A) into C2 1 uF.
- START/STOP and TRIG IN both drive Q9 (R30 / R31 / R33): a trigger does what the button does (start / stop; one step in STEP;
  a pass in SINGLE). END PULSE +14 V 10 ms, GATE +14 V, GATE TIME 10 - 90 % (brochure).
- Clock: an exponential converter (Q28, thermistor network not legible) into an integrator (C5 .01 uF, Q11 reset): **scaled to the
  spec's 0.14 - 33 Hz**; TEMPO CV IN 120k against TEMPO's 15 V via 200k (10 V = 1.11 of the slider's span).

## 172: phase shifter, audio delay, LFO, gate delay (p.10; `m172.h`)
- Phase shifter: six all-pass stages (22k / 22k, .01 uF, JFETs Q3 - Q8): 1080 degrees; notches at fc tan 15, fc, fc tan 75 degrees.
  Sweep **scaled to the spec's 200 Hz - 8 kHz** (the JFET law); EXT CV 100k against SHIFT FREQ's 560k; RESONANCE feedback (amount assumed).
- Audio delay: MN3004 (512 stages); 4-pole Sallen-Key filters each side from their parts (about 6.5 kHz); **0.5 - 7 ms** (spec
  "0 - 7 ms"; MN3004's sheet gives 2.56 ms at 100 kHz, so the lower end is assumed). Modelled as a clean variable delay (no clock noise).
- LFO 0.04 - 10 Hz (VR7 100k C), A and inverted B; level 10 Vp-p at 0.04 Hz falling to 0.4 V at 10 Hz (spec).
- Gate delay: IC8B comparator (THRESHOLD 10k A between R8 220 and R7 180: +50 mV - +2 V), NE555 IC9 (DELAY TIME VR9 2M A + R111 100,
  C65 2.2 uF) then IC10 (GATE TIME VR10 2M A, C66 2.2 uF): 1.1 RC = 0.24 ms - 4.8 s each (spec 0.3 ms - 6 s). GATE OUT 0 / +15 V.

## 165: dual portamento (165/173/174 notes p.2-4; `m165.h`)
A comparator and an OTA integrator (BA662, C5 0.1 uF): **linear glides**, not RC. CV IN normalled to the keyboard bus.
- Rate: IC4A / Q6 make the integrator's current **linearly**: a floor (MAX TIME TM6 through R31 4.7M) plus the INITIAL or MPX wiper
  (IC4B, MIN TIME TM1 + R32 18k). MPX IN (> 3.5 V) picks MPX.
- Pots: 100k A fed from TP-1 at terminal 3, R6 220 to ground at the LONG end, R5 1k from wiper to terminal 1. A taper 15 % at mid
  (assumed: "A" only). The result is not a plain log law: about 3 - 70 ms over the bottom tenth, 70 - 320 ms across the middle,
  320 ms - 1 s over the top tenth (5 V times).
- PORTAMENTO CV: the empty jack is **grounded**, clamps -0.6 / +10.8 V. IC2A (R23 100k, R50 1.5M to -15 V, R44 2.2M and diode legs
  27k/270k, 33k/259k, 120k/470k, 680k/1.2M to -15 V) makes about 4.5 / V; IC1 (BA662, 100k / 470 in) turns it into TP-1. TP-1 falls to
  2 % of its 0 V value at 10 V.
- Trimmed as the adjustment (p.4) says: INITIAL 10, 0 -> 5 V in **1 s at 0 V** and **5 s at 10 V** on PORTAMENTO CV. That fixes the two
  constants; SHORT then comes out at 2.7 ms (spec 2 ms). So the spec's 5 s needs 10 V at the jack.

## 173: signal gates and multiples (p.5; `m173.h`)
Buffer, JFET switch (with a capacitor on its gate: 1 ms assumed), buffer. Open while GATE IN > 3.5 V, or the inverted GATE IN is
plugged and < 3.5 V (spec: more / less than 3.5 V). Six columns of four linked jacks (the rack's `links`).

## 174: parametric EQ (p.6-7; `m174.h`)
Summer, four state-variable band-passes (20-200 Hz, 100 Hz-1 kHz, 500 Hz-5 kHz, 2-20 kHz), LEVEL +-12 dB at the centre (spec),
BAND WIDTH Q 0.5 - 8 (**assumed**: not printed), EQ / BYPASS. Cut is a parallel subtraction here (the hardware does it in the summer;
same -12 dB at the centre, slightly different skirts).

## Next
The plugin: rack UI, panels, state. All the modules the service notes cover are in.
