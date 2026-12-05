# SYSM-100 (was Centum-M) handoff (2026-12-05)

**2026-12-05: split into `../core` and this pack** (see `../core/README.md`). Older sections below name files at their old
places: `CentumPlugin.cpp` is now `core/src/rack_plugin.h`; `make_skin.py`, `draw.py`, `audit.py`, `preview_skin.py`,
`gen_presets.cpp`, `blender/`, `fonts/`, `preset_ui.h`, `xpl_presets.h`, `rack.h`, `module.h`, `midicv.h`, `output.h` are in `core/`.

## 2026-12-05 night 3: single modules, quieter scrolling in cable view, shorter tails (offline; copied to the Live III)
- User confirmed on the device: held buttons / CLEAR, the Q-Link banks, the new pages and bottom-row cables.
- Single versions of 112 / 121 / 130 (1.5 units), 132 / 165 (1 unit) and 140 (2: one envelope and the LFO), types `...S`, appended to
  the menu; the picker tile has DUAL and SINGLE caps. Saved states load by plain value, so older ones keep their modules.
- Default patch and the factory presets use singles where one half was used.
- Reported: a glitch in the sound when scrolling with CABLES on. Likely the burst of bead moves: each colour's pool is now shown and
  moved in 16-bead chunks as needed, paced at 2000 / s in bursts of 32. **Not verified on the device.**
- Plug tails shorter and nearly straight (`centum.plug`).
- 4286 widgets (was 3422), TUI.json 3.4 MB: watch the page load.

## 2026-12-05 night 2: user's round after the preset build (offline only; copied to the Live III)
- Interface redrawn in the synth's materials: SETTINGS / keyboard / picker are rendered panels with cream push caps and lamps
  (`./render.sh ui 48`, `./render.sh panels 48 strip ui_settings ui_keyboard ui_picker`). The bottom row's status line is gone and the
  rack bar is taller.
- Q-Links (`make_skin.qlink_layout()`): bank A = pitch / cutoff / resonance / ADSR, bank B = that section's modulation, C / D = the
  neighbouring sections; idle Q-Links are -1 in `lay::Bank`.
- MANUAL GATE: SW2 feeds Q1's base past the selector (140 p.8), so it works in every position (was EXT only). Held card buttons are
  now an `AbsoluteRotaryKnob` strip (a ResetOnGestureEnd button lets go at once on the device); CLEAR is counted for the same reason.
  A loaded patch's held buttons are released after the engine has seen them.
- Cables to the bottom row come down from above; the row's parts sit under full cables, with see-through tap areas on top.
- MIDI-CV card: CV / GATE / TRIG framed and tagged KYBD BUS.
- Presets: 33 (new folders Init, FM, Experimental).
- Device checks: held buttons, Q-Link banks, the new pages, the cables at the bottom.

## 2026-12-05 late: factory presets and the preset page (offline only)
- **Private:** `src/xpl_presets.h` and the preset files rest on the preview SDK (MPC preset files). Do not publish this repository or a
  release until Akai publishes that OS and SDK.
- 21 factory presets (`tools/factory_presets.h`, made by `tools/gen_presets.cpp` after the build, because a patch is also its cables):
  Init, Bass 3, Lead 3, Keys 3, Pad 3, FX 5, Sequence 2, Empty Rack. The host test loads each, checks cables, level and release.
- SETTINGS tab: eight saved presets a page, LOAD, SAVE (naming keyboard), DELETE (tap twice); `src/preset_ui.h`. Saved files go to
  the MPC's own `Plugin Presets/Instruments/<plugin folder>/`; copies in `Presets/` show in the MPC's picker after the next load.
- A loaded state now sets the modules first, then its cables (a module change used to be able to pull a loaded cable).
- Device checks: factory presets in the PRESET picker; save / load / delete; the labels redraw; Four Voices' CPU.

## 2026-12-05 later still: 165 CV law, lamps, wear, rendered plugs (offline only)
- 165: PORTAMENTO CV and the glide law now come from the schematic (docs/circuit.md): empty = 0 V; INITIAL 10 is 1 s unplugged, 5 s
  with 10 V there.
