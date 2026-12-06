# SYS-55: what is modelled, and from what

SYS-55 models voltage-controlled modules of a 1970s studio modular system (the module numbers, 9xx, are those of the original line,
used only to say what is modelled). No source file is in this repository: downloads and page renders stay in the ignored `docs/ref/`.

## Sources
1. **Technical Service Manual for the Modular System** (Systems I, II, III, 12, 15, 35, 55; the user's scan, 62 pages, no text layer:
   read as page images). Read closely: 902 (fig. 9, with its test procedure), 903A (fig. 10), 904A (fig. 11, test procedure), 907 /
   907A (fig. 15), 911 (fig. 17), 960 clock board (fig. 33), the contents list (module and figure numbers).
2. **"System 55: Modules and their original Functional Descriptions"**, a 4-page transcription of the maker's functional
   descriptions (cloudfront.net PDF, `download_121415.pdf`, found via a search for the 960 / 961 / 962). Settles: 902 gain, 904A / B
   ranges, 911 / 911A behaviour, 914 layout and slopes, 921 / 921A / 921B ranges and controls, 960 / 961 / 962 functions.
3. **modularsynthesis.com, Moog pages** (`modularsynthesis.com/moog/<number>/<number>.htm`: restorations with measurements by the site's
   author): 902, 904A, 904B, 905, 907, 911, 911A, 912, 914, 921, 921A, 921B, 960, 962, 984. Settles: the 902's differential inputs and
   outputs, 905 (wet / dry control, inverted output, a two-spring tank), 907 gain and section shapes, 911A delay range, 912 transfer
   table and comparator, 921B LFO range, 921A 0.5 V / octave internally, 960 clock (90 % duty, about 400 Hz top measured, column
   outputs +3.6 V), 962 (clips below -1 V), 984 (a 4 x 4 matrix mixer with bass and treble, gain 1.25).
4. Retail and database listings checked for the 914's band list (effectsdatabase.com, Sound On Sound's review of a reissue): 125,
   175, 250, 350, 500, 700, 1000, 1400, 2000, 2800, 4000, 5600 Hz.

