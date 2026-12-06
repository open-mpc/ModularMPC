# ModularMPC: plan and handoff (updated 2026-12-06, late)

Start here to resume ModularMPC work. SYS-M100's own state and history: [`sysm-100/docs/HANDOFF.md`](../sysm-100/docs/HANDOFF.md).

## Where it stands (2026-12-06, late; head `adcf59f` + BASICS-without-mark, tile squares, `core/SIGNALS.md`)

Four plugins build from one core and pass their PC tests (`./build.sh test` in each; engine-test failures now stop the build):

| Plugin | Folder (uid) | What | On the Live III |
| --- | --- | --- | --- |
| SYS-M100 | `sysm-100/` (CnM1) | the 100M family, 21 types. **Renamed from SYSM-100 on 2026-12-06**: folder, uid and module ids `sysm100.*` unchanged | `adcf59f` build installed as `sd88me - VST - SYS-M100`; the old `SYSM-100` folder moved to `/nvme/sysm100-old/SYSM-100-before-rename` (user said delete); **MPC restart approved by the user, not yet done** |
| BASICS | `basics/` (MMBs) | KEYS, VCO, VCF, ADSR, VCA, CV OUT (Fundamental DSP, own panels) | `adcf59f` build; the build without the SD88ME mark (user: no logo or mark on BASICS) is to install |
| SYS-55 | `sys-55/` (Sy55) | the 900-series family, 17 types, 13 presets, Moog look | `adcf59f` build; the build with tile colour squares is to install |
| ModularMPC | `modular/` (MMPC) | all three families, paged picker, module-install groundwork | `adcf59f` build; rebuild being tested |

Old builds on the device: `/nvme/sysm100-old/` (SYS-M100 before module ids, and before the rename).

## Next, in order

1. **Finish the install round:** install the rebuilt BASICS, SYS-55 and ModularMPC (mpc_remote `update`), then the one approved
   MPC restart (it makes SYS-M100 appear under its new name). Projects using the old SYSM-100 may need the plugin picked again.
   Then the user's device check of everything below.
