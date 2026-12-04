# Centum-M handoff (2026-12-04)

Read `docs/DESIGN.md` first (design plus the device results so far). This file is the "next steps" snapshot.

## State

- Repo: `~/mpc-vst-system100m` (local git only, not on GitHub; GitHub name later `mpc-vst-centum-m`, after the user OKs publishing).
- Name: **Centum-M** (user, "for now"). Never "System-100M" or the Roland logo on panels or in names.
- Sources: `~/roms/roland/100m` (service notes, brochure, photos `1.jpg` case, `Roland-100M-172_hg.jpg`, `10.jpg`). Still
  missing sharp photos of 131, 132, 182.
- Test plugin **Patch Lab** (`spike/`, uid S1Lb, "sd88me - VST - Patch Lab") installed on the Live III (`/nvme/VST2 Plugins`).
  LOCAL ONLY: its skin uses the case photo with Roland marks: never commit `spike/skins` or publish the package.
  - Build: `cd spike && python3 tools/make_spike.py && python3 ~/mpc-plugin-builder-sdk-next/tools/build.py .`
  - Offline tests: `g++ -std=c++17 -fsanitize=address,undefined -I ~/mpc-plugin-builder-sdk-next/framework tests/gesture_test.cpp -o build/gesture_test -ldl && ./build/gesture_test build/native/patch-lab.so` (9/9 pass).
  - Install: `python3 ~/mpc-plugin-builder-sdk-next/tools/mpc_remote.py <device address> --drive 1 --yes update "spike/build/sd88me - VST - Patch Lab"`,
    then the user removes and re-adds the plugin on its track (no MPC restart needed). Ask before any MPC restart.
  - Log: `/nvme/VST2 Plugins/sd88me - VST - Patch Lab/patchlab.log` (ssh; BusyBox, no `head -N`).
- User verdict 2026-12-04: patching **works** (BOTH gesture, snap at the finger, CASES edge flip). The user tests with a mouse
  through MPC's remote screen.

## Learned on the device (keep)

- XYPad: absolute position at touch-down, y = 0 at the bottom; `ResetOnGestureEnd/` on both handles = release. No timeouts.
- Keep plugin-driven parameter updates sparse: ~15,000/s plus `requestDisplayUpdate()` deadlocked MPC (restart needed); 3,000/s ran fine.

## Next: cable looks (user approved testing options 1, 2 and 4)

The user dislikes the short 8-direction tails. Build into Patch Lab so they can be compared (a CABLES setting):

1. **Exact tails:** 32 directions (error < 6°), longer, slightly drooping. Film strip size: keep each strip under ~8k px tall
   (split per colour, or smaller boxes).
2. **Full cables as dot chains, redrawn only on patch / case / module change** (not continuously): ~40 overlapping pucks per
   cable, cap ~12 full cables per case (about 960 params, 480 XYPads); over the cap fall back to option 1. During a drag, draw
   only the held cable, throttled to ~15 Hz. Measure push bursts in the log and watch for any freeze.
4. **Cable-map view:** a button that dims the panel and shows all cables as dot chains; the normal view shows plugs and tails.

Then show the user, pick one, and go on to the real plugin: 110 + MIDI-CV + OUTPUT end to end (DESIGN.md section 8 order).