Voltage conventions in the rack: audio about +-5 V, control 1 V per octave, gates +13.6 V / -0.96 V on the keyboard bus. Triggers the
modules make are 5 V (the original RTL gives +3.6 V V-triggers; 5 V so that every family's inputs see them). The original's
S-triggers (switch to ground) are plain gates here: a module that wants one takes a gate.

## Built (engine, tested offline: `tests/engine_test.cpp`)

| Id | Panel | Category | Modelled on | How |
| --- | --- | --- | --- | --- |
| sys55.921 | 921 | oscillators | 921 / 921A + 921B | sine, triangle, saw, pulse +-5 V; two FREQ IN (1 V/oct); RANGE LO and 32' .. 1'; FREQUENCY +-1 octave; WIDTH 5-95 % with PW IN; hard sync |
| sys55.904a | 904A | filters | fig. 11 | 4-stage transistor ladder, 24 dB/oct, tanh stages, regeneration |
| sys55.904b | 904B | filters | fig. 12 | the ladder as a 4-pole high-pass, two ranges |
| sys55.902 | 902 | amplifiers | fig. 9 | differential in and out; gain 2 at 6 V; linear or exponential |
| sys55.911 | 911 | envelopes | fig. 17 | T1, T2, E SUS, T3; 2 ms .. 10 s; 0 .. +6 V |
| sys55.cp3a | CP3A | utilities | console panel 3A mixer (fig. 3) | 4 inputs, master, + and - outputs, gain up to 2 |
| sys55.903a | 903A | modulators | fig. 10 | white; pink through the schematic's RC ladder |
| sys55.907 | 907 | filters, effects | fig. 15 | low-pass, 8 bands (250 Hz .. 2.8 kHz), high-pass |
| sys55.995 | 995 | utilities | fig. 38 | three attenuators |
| sys55.911a | 911A | envelopes, utilities | fig. 18 | two trigger delays, 2 ms .. 10 s; OFF / PARALLEL / SERIES |
| sys55.912 | 912 | modulators, utilities | fig. 19 | envelope follower on the manual's log law, comparator with a threshold |
| sys55.960 | 960 | sequencers | figs. 31-33 | 3 rows x 8 steps, ranges X1 / X2 / X4, voltage-controlled clock, row C timing |
| sys55.961 | 961 | utilities | fig. 34 | audio to trigger; trigger length converters (A follows, B 40 ms .. 4 s) |
| sys55.962 | 962 | sequencers, utilities | fig. 35 | 2- or 3-way sequential switch |
| sys55.905 | 905 | effects | fig. 14 | spring reverb, one wet / dry control, output inverted |
| sys55.914 | 914 | filters, effects | fig. 20 | 12 bands (125 Hz .. 5.6 kHz) at 12 dB/oct, low-pass, high-pass |
| sys55.midi-cv | MIDI-CV | utilities | (ours) | the core's MIDI-CV: CV 1 V/oct (0 V = C2), GATE, TRIG, VEL, MOD, BEND |

In each entry below, **sourced** means a source above gives it; **assumed** means it is ours until a source says otherwise.

### 921 (921A driver + 921B oscillator in one panel)
- Sourced: 0.01 Hz .. 40 kHz overall; four waves; the 921B's FREQUENCY pot spans two octaves (+-1 octave here) and its RANGE switch
  steps in octaves with organ footages; the 921 has a 1' step and LO; the 921B's LFO measured 2 .. 13 Hz across its knob (LO here:
  5.1 Hz at the knob's middle); the 921 "clamp" is a hard reset (SYNC IN here, edge triggered). The 921A's FREQUENCY pot also has an
  "octave" mode of 12 octaves' compass (not modelled: RANGE does that). 921B's DC / AC MODULATE (linear FM) and its soft "synch"
  (phase lock to the 6th harmonic) are not modelled; the 921's AUX outputs (variable gain) are not either.
- Assumed: the octave footages' frequencies (32' = C0 = 16.35 Hz, from organ practice), the pulse width law (5 .. 95 %, 9 % per volt).

### 904A (test procedure, fig. 11)
- Sourced: integrator capacitors 1.2, 0.3, 0.075 uF; -3 dB point at 0 V, no regeneration: 60-80 Hz, 260-340 Hz, 1.0-1.3 kHz (the
  middles here: 70, 300, 1150 Hz; the functional description: ranges two octaves apart, which they are); one octave per volt; FIXED
  CONTROL VOLTAGE spans 12 V (-6 .. +6); three control inputs summed with it; regeneration oscillates from between 7 and 8 (here 7.5),
  "a voltage-controlled sine wave generator"; low frequencies fall as regeneration rises (the ladder gives that).
- Assumed: the stage saturation (tanh, limiting at 10 V), the one-sample delay in the loop.

### 904B
- Sourced: 24 dB/oct; RANGE LOW spans 4 Hz .. 20 kHz over the FIXED CONTROL VOLTAGE's 12 octaves (so 256 Hz at 0 V), HIGH 1 1/2 octaves
  above (724 Hz at 0 V); one octave per volt.
- Assumed: the circuit (here the low-pass ladder's stages turned into high-passes: the schematic's topology differs); its regeneration
  (the 904B's own control was not read; here as the 904A's).

### 902 (test procedure, fig. 9; functional description)
- Sourced: differential (the lower input subtracted, two outputs in antiphase); gain 2 (6 dB) at 6 V, from the pot or an input; about 3
  at the sum's top, 7.5 V; at 6 V a 0 dB input gives +5 .. +7 dB; at 0 V at least 60 dB down; -6 V on an input cuts it off; linear and
  exponential response agree at 6 V (the alignment sets them equal there).
- Secondary source: 12 dB per volt below 6 V in exponential mode (UC Santa Cruz EMS equipment notes, quoted on the maker's forum;
  not a maker's document). Assumed: that it follows the linear law above 6 V (to meet the 7.5 V figure).

### 911 (fig. 17; functional description)
- Sourced: T1, T2, E SUS, T3; 2 ms .. 10 s (alignment); a trigger starts it and its end sends it to T3 from any stage; zero output at
  rest. The original wants an S-trigger (switch to ground): here a gate over 2 V.
- Secondary source: peak (Emax, where T2 begins) 5.5 V +-10 %, quoted from the manual on a restorer's blog. Assumed: the attack's shape (towards 1.2 x the peak, cut at the peak); decay and release exponentials (3 time constants).

### CP3A
- Sourced (functional description of the console panel CP3A): a 4 x 1 mixer, AC and DC, with positive and negative outputs, gain up
  to 2. Assumed: audio-taper pots. **The 984 is a different module** (a 4 x 4 matrix mixer with bass and treble per channel, gain
  1.25): it is not built; the name went to this one by mistake in the first build and was changed before any release.

### 903A (fig. 10; functional description)
- Sourced: white and pink (equal energy per octave), about 25 Hz .. 20 kHz; the pink section's RC ladder (10 k; 6.8 k + 0.27 uF,
  2.7 k + 0.12 uF, 820 + 0.039 uF, 330 + 0.018 uF, 5 nF), solved node by node. Assumed: levels (1.8 V rms each).

### 907 (fig. 15; measured on modularsynthesis.com)
- Sourced: band centres 250 .. 2800 Hz (the inductors); a band's gain at its centre 1.35, inverted; the low-pass section peaks at
  175 Hz and is 3 dB down at 36 Hz; the high-pass section peaks at 6.6 kHz and goes past 100 kHz; no gain, an attenuator each.
- Assumed: the band width (Q 2.9: half an octave), the sections as biquads (LC in the original).

### 911A (fig. 18; functional description; measured)
- Sourced: two delays of a trigger on its way to an envelope; COUPLING OFF (independent), PARALLEL (input 1 starts both), SERIES (the
  first starts the second, times add); 2 ms .. 2 s on the maker's description, a calibrated one measured 2 ms .. just over 10 s with
  1 s at mid travel (this law). Assumed: an output stays on until its input's gate ends; a gate shorter than the delay gives nothing.

### 912 (measured on modularsynthesis.com, to the manual's table)
- Sourced: for a 250 Hz sine of 31 mV / 127 mV / 500 mV / 1 / 2 / 4 V peak to peak the output is 2.4 / 3.5 / 4.5 / 5.0 / 5.5 / 6.0 V
  (here 5 V + 0.5 V per doubling); SHORT / MEDIUM / LONG response; a comparator with an adjustable threshold, hysteresis (0.1 .. 0.3 V
  measured) and a trigger out; CONTROL IN normalled to the follower.
- Assumed: the response times (10, 50, 250 ms), the threshold's span (0 .. 6 V).

### 960 (figs. 31-33; functional description; measured)
- Sourced: three rows of eight step pots; row ranges X1 / X2 / X4 = 2 / 4 / 8 V; a voltage-controlled clock, 1 V/oct, .1 Hz .. 1 kHz
  (about 400 Hz measured), rectangular output about 90 / 10 %; the third row can control the clock per step (TIMING); SHIFT, START,
  STOP and per-column trigger inputs; per-column trigger outputs; a lamp per stage.
- Not modelled: the per-step NORMAL / SKIP / STOP switches and the ninth position, the manual buttons, the second parallel output of
  each row (stacked plugs do it). Assumed: the clock's ranges (five, 1/4 .. 64 Hz at the vernier's middle, +-1 octave of vernier),
  column outputs lasting the clock's high time (the original's are short pulses that a 961 stretches).

