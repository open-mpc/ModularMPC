# Module packs (trial)

The aim: download modules from the Modules page without a new plugin release. **Plan A** (being tried, 2026-12-09): each pack is a library of
its own, which the plugin loads from `<plugin folder>/Packs/`. **Plan B** (fallback): new modules arrive bundled in a plugin release, which
the Modules page fetches.

## What exists
- `core/src/cm/pack_abi.h`: the C interface between plugin and pack, numbered (`MPK_ABI`). The plugin refuses another number.
- `core/src/cm/pack_export.h`: builds a pack from ordinary `cm::Module` source, unchanged. `MPK_PACK({id, type, make}, ...)`.
- `core/src/cm/pack_host.h`: loads `Packs/*-arm64.so` (or `-arm32.so`, `-native.so`) once, never unloads, and wraps each module.
  A pack module with a built-in module's id takes its place. No `Packs` folder: nothing changes.
- `tests/pack-trial/`: the SYS-55 921 as a pack. `./build.sh` builds it (this computer, arm32, arm64) and compares it with the built-in one.

## Results (2026-12-09)
| Check | Result |
| --- | --- |
| Same output as the built-in module | identical, every sample |
| Live III (test program over SSH, not inside MPC) | loads and runs |
| Extra cost per pack module, Live III | about 50 ns a sample at 96 kHz: about 0.5 % of one core (the 921 itself: 60 ns) |
| The plugin finds a pack and runs the module (PC) | yes, from the plugin's log |
| Inside MPC on the Live III (SYS-55 Ladder Bass) | **works**: pack loaded, the rack's 921 built from it, audio running at the full block rate, MPC stayed up |
| CPU readout, same preset | 5 % with the pack, 5 % built in (the readout is in whole percent) |
| arm32 | builds; never run |

A first interface that copied every jack through a buffer cost 123 ns a sample on the Live III; the plugin now writes straight into the pack's
inputs and reads its outputs.

## Still to prove or build for plan A
1. Done 2026-12-09 (above). Not judged by ear, and only for a short run: leave it in a project and play it. The trial pack is still in the
   plugin folder on the test Live III (`Packs/trial-arm64.so`); delete that folder to go back to the built-in 921.
2. **New** modules, not replacements: the card layout (`lay::kCatalog`) is compiled in. It has to be read at run time from the pack's data,
   and the pack's card art and skin pieces added to `Store/`. This is the larger half of the work.
3. Open-source Rack modules in a pack need the Rack stand-ins built into the pack.
4. Who builds packs: the project's CI from reviewed source only. A pack is native code inside MPC: a faulty one can crash it.
5. Download: catalog file with sizes and SHA-256, `x.new` then rename, from the Modules page.

Fall back to plan B if step 2 proves too costly.