- Panel lamps are live: engine `Module::lamps()` -> view params `v<k>_l1..8` (pushed on change, every 100 ms), a lit overlay per lamp.
  130 / 121 green = signal, red = peak over +9.2 V (130 p.5; the 174's pair assumed alike). The 121's first lamp is green.
- Realism: patch plugs rendered in Blender (`./render.sh plugs 32`), paint wear on the panels (`centum.worn`), the faint square round
  knob shadows removed (`make_skin.unhaze`). Cable chains (CABLES view) are still drawn dots.
- Device checks: lamps follow (and cost nothing noticeable), plugs look right, page load with the added widgets.

## 2026-12-05 night: scrolling rack, bottom row, settings tab, Q-Link sections (built and offline-tested; not yet on a device)
User's answers to the mock-up: CABLES stays in the bottom row; polyphony moves to an expander; tapping the rack bar jumps; the row a
bit bigger; check every panel for clashes; Q-Links next.
- Rack: 24 slots in a row, each as wide as its module (half to four units; an empty slot is one unit); the screen shows 8 half-unit
  columns from `scroll`; cards may run off the right edge. No more "does not fit". `<` / `>` step one slot, the rack bar's cells jump,
  a plug held at a side scrolls. Cards are 562 px high, the bottom row 66.
- MIDI-CV is half width (one voice); new CV EXP (voices 2-4, MONO / POLY). OUTPUT left the menu: the bottom row has the output fader,
  L / R / MONO, limit lamp, keyboard CV / GATE / TRIG in / out, CABLES. MAP / CLEAR / BOTH-DRAG-TAP are on the SETTINGS tab.
- Q-Links: q01..q16 follow a module section (tap its heading; modules with 16 controls or fewer are one section; a new module takes
  them). Numbered badges and orange corners (XYPad pucks placed by the plugin) mark the controls; parameter names change with
  `audioMasterUpdateDisplay` on a focus change only. **Device checks:** does the Q-Link readout show the new names; do Q-Links turn
  them; do badges sit right; do cards cut off at the right edge draw correctly; load time and page speed (3257 widgets, 2501
  parameters, was 1384 / 1741).
- `tools/audit.py` checks every card's print against itself and the parts (0 clashes). Fixed on the way: the 132's +/-10V faders had
  no control widgets (same name as the jacks).
- Old patches do not carry over (parameter table changed).
- Still open: 165 PORTAMENTO CV law (below); realism; sharp photos of 131 / 132 / 182.

## 2026-12-05 later: panel markings (offline previews; installed on the Live III, not yet verified)
- Waveform / envelope symbols drawn (draw.GLYPHS), 5-way knobs in 30 deg steps, printed normal routes, brackets and boxed source tags
  (cards.py A / G / F items), copied from 1.jpg and the 172 photo (165 / 132 tags follow the schematics); module function in each
  header (2+ unit cards); fader caps now run exactly between the "0" and "10" ticks (they ran 6 mm long).
- Open: 165 PORTAMENTO CV law looks wrong (its empty jack is grounded in the 1983 schematic, so 0 V must equal unplugged; the model's
  5 V reference was assumed). The 191J strip's keyboard CV / GATE / TRIG in / out jacks belong in the new bottom row.
- Next: mock up the new screen (bottom row with output fader and nav, half-unit modules, one-card scrolling).

## 2026-12-05, after the user's device test of the flat cards
- Device verdict: size usable, tile picker and patching work, lighting OK, page response not bad.
- Fixed (offline tested only): full cables drawn behind knobs (now over the controls while CABLES / MAP / a lifted plug; knobs not
  touchable then; hidden param `pview` + a second touch pad); tails mixed with full cables (bead pool 128 per colour, no fallback).
- Renamed to SYSM-100 (uid CnM1 kept, folder "sd88me - VST - SYSM-100"; old folder moved aside on the Live III). The name is close
  to Roland's: revisit before publishing.
- Empty positions render as the open case (rails, black inside, supply wiring), 3 variants.
- Proposed, waiting for the user: half-unit widths (MIDI-CV one CV / gate pair, poly via an expander); a 191J-style bottom row with
  output (horizontal level fader, L / R / mono, limit LED) and navigation, CABLES / MAP / CLEAR / patching on a SETTINGS tab; scroll
  by one card per arrow; Q-Links following a tapped module section with outline and numbers (check the Q-Link readout names);
  realism: rendered plugs / cables, lit LEDs, case cheeks, paint wear, knob shadows. Mock up first.

Read `docs/DESIGN.md` first (design plus the device results so far). This file is the "next steps" snapshot.

## State

- Repo: `~/mpc-vst-system100m`; SYSM-100 lives in its `sysm-100/` folder (2026-12-05), and every path and command in this file is
  relative to that folder. Pushed to the **private** GitHub repo `sd88me/mpc-vst-system100m` (2026-12-05). Not to be made public
  (preview SDK material, name). `README.md` is the user manual; its pictures: `./tools/screenshots.sh`.
- Name: **Centum-M** (user, "for now"). Never "System-100M" or the Roland logo on panels or in names.
- Sources: `~/roms/roland/100m` (service notes, brochure, photos `1.jpg` case, `Roland-100M-172_hg.jpg`, `10.jpg`). Still
  missing sharp photos of 131, 132, 182.
- Test plugin **Patch Lab** (`spike/`, uid S1Lb, "sd88me - VST - Patch Lab") installed on the Live III (`/nvme/VST2 Plugins`).
  LOCAL ONLY: its skin uses the case photo with Roland marks: never commit `spike/skins` or publish the package.
  - Build: `cd spike && python3 tools/make_spike.py && python3 ~/mpc-plugin-builder-sdk-next/tools/build.py .`
  - Offline tests: `g++ -std=c++17 -fsanitize=address,undefined -I ~/mpc-plugin-builder-sdk-next/framework tests/gesture_test.cpp -o build/gesture_test -ldl && ./build/gesture_test build/native/patch-lab.so` (9/9 pass).
  - Install: `python3 ~/mpc-plugin-builder-sdk-next/tools/mpc_remote.py <device> --drive 1 --yes update "spike/build/sd88me - VST - Patch Lab"`,
    then the user removes and re-adds the plugin on its track (no MPC restart needed). Ask before any MPC restart.
  - Log: `/nvme/VST2 Plugins/sd88me - VST - Patch Lab/patchlab.log` (ssh; BusyBox, no `head -N`).
- User verdict 2026-12-04: patching **works** (BOTH gesture, snap at the finger, CASES edge flip). The user tests with a mouse
  through MPC's remote screen.

## Learned on the device (keep)

- XYPad: absolute position at touch-down, y = 0 at the bottom; `ResetOnGestureEnd/` on both handles = release. No timeouts.
- Keep plugin-driven parameter updates sparse: ~15,000/s plus `requestDisplayUpdate()` deadlocked MPC (restart needed); 3,000/s ran fine.

## 2026-12-05: realistic flat cards (user's decision)

User chose: the flat-card layout (tools/flat_mock.py mock-up) but in the realistic Blender look (100M print, parts, fonts).
- `tools/cards.py`: every module as a landscape card, 1-4 units (320 px each, 4 per page), mm coordinates at 4.6 px/mm, real
  part sizes; `--check` vs the engine passes. 131/132/182 content provisional (no sharp photos).
- `tools/make_skin.py` now builds from CARDS: 6 pages x 4 positions = 24 slots; view menu = Empty + types + Covered;
  1741 params, 1384 widgets. Font: Liberation Sans Bold (OFL, tools/fonts).
- Plugin: pages, card widths, `owner()` / `fits()` (refuses cards that do not fit, status notice), covered positions,
  picker redirect from a covered plate; default patch page 1 = 110 + OUTPUT, page 2 = MIDI-CV + 140.
  Host test 24/24 PASS (ASan). Engine tests unchanged (113 PASS).
- 2026-12-05 (offline): slider scales, top jack rows and several labels fixed so nothing overlaps; full re-render
  (`./render.sh all 48`), `./build.sh test` PASSED (engine 113, plugin host test under ASan), previews checked.
- Next: on the device, check page load, the tile picker, controls' size, cables, Q-Links per position.
- Still open: render plugs/tails in Blender; LED film strips driven by the plugin; a faint square around knob shadows;
  131 / 132 / 182 content provisional.

## Device feedback 2026-12-04 (user, Live III)

- Loads. FULL cables "work pretty good"; wanted an on / off toggle (done: CABLES button). The MenuOverlay picker opened empty (known:
  NOTES 2026-09-24; replaced by a drawn tile picker on `ui_open`). Lighting looked like direct sun (softened: sun 1.6, 28 deg, even
  fill 0.42). Controls far too small to use on the 7" screen: the rack's realistic panels are ~2.5 px/mm (a 21 mm knob is ~6 mm on
  the glass). Proposal waiting for the user: keep RACK for overview and patching; add a MODULE page per selected slot with custom
  landscape layouts (~80 px knobs, ~200 px fader travel, same rendered parts). A plain top/bottom split of a panel only reaches 2x
  and cuts through controls (mock-up build/zoom_110.png).

