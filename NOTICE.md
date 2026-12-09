# Notices

ModularMPC is free software under the **GNU Affero General Public License, version 3** (AGPL-3.0-only; see [`LICENSE`](LICENSE)), a licence of the GPL family. You
may use, study, change and share it under those terms. The corresponding source of every binary is this repository, at the tag the binary was built from.

This file lists what in the project is not original to it, and what is not under the AGPL.

## Third-party code (in the binaries)

| What | Where | Licence | Notes |
| --- | --- | --- | --- |
| VCV Fundamental: VCO, VCF, ADSR, VCA-1 | the BASICS modules (`basics/rack/`) | GPL-3.0-or-later, copyright VCV | The code is used unchanged except that its panel code is removed. Fetched at pinned commits by `core/rack-compat/fetch.sh`. |
| VCV Fundamental: LFO, VCMixer, Noise | the BASICS EXTRA pack (`basics-extra/rack/`), downloaded from the Modules page | GPL-3.0-or-later, copyright VCV | As above. |
| PFFFT (Julien Pommier), from FFTPACK (UCAR) | `core/rack-compat/vendor/pffft/`, built into the BASICS EXTRA pack (Rack's `Noise` uses it) | the FFTPACK licence (BSD-like; the notice is in each file) | Two files, unchanged. |
| VCV Rack headers | `core/rack-compat/` (build only) | GPL-3.0-or-later, copyright VCV | The modules are built against them; a small stand-in layer of ours replaces the rest of Rack. |

The combined work is offered under the AGPL-3.0, which GPL-3.0 section 13 permits for GPL-3.0 code.

## Fonts (in the skin pictures and on the website)

| Font | Licence | Licence text |
| --- | --- | --- |
| Titillium Web | SIL Open Font Licence 1.1 | `core/tools/fonts/OFL-TitilliumWeb.txt` |
| Roboto Condensed | SIL Open Font Licence 1.1 | `core/tools/fonts/OFL-RobotoCondensed.txt` |
| Liberation Sans | SIL Open Font Licence 1.1 | `core/tools/fonts/OFL-LiberationSans.txt` |

## Not under the AGPL

- **The SD88ME name, mark and sigils** on the SYS-100M and ModularMPC cards (`core/tools/brand/`) are © SD88ME, all rights reserved, with the community permissions in
  [`core/tools/brand/LICENSE-SD88ME.md`](core/tools/brand/LICENSE-SD88ME.md). If you fork the project and change the code, take the marks off your version.
- **Panel designs** are our own drawings. They follow the layout of the modelled hardware where a module models it, and copy no photograph, manual text or artwork.

## Built with

- **The Akai MPC Plugin SDK** (preview). The plugin folder format and the framework headers the build uses come from it; none of its files are in this repository.
- The plugin is a VST2 instrument for MPC OS standalone devices. It is not a plugin for desktop hosts.

## Names

SYS-100M, 900 Series and SYS-55 are our names: the first two for series of modules modelled on classic systems, SYS-55 for the
self-contained plugin that holds the 900 Series. Module numbers and the name "System-100M" are used only to say what each module is a
model of. This project is not affiliated with, endorsed by or sponsored by Akai, Roland, VCV or the makers of any original hardware, and the names of those products and
companies belong to their owners.