### 961 (fig. 34; functional description)
- Sourced: audio to trigger with a SENSITIVITY threshold, the trigger as long as the sound is above it, two parallel outputs; two
  converters with an A column (output as long as the input) and a B column (SWITCH-ON TIME, 40 ms .. 4 s, whatever the input's length).
- Not modelled: the S-trigger to V-trigger converter (no S-triggers in the rack). Assumed: the sensitivity span (20 mV .. 5 V), a 5 ms
  hold over zero crossings.

### 962 (fig. 35; functional description; measured)
- Sourced: two inputs alternate on SHIFT; the third only while a plug is in it; per-stage trigger in and out, buttons, lamps; made for
  positive control voltages (a bipolar signal clips below about -1 V: 2 V peak to peak passes).

### 905 (fig. 14; measured)
- Sourced: one wet / dry control; output inverted; a two-spring tank (Gibbs) between driver and recovery amplifiers.
- Assumed: everything about the tank (two delays of 29 and 37 ms with all-pass dispersion, 150 Hz .. 4.5 kHz in the loop, about 2 s).

### 914 (functional description; measured)
- Sourced: twelve bands, 125 .. 5600 Hz, at 12 dB/oct either side (two second-order band-passes in series here), low-pass and high-pass
  end sections (shelves in the original), an attenuator each, unity at the centres (a measured one was calibrated so).
- Assumed: the end sections' corners (100 Hz, 7 kHz) and the bands' Q (1.4 per section).

## Not built yet
1. **984** matrix mixer (4 x 4 with bass / treble): needs more controls than a card has room for in one unit; a 2-unit card.
2. **904C filter coupler** (fig. 13): band-pass / band-reject from a 904A and 904B.
3. **992 / 993 / 994 panels** (routing, trigger and envelope voltages, multiples): mostly cabling in the original; 994 is the rack's stacked plugs.
4. **921A** as its own driver feeding several oscillators; **923** filters / noise; **901** series; **950** keyboards, **956** ribbon.
5. **1630 Bode frequency shifter** (figs. 39-42).

## Open
- The 911's output swing and the 902's exponential slope come from secondary sources only; the 921 / 921A / 921B schematic pages (figs. 21-23) of the
  scan were located but their alignment texts not read in full.