## Plugin 0.1.0 (2026-12-04): built, offline-tested, files on the Live III, not yet seen on the device

- `./build.sh test`: module dump -> `tools/panels.py --check` -> `tools/make_skin.py` (panel art, strips, TUI.json, src/params.h,
  src/layout.h) -> engine tests -> SDK build -> ASan host test (`tests/plugin_test.cpp`: default patch plays, drag and tap patching,
  output-to-output refused, module menu, view sync across cases, state into a second instance). All pass.
- uid CnM1, "sd88me - VST - Centum-M", 1702 parameters, 2377 widgets, TUI.json 1.8 MB, package 3.7 MB. Installed with
  `mpc_remote.py update`; a new plugin needs an MPC restart to be listed (ask the user first).
- Structure: 4 cases x 5 slots (s<nn>_module, s<nn>_c01..25: automatable); one RACK tab whose controls / jacks are bound to view
  parameters (v<k>_*) mirrored from the case on screen; module menu = tap the number plate (MenuOverlay on v<k>_module); Q-Links: one
  sub-page per slot (the validator warns "5 tab entries"; check on the device). Cables in the extra state ("centum1;a,b,colour;").
- Default patch: MIDI-CV, 110, 140, OUTPUT in case 1 (ENV-1 -> VCF MOD IN 2, which also opens the VCA; VCA OUT HIGH -> OUTPUT MONO).
- host_sim: teardown crashed until the module tables were made never-destroyed (static destructors at dlclose, as Jupe-6). Its random
  state round-trip flags view parameters (they are re-synced from the slots): expected.
