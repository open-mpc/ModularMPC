# Module packs: design, results and history

The aim: new modules reach users without a plugin release, and community modules can outnumber the built-in ones without costing CPU. **Plan A was chosen
and is built** (2026-12-09): each series is a pack, a library of real modules built against the plugin's headers, loaded from `<plugin folder>/Packs/`, and downloadable
from the Modules page. How to write and ship one: [`sdk/docs/PACKS.md`](../sdk/docs/PACKS.md). Why and how fast: [`sdk/docs/PERFORMANCE.md`](../sdk/docs/PERFORMANCE.md).
Plan B (modules bundled in plugin releases only, as Cardinal does) is no longer needed.

## What exists
- `core/src/cm/pack_abi.h`, `pack_export.h`: a pack exports `mpk_pack()`, a magic number, an ABI stamp (hash of the module headers + compiler) and a list of `cm::Entry`.
- `core/src/cm/pack_host.h`: loads `Packs/*-<arch>.so` (again after a download: only what is new), checks the stamp, makes and runs each module for a moment, quarantines a library that
  crashed while loading (`.failed`), refuses a replacement with other jacks.
- `core/src/pack_store.h`, `pack_modules.h`: the screen parts (`<id>.module.json`: layout, widgets, picker tiles, rack-bar cell, card picture, rank, default) merged into the store,
  checked field by field and against the screen stamp; `refresh()` keeps the skin on disk equal to the installed set (`rackset.txt`, else `skin.set`).
- `core/src/pack_download.h`: catalog, SHA-256, libcurl, a safe unpacker; the Modules page (`modules_ui.h`, `module_manager.h`) lists "Not downloaded" modules and Download queues them.
- `core/tools/make_pack.py` (a series -> folder overlay + `.mpk` + catalog entry), `make_catalog.py`, `build_registry.py`, `stamps.py`, `compose_set.cpp`; `packs/registry.json`;
  `.github/workflows/packs.yml` (CI builds community packs from source).
- Packs: `sys-100m` (19 modules) and `sys-55` (the 900 Series, 16) ship with the plugin; `basics-extra` (LFO, MIXER, NOISE from VCV Fundamental) and `200-series` (the 200 SERIES: 205, 207, 292, 281, 259, 266, 284, 291, 258) and `sd88me` (CARTESIAN) are download only. The plugin itself holds
  BASICS (MIDI-CV among them) and CV EXP.
- Tests: `modular/build.sh test` (the whole plugin with the packs; `pack_module_test.sh`: a new module, 259 damaged screen files, 70 extra modules in 1, 4 and 12 series, BASICS EXTRA's audio;
  `download_test.sh`: a series downloaded through the Modules page, what a pack file may not do, catalogs), `tests/packs/stress.sh` (15 broken or hostile libraries, 20,000 modules made and dropped,
  a million samples re-patched with up to 16 voices, four threads), all with address and undefined-behaviour checkers where they load packs.

## Publishing (automatic)
Merging a change to `packs/registry.json` is the approval. `.github/workflows/publish.yml` then, with `core/tools/publish_packs.py`:
1. **plan**: finds the latest plugin release, its two stamps, and which community packs the site lacks for it (`packs/<stamps>/sources.json` holds the commit each was built from);
2. **build**: builds each from its commit, for *that* plugin. Runs the pack's code, so it can only read;
3. **publish**: checks the result (only that pack, only those stamps, size, SHA-256, no id of another pack), adds it to the catalog on `gh-pages` beside the others. Never runs a pack's code;
4. **verify**: fetches the catalog and every pack from the site and fails if any is missing or different; warns if the released plugin looks for them at another address.

A new plugin release runs it too: every community pack is built again for the new plugin. By hand: the Actions page, "publish", Run workflow (a pack's name builds that one again).
A red run means something did not go live; packs that did build still do. `docs/site/publish.sh` (the site, and the project's own packs from `dist/packs`) keeps what CI has published.
To take a pack down: remove its entry from the registry **and** from `packs/<stamps>/catalog.json` on `gh-pages` (the workflow only adds).

**The repository's name is part of every installed plugin**: it downloads from `open-mpc.github.io/ModularMPC/`, and that address is case-sensitive. Beta 2 and beta 3 have
`modularmpc` in lower case, from before the repository was renamed: they cannot download (404) and need a newer plugin. Do not rename it again.

## Results (2026-12-09)
| Check | Result |
| --- | --- |
| Screen of the plugin with SYS-100M and the 900 Series as packs against the former all-in-one build | `TUI.json` identical, every picture identical (but the series colour dots), the parameter table identical |
| Cost of a pack's module (921, Live III) | 61.2 ns from a pack, 61.4 ns built in: **zero**. (The first design, a C interface, cost 95 ns more.) |
| Download on the Live III's processor (outside MPC, arm64 plugin and packs, a catalog served as a file) | passes: the plugin loads the pack, fetches the other series with the system's libcurl, checks it, applies it, and holds all 43 modules after a re-add |
| HTTPS fetch on the device | works (`libcurl` 8.7.1, the system's certificates) |
| A clean checkout (CI's situation) builds a pack with the same two stamps as the maintainers' build | yes; one dependency (pffft) had to be vendored, its Bitbucket host is gone |
| arm32 | builds; never run |
| Inside MPC | the earlier trial (a C-interface pack of the 921) ran in MPC on the Live III; the Rack-style packs have **not** yet been installed in MPC |

## Decisions and why
- **Rack's way**, not a C bridge: no cost, the plugin's code and the modules' are the same objects. The price is the stamp: packs are rebuilt when the headers or the compiler change. CI does it.
- **Built from source by the project**, never an author's binary: a pack is native code in MPC; a faulty one takes it down. (Cardinal goes further: no downloads at all. VCV's Library is the model for the route.)
- **A catalog per plugin build** (`<abi>-<screen>/catalog.json`): a plugin is only offered what it can load; old betas keep working.
- **Series that ship with the plugin are packs too**: one road, tested every build; they are marked `default` (installed without the user asking) and bundled in the release zip.
- **MIDI-CV, CV EXP and KEYS stay built in**: every series needs a keyboard.
- **The rack asks a module what it is** (`audioSink()`, `midiSink()`...) because `dynamic_cast` fails across libraries (in the device's C++ library it compares type objects by address).

## Known limits
- The Modules page has rows for four series (more only under All); a pack module's card picture appears after the skin is applied and the plugin re-added (it is in the skin, not drawn at run time).
- A pack library already loaded stays until MPC restarts, so an updated pack needs a restart.
- Pack modules in this process's list: the module's place numbers in the rack (`lay::kType`) are fixed when a plugin instance starts; a second instance started after Apply sees the new set.
- No signature on the catalog beyond HTTPS and the SHA-256 it holds (a compromised site could replace both). A signed catalog is the next step if the ecosystem grows.
