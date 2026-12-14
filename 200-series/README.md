# 200 SERIES

Oscillators, filters, envelope and function generators, a lopass gate, two mixers and a source of random voltages for [ModularMPC](../README.md), modelled on the circuits of 1970s west-coast studio modules.

| Type | Id | What it is |
| --- | --- | --- |
| 205 MATRIX MIXER | `200series.matrix` | 5 inputs to 4 outputs, a level at every crossing, and a monitor switch per input. Polyphonic. |
| 207 MIXER | `200series.mixer` | 6 channels to stereo: pan knobs on B to E, voltage-controlled pan on A and F, program and monitor switches, expansion inputs. Polyphonic cables are mixed down. |
| 292 LOPASS GATE | `200series.lpg` | 4 gates that work as an amplifier, a lowpass or both, each with a model of its light-controlled resistor, and a mix of the four. Polyphonic. |
| 281 QUAD FUNCTION | `200series.quadfg` | 4 attack / decay generators: triggered, sustained or cycling, and two pairs in quadrature. |
| 259 COMPLEX OSC | `200series.complexosc` | A modulation oscillator, a principal oscillator, a wavefolder and its shaping. Polyphonic. |
| 266 UNCERTAINTY | `200series.uncertainty` | Three colours of noise, fluctuating, quantized and stored random voltages, an integrator and a sample and hold. |
| 284 QUAD ENVELOPE | `200series.envelope` | 4 delay / attack / duration / decay envelopes with voltage control of the times. Polyphonic. |
| 291 DUAL FILTER | `200series.filter` | 2 voltage-controlled bandpass filters with voltage-controlled bandwidth. Polyphonic. |
| 258 DUAL OSC | `200series.oscillator` | 2 oscillators, one from sine to sawtooth, one from sine to square. Polyphonic. |

How each follows its circuit, and where it departs from it: `docs/`.

## Check and build
From the top of the repository:

    python3 sdk/tools/modcheck.py 200-series
    modular/build.sh prepare && python3 core/tools/make_pack.py 200-series ../out

## The panels
The cards and their moving parts are modelled and rendered in Blender (`tools/blender/panel.py`); no photograph is used. The renders are in `art/`, so
building the pack does not need Blender. After a change to `tools/cards.py`, run `tools/blender/render.sh`: the build stops if a picture does not match its layout.

Licence: AGPL-3.0-only. Independent work, not connected with or endorsed by the makers of the original instruments.

## Factory presets

Fourteen, under "200 Series" in the plugin's factory list (`tools/factory_presets.h`): keys, basses, plucks and bells, leads, a
four-voice pad, noise hits, and three patches that play themselves (start no note; Krell, Two Drips, Slow Tide). Our own settings, not
copied from anywhere. They are built into the plugin, so they show without the pack too and load with gaps until it is installed
([docs/ROADMAP.md](../docs/ROADMAP.md)).
