# The shared rack core

Everything a module family's plugin needs apart from its modules. How families' cables agree (volts, pitch, gates, where
0 V is): [`SIGNALS.md`](SIGNALS.md). A **pack** is a folder (the first is [`../sysm-100`](../sysm-100)):

| In the pack | What |
| --- | --- |
| `src/cm/all.h` and module headers | the modules, in menu order, and `makeModule` |
| `src/cm/{rack,module,midicv,output,patch}.h` | one-line forwarders to the core's (the SDK only searches the plugin's `src/`) |
| `src/pack.h` | name, uid, log and state names, the first patch |
| `src/<Name>.cpp` | includes `pack.h` and `core/src/rack_plugin.h`; the VST entry |
| `tools/cards.py` | every module's card, in millimetres (items from `core/tools/items.py`) |
| `tools/pack.py` | printed name, descriptions, single/dual pairs, rack-bar short names, Q-Link layouts |
| `tools/factory_presets.h` | the factory bank |

| In the core | What |
| --- | --- |
| `src/cm/` | `module.h` (jacks, controls), `rack.h` (cables, keyboard bus, 2x oversampling), `midicv.h`, `output.h` |
| `src/cm/cvout.h`, `src/cv_port.h` | the CV OUT module and the MPC's CV / Gate port (test: `tests/cv_test.cpp`) |
| `src/cm/midipoly.h`, `src/cm/hosted.h`, `rack-compat/` | polyphonic MIDI to CV; open-source Rack modules (below) |
| `tools/cardlib.py`, `tools/items.py` | the card measures, the bottom row, the check against the engine; what a card is made of |
| `src/rack_plugin.h` | the plugin: patching, scrolling, Q-Links, state |
| `src/preset_ui.h`, `src/xpl_presets.h` | the preset page and MPC preset files (private until MPC OS 3.11 is public) |
| `tools/make_skin.py` | the skin and the pack's `src/params.h`, `src/layout.h` (run in the pack's folder) |
| `tools/{dump_modules,gen_presets}.cpp`, `preview_skin.py`, `audit.py`, `blender/`, `fonts/` | module dump, factory presets, offline preview, print check, renders |

## Voices and rate
A cable carries up to 16 voices (`Jack::channels`); a mono module reads and writes the first, a mono cable reaches every voice
of a polyphonic input, and the audio output mixes them all. Nothing about voices is saved.
A module says what rate it wants (`oversample()`): 2 for circuit models (the default), 1 for modules that anti-alias themselves,
0 for no say (keyboards, outputs). The rack runs at 1x only if the modules that care all say 1, so one circuit model puts the
whole rack at 2x.

## Open-source Rack modules
`rack-compat/` builds modules written for VCV Rack without Rack itself: `fetch.sh` gets the sources at pinned commits,
`strip.py` cuts a module's panel code off, `shim.cpp` and `stubs.c` stand in for what the rest refers to, `stand-ins/` for
graphics headers. `src/cm/hosted.h` makes such a module a rack module: its parameters become controls, its ports jacks.
A pack wraps each in a small source (see [`../basics/rack`](../basics/rack)) and names controls and jacks for its own cards.
Not hosted: lights, state a module keeps outside its parameters, its own displays, expanders. Each module's code and art licence
must be checked: draw our own panels, and use no "VCV" in names.

## Looks
A pack draws its cards in the 100M's materials (flat art, then Blender renders) unless its `pack.py` says `CARD_STYLE =
"studio"` (BASICS): then they are rendered in Blender like the 100M's (`tools/blender/centum.py`: charcoal anodising, small black screws, 3D jacks, knobs, caps and levers), the printed layer and the colour per module type drawn by `tools/studio.py`.
`THEME = "studio"` gives the rack's own parts (bottom row, empty slots, pages) the studio look; a studio theme's bottom row and
empty case are still Blender renders (`render.sh`), and the patch plugs come from `render.sh plugs`.

## Module identity
Each module is an entry of the pack's `registry()` (`src/cm/all.h`): a stable id (`sysm100.110`), the panel name, categories,
a description. Saves hold the id of each slot's module (`m<slot>=<id>:<width>;` in the extra state, after `i1;`); the slot's
module parameter is only a place in this plugin's menu. A save from before ids is read through the pack's `kLegacy` list.
A module that is not installed leaves its slot **Missing**: its width, settings and cables are kept and saved again, its columns
show a "missing module" plate, the status line names it, and choosing another module or Empty replaces it.

## Profiles
`tools/pack.py`'s `PROFILE` is a family plugin's own table. `make_skin.py`'s `RACK` is the combined rack's: 64 places, 32
controls, 48 jacks and 16 lamps per module, so its parameters are the same whatever is installed, and cards of 3 units or more
start only on whole-unit columns (a free half column goes before them). `RACK_PROFILE=1 [INSTALLED=id,...] GEN=<dir>` builds a
pack that way; `tests/rack.sh` (run in a pack's folder after its build) checks it. Cable ends are saved as slot x jacks-per-module
+ jack, so a profile's bounds must never change once saves exist.

The rack profile's picker is paged: one set of widgets with filters by family and type (`pk_view`: the page shown, `pk_pick`:
the choice for the column in `ui_open`). Families keep one page per column. A pack whose build needs open-source modules sources
`tools/stage.sh` (see [`../modular/build.sh`](../modular/build.sh)); the combined plugin takes each pack's `src/cm/entries.h`,
`tools/cards.py` and `tools/pack.py`.

A pack's `build.sh` shows the order. Fonts: Liberation Sans (SIL Open Font License).
