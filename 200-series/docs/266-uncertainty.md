# 266 UNCERTAINTY: circuit notes

Sources: Buchla Associates' schematics of the 266 (B2660-1 to -4, dated 12-3-76), as scanned in Magnus Danielson's collection; the
Buchla user guide of 1981 and Allen Strange's "Electronic Music" for what each section does, and the panel's arrangement. None of them
is in this repository.

## The sections

| Section | What the model does |
| --- | --- |
| Noise (-3, flat, +3) | A two-level noise chip (MM5837) and the three op-amp networks after it, solved as one circuit (nodal analysis, trapezoidal). The levels are the circuit's: about 1.9, 1.5 and 0.9 V RMS. |
| Fluctuating (two) | The red noise, 11 times larger, added into a triangle oscillator (0.4 to 6.7 V); a 555 timer set by a vactrol samples it; two poles with the same vactrol resistance smooth it, so the glide follows the rate. About 0 to 10 V. |
| Quantized | An 18-stage shift register (17 used) shifted by each pulse; five comparators count the knob and CV off into n = 1 to 6, and switch its bits into two resistor ladders: 2^n values all as likely, and n+1 values bunched in the middle. 0 to 10 V. |
| Stored | A 15-stage shift register. EVEN: eight stages on binary resistors, 256 values. SHAPED: all fifteen on nearly equal resistors (a bell curve), shifted by the knob and CV and folded at both ends by a diode bridge, so it leans low or high. 0 to 10 V. |
| Integrator | An OTA lag: straight slopes far from where it is going, curved for the last 0.6 V. 5 ms to 10 s for 10 V; 10 V of CV is the whole knob. |
| Sample and hold | Two, taking turns: each pulse, one follows the input for 7 ms and then holds. PULSE 1 / PULSE 2 repeat the pulse on that side; SAMPLE OUT is the newer of the two. |

The integrator and the sample and hold are polyphonic. The random sources are mono, as one circuit is.

## Departures and assumptions

- **The flat output is not quite flat.** With the values on the sheet it falls about 2.4 dB per octave (the -3 and +3 outputs measure
  as printed). The model follows the sheet.
- **The vactrols' law** is fitted to the rate scale printed on the panel (.05, .5, 5 and 50 a second, a third of the travel apart),
  with about 3 ms on and 35 ms off.
- **The two fluctuating voltages** would be identical with identical parts; the second timer's capacitor is taken 20 % smaller, as the
  user guide says the lower output changes faster.
- **Pulses** count from 1.5 V, on their rising edge (the rack's standard), not the module's higher threshold.
- **The noise** does not repeat (the chip's sequence does, every second or so).
- **No slop:** the quantizer's knob has no half-way places between two values of n, where the real switches give a noisy mixture.
- The registers start from random bits, different for each module in a rack.

## Measured

In a test program on a PC: noise power per octave -3 and +3 dB as printed; 2, 8 and 64 values from 2^n at the knob's bottom, quarter
and top, and 2, 4 and 7 from n+1; the integrator 4.5 ms, 0.2 s and 9 s to 90 % of 10 V at the knob's bottom, middle and top.
