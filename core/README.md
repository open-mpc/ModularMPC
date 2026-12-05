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

A pack's `build.sh` shows the order. Fonts: Liberation Sans (SIL Open Font License).
