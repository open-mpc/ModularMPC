# The shared rack core

Everything a module family's plugin needs apart from its modules. A **pack** is a folder (the first is [`../sysm-100`](../sysm-100)):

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
| `src/rack_plugin.h` | the plugin: patching, scrolling, Q-Links, state |
| `src/preset_ui.h`, `src/xpl_presets.h` | the preset page and MPC preset files (private until MPC OS 3.11 is public) |
| `tools/make_skin.py` | the skin and the pack's `src/params.h`, `src/layout.h` (run in the pack's folder) |
| `tools/{dump_modules,gen_presets}.cpp`, `preview_skin.py`, `audit.py`, `blender/`, `fonts/` | module dump, factory presets, offline preview, print check, renders |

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

Not yet: the combined plugin itself, and a picker for more than about 19 tiles (it needs paging or filters).

A pack's `build.sh` shows the order. Fonts: Liberation Sans (SIL Open Font License).
