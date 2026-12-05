# Widget-scale test

How big can a combined plugin's skin get on a device? This takes SYSM-100's built skin and clones its per-type widgets up to N
module types (default 64), each new type with its own copy of the card art. The plugin has SYSM-100's parameters but makes no
sound. It installs into the old **Patch Lab** slot (uid `S1Lb`), which the test device already lists, so it needs no MPC restart.

```sh
(cd ../../sysm-100 && ./build.sh)                  # the skin it starts from
python3 make_skin.py 64                            # skins/ and src/scale.h
python3 $SDK/tools/build.py .                      # build/sd88me - VST - Patch Lab
python3 $SDK/tools/mpc_remote.py <device> --drive <n> --yes update "build/sd88me - VST - Patch Lab"
```

On the device: add **Patch Lab** to a track, time how long the page takes to appear, then turn Q-Links 1-8 (banks A and B) to
step each screen column through the types. `scaletest.log` in the plugin folder logs each change.

| Types | Rack widgets | TUI.json | Package | Result on a device |
| --- | --- | --- | --- | --- |
| 21 (SYSM-100 today) | 4,286 | 3.4 MB | 21 MB | loads, fine (MPC Live III) |
| 64 | 11,123 | 8.6 MB | 37 MB | waiting for the test |
