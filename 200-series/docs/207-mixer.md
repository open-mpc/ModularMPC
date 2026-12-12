# 207 MIXER: circuit notes

The original module is a mixer **and a microphone preamp**. This rack has no audio input to amplify, so the preamp is left out; what is
modelled is the mixer half. (The notes on the preamp below are kept for the record: they were the first phase and are no longer in the code.)

Source: an 11x17 schematic (dated 1978) and a board layout of a six-channel mixer / preamp from the 200 series (owner's copies; **not**
in this repository; panel art and text are not reproduced). These notes are my own reading. Where the sheet was unclear I say so.

## Channels A and F (the sheet's 1 and 6) (from the maker's published description of the reissue, not the sheet)
Channels 1 and 6 have no pan knob: they are panned by a **voltage** (a PAN CV jack each). Channel 1 sits hard left with nothing patched
and moves to the right as the voltage rises; channel 6 sits hard right and moves the other way. Not stated anywhere I could read: the voltage
span (**assumed 0 to +5 V**) and the lag of the photocells the original uses for it (**assumed 10 ms**). The pan law is the same network as
channels 2 to 5, solved at 33 pan positions and interpolated.

## The circuit

### Preamp (clear on the sheet; **not in the module any more**)
mic input -> [T1 transformer, 250 ohm : 50 k, selectable "impedance select hi / lo"] -> stage 1 op-amp, gain switch **6 / 21 / 36 dB**
(the sheet's own figures) -> coupling cap (1 uF) -> 25 k audio pot, loaded by 47 k at its wiper -> stage 2 op-amp, gain
1 + 100 k / 33 k = 4.03 (**12 dB**, as printed) -> PREAMP OUT (1 k).
- The transformer's ratio is sqrt(50 k / 250) = 14.1 = **23 dB**, which is the figure printed under it. "HI" bypasses it.
- Each stage has a 47 pF across a 100 k feedback resistor: a pole at 33.9 kHz. A TL072 (3 MHz gain-bandwidth) limits the high-gain
  setting further (3 MHz / 63 = 48 kHz).
- The preamp is meant for a microphone: a +-5 V rack signal into it overloads, as line level into a mic input does on the original.

### Channels B to E (the sheet's 2 to 5; clear)
- Input -> 1 uF (220 k to ground behind it) -> the **PROG** switch -> the top of a 50 k audio-taper fader. Down, the fader is grounded.
- The fader's wiper feeds the pan network: 33 k + 33 k to each bus, with a **25 k pan pot whose wiper is grounded** shunting each side's
  junction: `wiper -33k- J1 -33k- bus 1`, `wiper -33k- J2 -33k- bus 2`, pot ends on J1 and J2. Fully to one side, the other is muted.
- Each bus is an inverting op-amp (TL072) with **120 k** of feedback and 10 pF: pole at 133 kHz.
- So at full fader a channel's gain is **1.09 with the pan to one side** and 0.78 to each bus in the middle.
- **Two expander inputs** enter the buses through 120 k (gain 1): they are for chaining a second mixer.

### The monitor (clear)
- A second switch per channel, **MON**, takes the same input, *before* the fader, through **220 k** (R21 to R26) to one mono amplifier with
  220 k of feedback and 10 pF: unity, pole at 72 kHz. Out through 1 k to MONITOR OUT.
- **A correction:** the first version of this module took R21 to R26 for the feed of the faders. That made a channel 24 dB too quiet, and an
  invented "+24 dB makeup" hid it. Both are gone; the circuit's own values give the levels above.

### The lamps
Each voltage-panned channel has two lamps in series with its photocells' own. Here they are on or off: left below 2/3 of the way over, right above 1/3.

## Departures
- A polyphonic cable into a channel or an expander input is mixed down: all its voices are added (`readSum`), as the rack's own output does.
- The buses and the monitor invert in the original; here the phase is kept.
- The switches take 2 ms, so muting does not click.
- A and F use the pan law of the other channels. The sheet's own stage (2N3565 pairs driving LEDs on photocells, 39 k into the bus) is not
  modelled: a photocell's response lags and is non-linear, and a model of it is a design decision, not a transcription.
- **Which bus is left and which is right** is not on the sheet. Here bus 1 (the top pair of resistors) is LEFT.

## Assumptions
- Audio taper: t = x^2 (the sheet says "audio taper" only). Pan pots linear.
- Offset trim, noise and the rails are left out.
