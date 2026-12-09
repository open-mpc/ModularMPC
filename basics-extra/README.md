# BASICS EXTRA

Three more open-source modules from VCV's Fundamental, hosted like BASICS' (`../basics/rack/`): their code unchanged, our panels and names. A **downloadable pack**, not part of the
plugin folder: the Modules page offers it (`../sdk/docs/PACKS.md`).

| Type | Id | What it is |
| --- | --- | --- |
| POLY LFO | `basics.lfo` | Fundamental's LFO: sine, triangle, saw and square, a clock input, reset, pulse width; polyphonic. Starts 0 to 10 V as the original does; the OUTPUT switch makes it 5 V either way. |
| MIXER | `basics.mixer` | Fundamental's four channel mixer with a level fader and a CV input per channel, a master level and CV, and the mix output. |
| NOISE | `basics.noise` | Fundamental's noise: white, pink, red (brown), violet, blue and "black" (uniform random numbers) at about 3.5 V rms. (Gray, which needs an FFT, is not on the card.) |

Build and test: `python3 core/tools/make_pack.py basics-extra out` (after `modular/build.sh prepare`), `modular/tests/pack_module_test.sh` (their audio against the originals' behaviour).
Licence: the modules' code is GPL-3.0-or-later (VCV); the pack as a whole is offered under the AGPL-3.0 (`../NOTICE.md`). The panels are our own drawings.
