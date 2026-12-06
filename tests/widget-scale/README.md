# Widget-scale test

> Written against SYS-M100 as of commit 262e32a. The skin's module menus changed in plan step 2 (Missing choice), so its
> `make_skin.py` needs updating before it is run on a newer build.

How big can a combined plugin's skin get on a device? This takes SYS-M100's built skin and clones its per-type widgets up to N
module types (default 64), each new type with its own copy of the card art. The plugin has SYS-M100's parameters but makes no
sound. It installs into the old **Patch Lab** slot (uid `S1Lb`), which the test device already lists, so it needs no MPC restart.

```sh
(cd ../../sysm-100 && ./build.sh)                  # the skin it starts from
python3 make_skin.py 64                            # skins/ and src/scale.h
python3 $SDK/tools/build.py .                      # build/sd88me - VST - Patch Lab
python3 $SDK/tools/mpc_remote.py <device> --drive <n> --yes update "build/sd88me - VST - Patch Lab"
```

On the device: add **Patch Lab** to a track, time how long the page takes to appear, then turn Q-Links 1-8 (banks A and B) to
step each screen column through the types (they drive q01-q08, as SYS-M100's Q-Links do; bound straight to the 66-step
choice parameters, the first test's Q-Links did nothing). `scaletest.log` in the plugin folder logs each change.

| Types | Rack widgets | TUI.json | Package | Result on a device |
| --- | --- | --- | --- | --- |
| 21 (SYS-M100 today) | 4,286 | 3.4 MB | 21 MB | loads, fine (MPC Live III) |
| 64 | 11,123 | 8.6 MB | 37 MB | loads a few seconds slower than SYS-M100; SETTINGS tab switch lags 1-2 s; memory +1 MB (Live III, 2026-12-05) |
| 100 | 16,935 | 13.0 MB | 52 MB | load and tab switch about twice the 64-type times; Q-Link module changes snappy; MPC's memory 402 MB -> about 1 GB (peak 1.2 GB) (Live III, 2026-12-05) |

The 64-type run showed no memory change in the same log; recheck before relying on either memory figure.

Reading: load and tab-switch time grow with the widget count; switching what a column shows costs almost nothing.

## Install test (2026-12-05, MPC Live III, no restart)

Version 0.0.4: the plugin ships with 21 types in a menu of 64 and a `staged/` set (30 types). While loaded it downloads
`https://open-mpc.github.io/catalog.json` through the system libcurl at 5 s and copies `staged/` into its own `Plugin Skins/`
at 20 s (each file by `.new` + rename, TUI.json last).
- Download from inside the plugin: works (6 MB in 0.86 s).
- After remove and re-add, the rebuilt skin shows, **including an image overwritten under its own name** (the bottom row's stamp):
  MPC re-reads changed skin files, so installs need no new file names and no restart.
- Positions past the installed types draw blank (black), as expected.