2. **To check on the device (built 2026-12-06, PC-tested and previewed only):**
   - Patch Mode: the CABLES switch is now PATCH (MAP folded in; a saved MAP opens as Patch Mode): full cables, controls locked,
     the panels dimmed but for each jack and its label (`dim_<type>.png` per card, `core/tools/make_skin.py dim_mask`).
   - Picking a jack (tap or drag) rings every free jack of the other direction (dashed, frame `kFrCan`); cable numbers sit on the
     plug's centre (a second cable on a jack: beside it).
   - Bottom row: LEVEL is a long horizontal fader again (882-1066 px), L / MONO and R moved right, the PATCH section narrow.
   - The SD88ME sand mark (four rings, `core/tools/brand/mark-large-cream.svg`) and a family sigil on the cards
     (`core/tools/brandmark.py`): SYS-M100 at the right end of the heading, SYS-55 bottom left by its number, BASICS none
     (user's choice). Sigils: SYS-M100 1:7, SYS-55 2:7, ModularMPC 3:7, added to the asset pack (`sd88me-assets` `d5987db`).
   - SYS-55 in the 900-series look (next section). Earlier, still unchecked: swipe to scroll, the solid cords and tags.
3. **SYS-55 look, follow-ups:** the user approved the mock-up; all 17 cards are drawn by `sys-55/tools/moog_look.py` from
   `sys-55/tools/cards.py` (re-laid out; widths after the originals: 911, 902, 911A, 912, 903A, 905, 995 half units; 907 one;
   914 one and a half). Standalone SYS-55 also has its own bottom row (walnut ends, aluminium rail), blank panels with "+ ADD",
   picker tiles (black, aluminium edge, a small type-colour square top right: user's request) and palette (black, orange,
   Roboto Condensed: `THEME_PALETTE`). Photos the cards follow: `sys-55/docs/ref/photos` (ignored; from the user's Downloads).
   Knob caps: the Maze knob (`~/mpc-vst-maze/vst/images/moog_knob_voice.png`, the user's OK; the origin of its 5-frame source
   is not recorded: check before publishing). Ideas: more 1:1 panel details per module (the 921's AUX outs and clamp level need
   engine work too), the 902's slide switch moving part on the device.
4. **Signals between families** (user agreed the plan; [`core/SIGNALS.md`](../core/SIGNALS.md)): volts everywhere, each family
   true to its original. To build: a REFERENCE choice (C2 / C4) on MIDI-CV and KEYS (BASICS' 0 V is C4, the hardware families'
   C2: two octaves apart today); jack kinds and tinted rings in Patch Mode; a converter module if a 1.2 V/oct family comes.
5. **Module install / remove** (groundwork `7517051`): store of per-module skin pieces (`modular/store/`), `compose_skin.py`
   (reference composer; its layers now include `dim`), runtime place table from `rackset.txt`, install test (now checks real
   sound). Next: the C++ composer (`core/src/skin_compose.h`) matching the Python one, writing TUI.json by tmp + rename with
   `rackset.txt` and `cells.png`; then the store page (rows, INSTALLED lamps, INSTALL / REMOVE, re-add prompt).
6. **SYS-55 engine:** sourced values in `sys-55/docs/circuit.md` (911 Emax 5.5 V and 902 exponential 12 dB/V from secondary
   sources only). Open: the 921 / 921A / 921B schematic pages (figs. 21-23) not read in full; the 921's AUX outputs and clamp level
   (sourced on modularsynthesis.com) not modelled; the 905 tank, the filter banks' Q assumed.
7. **CV OUT: testing postponed by the user ("mark cv out testing for later").** Built, on the device in BASICS / ModularMPC,
   never written to the port. When asked: the first measurement below.

## CV OUT (built 2026-12-06, PC-tested only)

`core/src/cm/cvout.h` (module), `core/src/cv_port.h` (sender), `core/tests/cv_test.cpp`, manual in
[`basics/README.md`](../basics/README.md). Four inputs; per channel PORT (off, 1-8) and MODE (CV 0-5 V, GATE, BIP = +2.5 V).
Sent from the plugin's worker thread (every 4 ms, on change) to MPC's `Private` rawmidi output as `BF 2n hi BF 2n+1 lo`
(14 bit; format and slot 0 from mpc-vst-plugins `docs/CV_OUTPUTS.md`). Nothing is opened until a port is chosen; released ports
and a closing plugin send 0 V. Tests catch the bytes with `MMPC_CV_SINK=<file>`.

- **Read on the Live III (read only, 2026-12-06):** `Private` is on card 0 (`III`); MPC's two write handles on `midiC0D0` have
  O_APPEND set (fdinfo flags `02406001`), so a second writer opening in append mode should be let in.
- **Not verified:** that our open succeeds on the device; anything at a jack. We have never written to the port, and it also
  carries MPC's panel traffic.
- **First measurement:** project saved, monitors down, nothing sensitive on the CV jacks. Add CV OUT, PORT 1, MODE BIP, nothing
  patched: expect about 2.5 V on one jack. Check the plugin's log (`cv: open: hw:...`), that pads, lights and screen behave, then
  walk PORT 2-8 for the slot-to-jack map; CV mode with a KEYS or ADSR source for range and linearity; GATE for timing.
  Never share a port with a CV track.
- **Afterwards:** record results (and the O_APPEND finding) in mpc-vst-plugins `docs/CV_OUTPUTS.md` and `docs/NOTES.md` by PR;
  not done yet. Then pitch calibration (1 V/oct into 0-5 V is about five octaves; the families' 0 V notes differ).

## Looks

- ModularMPC: the "studio" theme (`core/tools/studio.py`): near-black, crimson, Titillium Web, a colour per module type; each
  family's cards and picker tiles keep their family's look.
- BASICS: studio cards rendered in Blender (charcoal, small black screws), no SD88ME mark.
- SYS-M100: its rendered 100M look; the heading carries the sand mark and its sigil.
- SYS-55: the 900-series look drawn in 2D (`sys-55/tools/moog_look.py`; pack hooks `card_art`, `moving_frames`, `strip_art`,
  `blank_art`, `PICKER_TILE`, `THEME_PALETTE`, `PICK_TILE_H` in `core/tools/make_skin.py`).
- All: bottom row with the long LEVEL fader and PATCH; SETTINGS has PATCH MODE, PATCHING, CASE (clear), Q-LINKS NUMBERS.

## What it is

A repo of circuit-modelled modular synth families for MPC OS devices (local folder `~/ModularMPC`, private GitHub
`sd88me/ModularMPC`):

- **Family plugins:** each family is its own plugin and release, complete and fixed. The first is SYS-M100 (`sysm-100/`, after the
  Roland System 100M: 21 module types, presets, manual in its README).
- **ModularMPC:** one plugin whose rack mixes modules from every family, with an in-plugin store (like VCV Rack's library) to install
  and remove modules.

Name: the project and the combined plugin are **ModularMPC** (user's choice 2026-12-05; working title before: MPC-Rack).
Note: "MPC" is Akai's trademark; revisit before publishing.

## Rules (from the user; keep applying)

- Private: do not publish the repo or a release until Akai publishes MPC OS 3.11 and its SDK (`sysm-100/src/xpl_presets.h` and the
  preset files rest on the preview SDK), and the names are checked.
- No trademarks or logos in plugin names or panel art (hence "SYS-M100" and code names per family). Product names only to say what
  is modelled, in docs.
- Never commit Akai's stock skins, the Steinberg SDK, licensed fonts (OFL is fine) or reference photos (`sysm-100/docs/ref`,
  `sysm-100/spike/skins`).
- Keep the repo device-generic: no device addresses or serials. (One old commit of `sysm-100/docs/HANDOFF.md` still has the Live
  III's address; the user has not yet decided on a history rewrite and force-push.)
- Ask before every MPC restart (each approval is one-off). Updating a plugin and re-adding it on its track needs no restart.
- Device screenshots sparingly. Don't touch the user's projects.
- Every SD88ME plugin family gets its own sigil in `~/sd88me-assets` (that repo's standing rule; it is the public website, so
  names pushed there are public). BASICS carries no SD88ME mark or sigil (user, 2026-12-06).
- Commit trailers as the session instructs.

## Device results that shape the design (MPC Live III, 2026-12-05)

From `tests/widget-scale/` (details and table in its README):

| Finding | Consequence |
| --- | --- |
| Load and tab-switch time grow with the skin's widget count: 64 types (11k widgets) a few seconds slower to load, 1-2 s tab switch; 100 types (17k) about twice that | **At most 64 installed module types** (user's decision) |
| Changing what a screen column shows (enabling a different card) is snappy | Many types in the skin are fine at run time; only load and tab switch cost |
| Q-Links bound straight to a 66-step choice parameter did nothing; through plain 0-1 parameters (as SYS-M100's q01-q16) they work | Q-Links always drive float parameters |
| A plugin can download over HTTPS through the system `libcurl.so.4` (CA bundle `/etc/ssl/certs/ca-certificates.crt`), as the OpenMPC Plugin Manager does | In-plugin store is possible |
| A plugin can rewrite its own `Plugin Skins/` (files by `.new` + rename, TUI.json last); after remove and re-add MPC shows the new skin, **even images overwritten under the same name**; no restart | Install = rebuild the skin, then re-add |
| MPC decodes skin images into a RAM disk (`/var/volatile/tmp/filmstrips`, 3.9 GB, emptied only by a reboot or with MPC stopped); the 100-type load added 197 MB there; MPC's memory 402 MB -> ~1 GB | Watch skin image size; Gen1 devices have far less memory (not measured) |

Decision: **option 1** of the layout ideas: wide cards (3 and 4 units) start only on whole-unit columns (cuts their copies);
half, 1.5 and 2-unit cards anywhere. Grid-snapped panels and a focus view were declined for now.

## The design

- **Rack set:** up to 64 installed module types, chosen by the user from the catalog. The skin carries only these.
- **Store page** in the plugin (built like SYS-M100's preset page: rows, paging, filter buttons, lamps): browse by family and type
  (oscillators, filters, amplifiers, envelopes, modulators, utilities, sequencers, effects), install or remove modules or packs.
  Installing downloads art and layout, rebuilds the skin, and asks the user to re-add the plugin. Offline install from a zip on a
  drive too.
- **Downloads carry art and layout only** (panel PNGs, card layout, metadata). The DSP of every released family is compiled into
  ModularMPC; a new family's DSP means an ModularMPC update. Downloaded DSP libraries (VCV style: `dlopen` per pack) are a possible later
  step; they need a stable core ABI, builds per CPU, and signed/hashed downloads.
- **Fixed parameter table:** the same parameters whatever is installed. Module selectors sized for the maximum (menu = Empty + 64
  places + Covered), generic per-column controls sized for the largest card in any family (choose the bound now). Saved projects
  and automation stay valid across installs.
- **Stable module IDs** (`sysm100.110`, ...) in patches and presets, not menu positions. The plugin maps installed IDs to its 64
  places. A patch needing a missing module shows a "missing module" blank card offering to install it.
- **Catalog hosting** must be public (the repo is private): a public catalog site or release assets, after the 3.11 release.
- Family plugins (SYS-M100 ...) stay as they are: fixed type lists, exact panels, under the widget budget.

## Plan

1. **Split SYS-M100 into a core and a pack**, with no visible change to SYS-M100.
   - `core/`: rack (`rack.h`, cables, keyboard bus, oversampling), module base (`module.h`, `parts.h`), the plugin shell
     (patching, scrolling, Q-Links, presets, state), the skin builder (`make_skin.py` minus the module data), Blender renders,
     preview/audit tools.
   - `packs/sysm100/` (or keep `sysm-100/`): module headers, `cards.py`, Q-Link layouts, factory presets, renders' inputs.
   - Done when `./build.sh test` in `sysm-100/` still passes and the built plugin is byte-for-byte the same skin.
2. **Fixed IDs and parameter table in the core.** Module registry with ID, family, type, width, description (one place, feeding
   the picker filters, Q-Links and docs). State format with IDs (keep loading SYS-M100's existing saves: map old menu indices to
   IDs). "Missing module" card. Option 1 placement rule.
3. **ModularMPC plugin from local packs.** Builds from the core with every pack's DSP; a rack-set file in its folder; the plugin
   rebuilds its skin from per-module fragments (card widgets with placeholders for column and place, plus images). The skin
   generator must therefore run on the device, in C++ (or from pre-made per-module JSON fragments merged by the plugin). Test
   with SYS-M100's modules only.
4. **Store page and downloads.** Catalog JSON (modules, packs, files, sha256), download with resume and hash check (reuse the Plugin
   Manager's approach), install / remove, re-add prompt. A small test catalog first.
5. **Second family** (a code-named pack after another maker's modular), so racks can mix.

## Done so far

- Steps 1 and 2: `core/` + packs ([`core/README.md`](../core/README.md)); module registry with ids, saves by id (older SYS-M100
  saves map over), Missing module, the 64-place rack profile.
- VCV support (user's decision): polyphonic cables, 1x rate for self-anti-aliasing modules, `MidiPoly`, `cm/hosted.h` +
  `core/rack-compat/`, the BASICS pack.
- Step 3 parts 1 and 2: [`modular/`](../modular/README.md) with both packs compiled in, paged picker with family and type filters,
  both factory banks. About 4,300 widgets, TUI.json 3.4 MB.

## VCV Rack modules as packs (tested 2026-12-05)

Question from the user: build our own ecosystem, or use VCV Rack's? Proposed answer: **our own core, plus a shim so open-source
Rack modules can be packs**. Rack itself cannot be the host: MPC skins cannot draw its panels, and its library ships no ARM
Linux builds. [`tests/rack-shim/`](../tests/rack-shim/README.md) built Fundamental's VCO, VCF, ADSR and VCA-1 unchanged (DSP)
with a ~40-line shim and ran them in SYS-M100's rack on the Live III and the Force: CPU about the same as our models (16.9 % vs
18.2 % of an A76 for 4 voices; 83 % vs 66 % of the Force's A17).

- Panels are ours to draw: Fundamental's panel design is CC BY-NC-ND (no derivatives), so cards cannot be rendered from its
  SVGs. Other packs need a per-pack check. No "VCV" in names.
- Each pack still needs: a card layout (control and jack positions can be read from its widget code), descriptions, Q-Links.
- Core questions it raises (settle in plan step 2): polyphonic cables; per-module sample rate (these could run at 48 kHz).
- Licences: Rack and Fundamental code GPL-3; an ModularMPC with them stays AGPL-3 / GPL-3 compatible and must ship source.
- Decided: it is part of the plan (above).

Open questions for the user: catalog hosting; whether ModularMPC is also built for Gen1 (memory); which family comes second; the
history rewrite for the old device address.

## Open questions for the user

Catalog hosting; whether ModularMPC is also built for Gen1 (memory); which family comes second; the history rewrite that removes
an old device address from one old commit; the name ("MPC" is Akai's mark). Commit `053c9f2` carries a wrong co-author model name
(left as is).

## Where things are

| Path | What |
| --- | --- |
| `core/`, `sysm-100/`, `basics/`, `sys-55/`, `modular/` | core and the four plugins; each plugin has `build.sh test`, `render.sh` (SYS-55's cards need none) and a README |
| `core/SIGNALS.md` | how families' cables agree (volts, pitch, gates, where 0 V is) |
| `tests/rack-shim/` | VCV Fundamental modules in SYS-M100's rack: CPU benchmark |
| `tests/widget-scale/` | the scale and install tests (targets commit `262e32a`; test plugin uid `S1Lb`, safe to overwrite) |
| `docs/HANDOFF.md` | this file |

## Working notes

- Build: `cd <plugin> && ./build.sh test` (BASICS and ModularMPC output under `build/stage/pack/build/`). Together they can pass
  10 minutes: run one at a time or in the background. Run the VCV pack's source fetch first on a new checkout
  (`core/rack-compat/fetch.sh`).
- Preview without a device: `./build/plugin_test <so> build/rack.txt` writes screen dumps (`.2` the other end of the rack,
  `.3` BASICS' CV OUT); then `PACK=$PWD python3 ../core/tools/preview_skin.py build/rack.txt build/rack.png 0`.
- `render.sh` needs a first build (for `build/modules.txt`). `render.sh parts` needs 48 samples: a low count overwrites the good
  parts. SYS-M100's skin should stay identical after theme work (`diff -rq` its `skins/`).
- Install: SDK at `~/mpc-plugin-builder-sdk-next`;
  `python3 $SDK/tools/mpc_remote.py <device> --drive 1 --yes update "<plugin folder>" ...`, then remove and re-add on the track.
  The device's address is in the agent's local notes, not here. On 2026-12-06 the Live III refused the SSH key (publickey only,
  no password login) until the user sorted it on the device; the cause is unknown.
- Device shell is BusyBox (no `head -N`). `/tmp` on the PC is a small tmpfs: don't copy build trees there.
- The SDK's `host_sim test` reports state round-trip failures for screen parameters (known, all three).
