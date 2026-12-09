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
| Extra cost per pack module, Live III | about 95 ns a sample (see Cost, below) |
| The plugin finds a pack and runs the module (PC) | yes, from the plugin's log |
| Inside MPC on the Live III (SYS-55 Ladder Bass) | **works**: pack loaded, the rack's 921 built from it, audio running at the full block rate, MPC stayed up |
| CPU readout, same preset | 5 % with the pack, 5 % built in (the readout is in whole percent) |
| arm32 | builds; never run |

## Stress test (2026-12-09, `tests/pack-trial/stress.sh`, address and undefined-behaviour checkers on)
Passes: 14 broken or hostile packs (no entry point, wrong version, impossible counts, missing function, bad wiring, modules that cannot be
made, a replacement with other jacks, no id, random bytes, truncated, empty, wrong processor), a pack that crashes while loading (it takes the
process down once, then is skipped: `<pack>.failed`), 20,000 modules made and dropped, a million samples re-patched 10,000 times with up to
16 voices (identical to built in), four threads at once.

It found three faults, now fixed: a module with no id crashed the loader; a truncated library killed the process inside the system loader
(the file's shape is now checked first); a mono and a polyphonic cable on one input lost the mono one in the higher voices (the module now
sees its cables, not a mix; `MPK_ABI` 2).

**What a check cannot stop:** a pack whose code crashes or hangs while playing takes MPC with it. Packs must come from reviewed source.

## Cost
Measured on the Live III, 24 modules, each module-sample: the 921 built in 63 ns, through the C bridge (`pack_abi.h`) 157 ns; a trivial module
22 and 66. So the bridge costs about **95 ns more per pack module**, just under 1 % of a fast core. Changing its memory layout did not help.

**Rack's way costs nothing** (2026-12-09, `tests/pack-trial/direct_bench.cpp`, `direct_pack.cpp`): the pack returns real `cm::Module` objects built against
the same headers, and the rack calls them as it calls its own. Measured: 921 61.4 ns built in, 61.2 ns from the pack (slow core 225.6 and
224.8); trivial module 22.8 and 22.6. The catch is the one Rack has: a pack must be built against exactly the plugin's `cm` headers and
compiler, so every plugin release rebuilds every pack, and a version stamp refuses a mismatch. Since the project's CI builds packs anyway,
that is the plan (HANDOFF step 2a).

## A new module from a pack (2026-12-09, offline only)
`python3 core/tools/make_pack.py sdk/template LFO <out>` makes a pack for the SDK's example LFO (1.8 MB: libraries for both processors, its
screen entry `Packs/example-lfo.module.json`, 8 pictures, 1 rack-bar cell). Copied over the plugin folder it appears on the Modules page as a
new series, is installed and applied there, and after re-adding the plugin it is drawn in the rack, patched, heard, and saved by its id.
`modular/tests/pack_module_test.sh` checks all of that, then: 224 files with each field removed or replaced, 150 cut off or scribbled on,
100,000 opening brackets, 40 extra modules in 1, 4 and 12 series (stops at 64). None breaks the plugin or writes an unreadable skin.

Fixed on the way: the plugin's JSON reader could be run out of stack by deep nesting; a pack module that has gone keeps its place empty
instead of shifting the others; and **a plugin update no longer leaves the screen showing every module while the rack holds a chosen set**
(the skin is checked against `rackset.txt` at start; this also affected beta 1 without any pack). Whether MPC reads the skin after that check
on the very first load is not yet verified on a device.

Known limits: the Modules page has rows for four series (further ones are only under All); no thumbnail for a pack module; a pack is built
against one version of the plugin's screen and parameters, and nothing yet records or checks which.

## Still to prove or build for plan A
1. Done 2026-12-09 (above). Not judged by ear, and only for a short run: leave it in a project and play it. The trial pack is still in the
   plugin folder on the test Live III (`Packs/trial-arm64.so`); delete that folder to go back to the built-in 921.
2. **New** modules: done offline (above). Left: try it on the device, thumbnails, more series rows, a version stamp so a pack and a plugin
   that do not fit are refused.
3. Open-source Rack modules in a pack need the Rack stand-ins built into the pack.
4. Who builds packs: the project's CI from reviewed source only. A pack is native code inside MPC: a faulty one can crash it.
5. Download: catalog file with sizes and SHA-256, `x.new` then rename, from the Modules page.

Fall back to plan B if the cost per pack module (above) cannot be accepted.