- Watch on the device: page load time and responsiveness with 2377 widgets; the menu overlay; switch / stepped controls; CPU;
  the 131 / 132 / 182 panels are provisional (photos wanted).

## Engine (2026-12-04, offline only; started while the user was away)

`src/cm/` (header-only, AGPL-3.0, no MPC dependency yet): `m110.h` (+ `vco110.h`, `vcf110.h`), `m112.h`, `m121.h`, `m130.h`, `m140.h`, `m150.h` (shared: `parts.h`, `lfo140.h`), `midicv.h`, `output.h`,
`rack.h` (jack nets, patch order, 2x oversampling). Values and assumptions: `docs/circuit.md`.

    g++ -std=c++17 -O2 -I src tests/engine_test.cpp -o build/engine_test && ./build/engine_test      # all PASS
    g++ -std=c++17 -O2 -I src tests/vcf_dump.cpp -o build/vcf_dump && python3 tools/spice/vcf110_check.py   # -40 dB or better
    g++ -std=c++17 -O2 -I src tools/render.cpp -o build/render && ./build/render                      # build/*.wav

Open: CPU benched on both devices (docs/circuit.md; a 110+140 voice is 5-10 % of an A76, 22-34 % of the Force's A17), try a 1x ECO; the VCO is polyBLEP, not a solved
circuit; connect / add are not audio-thread safe;
no smoothing or state save yet. All modules in the service notes are in (2026-12-04): 110, 112, 121, 130, 131, 132, 140, 150, 165, 172, 173, 174, 182 (+ MIDI-CV,
OUTPUT); 113 offline checks pass. Values re-read from the notes (180 keyboard levels, 140 attack source, 150 ring gain); what is still
scaled or assumed is marked in docs/circuit.md (182 clock law, 172 sweeps, 174 Q range, 165 CV reference, 150 clock vs spec).
Next: the plugin itself (rack UI from Patch Lab).

## Cable looks: built, awaiting the user's verdict (2026-12-04)

Patch Lab now has one tab, RACK (two cases), with these keys: BOTH/DRAG/TAP, TAILS/FULL, MAP, LIFT, DEMO (hold: 12 cables on the
shown case plus one to the other), CLEAR (hold), CASE 1/2. Four cable colours (film strip height).

- TAILS: 32-direction drooping tails; 86 px frames x 143 = 12298 px strip.
- FULL: dot chains; each colour shares a pool of 112 XYPad pucks, newest cable first, spacing capped at 15 px; cables that do not
  fit keep tails. Redrawn on patch / case / view change, paced at 3000 pushes/s. Held cable: 32 pucks at ~15 Hz.
- MAP: panel dimmed behind all chains (works in TAILS or FULL).
- 1296 parameters, 744 widgets, about 4 MB package.

Offline (2026-12-04): gesture tests 12/12; a full redraw of the demo patch is about 900 pushes in 0.26 s; previews with
`python3 tools/preview.py build/view_full.txt out.png` (dumps written by the gesture test). Installed on the Live III with
`mpc_remote.py update`; **device not yet verified** (check the log says "1296 params"; if the old page shows, an MPC restart is
needed: ask first). Watch for: sluggish page redraws with 576 pucks, freezes, puck/jack alignment near the page edges.

Then pick one look and go on to the real plugin: 110 + MIDI-CV + OUTPUT end to end (DESIGN.md section 8 order).

## 2026-12-05 late: first look on the Live III

- User report (device): Q-Links 1-4 sat on Q-Link bank D. With `RowTopDown` the banks are the grid's rows from the top (A = Q-Links
  13-16), so `make_skin.qlink()` now puts q01-q04 on 13-16, q05-q08 on 9-12, and so on. Fix tested offline only.
- Asked for and done (offline): the bottom row painted near-black with the 191J's white rules, "KEY BOARD BUS", and a seam with a lit
  and shaded chamfer round every card (`make_skin.edged()`, no re-render needed).
- The yellow line in the bottom row is the status label: the section the Q-Links are on and the number of cables.
