# GALENA-900: what is modelled, and from what

GALENA-900 models voltage-controlled modules of a 1970s studio modular system (the module numbers, 9xx, are those of the
original line, used only to say what is modelled). The references are two scanned manuals, not in this repository
(`docs/ref/` is ignored): the **Technical Service Manual for the Modular System** (Systems I, II, III, 12, 15, 35, 55; 62 pages,
every module's schematic with its alignment procedure and parts) and a second scan of the same manual. Neither has a text layer, so
everything below was read from page images; the pages read closely so far are the **904A** (fig. 11, with its test procedure), the
**907 / 907A** (fig. 15), the **903A** (fig. 10) and the **911** (fig. 17). The oscillators (921, 921A, 921B), the 902, the 984 and the
rest were identified from the contents list and built from the circuit's known behaviour; their pages still need a close reading
(see "Open").

Voltage conventions in the rack: audio about +-5 V, control 1 V per octave, gates +13.6 V / -0.96 V (the rack's keyboard bus). The
originals ran +-12 V and -6 V rails; levels here are ours where the notes give none.

## Built (engine, tested offline: `tests/engine_test.cpp`)

| Id | Panel | Category | Modelled on | How |
| --- | --- | --- | --- | --- |
| galena.921 | 921 | oscillators | 921 driver + 921B oscillator | Phase accumulator; sine, triangle, saw, pulse +-5 V; two summed FREQ IN (1 V/oct), RANGE (LO, 32' .. 2'), FREQUENCY +-1 octave, WIDTH 5-95 % with PW IN (9 %/V), hard SYNC IN. polyBLEP / polyBLAMP band limiting. |
| galena.904a | 904A | filters | fig. 11 | 4-stage transistor ladder, 24 dB/oct, tanh stages (limit 10 V), regeneration feedback; see below |
| galena.904b | 904B | filters | fig. 12 | the same ladder as a 4-pole high-pass (approximation: the schematic's high-pass is not the mirror of the low-pass) |
| galena.902 | 902 | amplifiers | fig. 9 | 2 signal in, 3 control in + fixed voltage (0..+6 V), linear or exponential response |
| galena.911 | 911 | envelopes | fig. 17 | T1 attack, T2 decay, E SUS, T3 release; 2 ms .. 10 s; output 0..+6 V |
| galena.984 | 984 | utilities | fig. 36 | 4 inputs with level pots (audio taper), master, output and inverted output |
| galena.903a | 903A | modulators | fig. 10 | white noise; pink noise through the schematic's RC ladder, solved node by node |
| galena.907 | 907 | filters, effects | fig. 15 | fixed filter bank: low-pass, 8 band-passes (250, 350, 500, 700, 1k, 1.4k, 2k, 2.8k Hz), high-pass, a level each |
| galena.995 | 995 | utilities | fig. 38 | three attenuators (25 k linear pots) |
| galena.midi-cv | MIDI-CV | utilities | (ours) | the core's MIDI-CV: CV 1 V/oct (0 V = C2), GATE, TRIG, VEL, MOD, BEND |

### 904A, the numbers from the manual's test procedure (fig. 11)
- Four matched transistor pairs (2N3392 / 2N4058) as integrators; RANGE switch picks the capacitors: **1.2, 0.3, 0.075 uF**.
- **-3 dB point with regeneration 0 and FIXED CONTROL VOLTAGE 0: 60-80 Hz, 260-340 Hz, 1.0-1.3 kHz** for ranges 1, 2, 3. The engine uses
  the middles (70, 300, 1150 Hz). A ladder of four equal poles is 3 dB down at 0.435 of the pole frequency, which sets the poles.
- **One octave per volt** of control voltage; the test: at range 2, FIXED CONTROL VOLTAGE -5.5 V and +5 V on a control input gives the
  same -3 dB point as at 0 V, and +5.5 V with -6 V as well (so the panel's FIXED CONTROL VOLTAGE spans about -6 .. +6 V).
- Three CONTROL INPUTS and the FIXED CONTROL VOLTAGE add (100 k resistors into one node).
- **REGENERATION 0..10**: the test sets the shunt resistor so that the threshold of oscillation lies **between 7 and 8**. The engine
  puts oscillation at feedback 4 (the theoretical limit of a 4-pole ladder) at regeneration 7.5.
- Input 0 dB at 20 kHz should read -8 dB (+-2) at the output with the scale trimpot set: a calibration of the control law, not modelled.
- Not modelled: the output buffer's level and offset trimmers, the signal-level dependence of the bass loss at high regeneration (the
  ladder gives it naturally: passband gain falls as regeneration rises), the temperature behaviour.

### 911
- The alignment sets T1 = 10 s, T2 = 2 ms, T3 = 10 s, E SUS = 10 at the panel's ends, so the time law is 2 ms .. 10 s.
- Trigger: a gate (the keyboard's) or the panel's switch trigger; the engine fires on a gate over 2 V and releases when it ends.
- **Assumed:** peak +6 V (the notes do not give the output swing legibly), the attack's shape (a capacitor charged towards a level 20 %
  above the peak and cut off there), decay and release as exponentials with 3 time constants in the stated time.
- Not modelled: the glitch trimmer between the attack's top and full sustain, the zero-offset trimmers.

### 903A
- White: reverse-biased transistor junction and two amplifier stages; pink: the second section filters it through 10 k and branches of
  6.8 k + 0.27 uF, 2.7 k + 0.12 uF, 820 + 0.039 uF, 330 + 0.018 uF and 5 nF. Levels are ours (1.8 V rms).

### 907
- Centres from the schematic's inductor markings: 250, 350, 500, 700, 1000, 1400, 2000, 2800 Hz. The filters there are LC sections;
  here biquads with Q 2.9 (half an octave), a low-pass at 200 Hz and a high-pass at 3.5 kHz: **widths and corners are estimates**.

### 921, 902, 984
- Behaviour is as the line's published specifications (1 V/octave, five-octave range switch, the four waves, the exponential /
  linear control of the amplifier). Constants are **assumptions** until their pages are read: the 921's FREQUENCY span (+-1 octave),
  RANGE base frequencies (32' = 16.35 Hz), the 902's exponential slope (6 dB/V, unity at +6 V), pulse width law.

## Not built yet (recommended order)
1. **912 envelope follower** (fig. 19): rectifier + trigger comparator; gives a control voltage from audio and a trigger. Utility.
2. **911A dual trigger delay** (fig. 18): two delays and trigger outputs; needed for envelopes in sequences.
3. **914 fixed filter bank** (fig. 20): twelve bands, a bigger 907.
4. **904C filter coupler** (fig. 13): band-pass / band-reject from a 904A and 904B; as a panel it is a router over two filters.
5. **905 reverberation unit** (fig. 14): a spring line: a short allpass chain and filtered feedback as an approximation.
6. **960 / 961 / 962 sequencer** (figs. 31-35): three rows of eight steps, interface and sequential switch; fits the rack's sequencer
   category and the core's clock. Probably its own plan: the 182 of SYSM-100 is the model.
7. **992 controllers / 950 keyboard / 951 / 956 ribbon**: controller panels; MIDI-CV already covers the keyboard.
8. **921A as a separate driver** (fig. 22, one driver feeds a bank of oscillators), **923 filters / noise source** (fig. 24), **901 series**.
9. **Bode frequency shifter** (the 1630, figs. 39-42: four cards: dome filter, variable and fixed oscillators, modulator / output).

## Open
- Read pages: 921 / 921A / 921B (figs. 21-23, with the tuning procedure and the frequency span; the older 901A / B / C oscillators are
  figs. 6-8), 902 (fig. 9: the exponential slope and the gain at the control voltage's ends), 984 (fig. 36).
- The OCR gap: no text layer, so a close page reading is by image. If the user can supply the modules' *specification* pages (the
  panel owner's manual), the assumed constants above can be replaced.
