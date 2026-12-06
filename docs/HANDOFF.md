# ModularMPC: plan and handoff (updated 2026-12-07)

Start here to resume ModularMPC work. SYS-M100's own state and history: [`sysm-100/docs/HANDOFF.md`](../sysm-100/docs/HANDOFF.md).

## Where it stands (2026-12-07, head `fb9f423` + the Patch Mode ring colours)

Four plugins build from one core and pass their PC tests (`./build.sh test` in each; engine-test failures stop the build). The UI
is shared source: cards and `core/` feed every plugin's generated `layout.h` and skin, so **a UI change reaches a plugin only when
it is rebuilt: rebuild and test all four, and commit the regenerated `*/src/layout.h`, `params.h` and `modular/store/store.json`
together.** (A repo check that fails on a stale generated file is a small to-do.)

| Plugin | Folder (uid) | What | On the Live III |
| --- | --- | --- | --- |
| SYS-M100 | `sysm-100/` (CnM1) | the 100M family, 21 types. Renamed from SYSM-100 on 2026-12-06 (folder, uid and module ids `sysm100.*` unchanged) | installed as `sd88me - VST - SYS-M100`; MPC restarted 2026-12-07, so the new name shows. Old builds: `/nvme/sysm100-old/` |
| BASICS | `basics/` (MMBs) | KEYS, VCO, VCF, ADSR, VCA, CV OUT (Fundamental DSP, own panels), no SD88ME mark | installed |
| SYS-55 | `sys-55/` (Sy55) | the 900-series family, 17 types, 13 presets, Moog look | installed |
| ModularMPC | `modular/` (MMPC) | all three families, paged picker, module-install groundwork. **Manufacturer / author is now OpenMPC** (user, 2026-12-07: a community plugin system under OpenMPC; the family plugins stay sd88me). Folder `OpenMPC - VST - ModularMPC` | the old `sd88me - VST - ModularMPC` is installed; the renamed build is to install, remove the old folder (same uid), restart MPC (ask), re-add |

Done 2026-12-06 / 07 (all on the device, user: "looks ok"):
- Patch Mode (was CABLES + MAP): controls locked, panels dimmed but for the jacks and their labels; cables are a plug and a numbered
  tag only (**no tails**, user's request 2026-12-07); dashed rings on the free jacks a picked jack can go to, **ringed in the colour
  the new cable will have** (the picked jack's own ring too: frames `kFrSel + colour`, `kFrCan + colour`).
- Cable numbers sit on the plug's centre. The skin's XYPad keeps the whole 20 x 16 px tag inside the page (centre travels
  10 / 8 px in from the edges): `updateTags` undoes it (measured on the Live III, 2026-12-07; the SYS-M100 plugin test does the same).
- **SYS-55 readability floor** (user: SYS-55 was too small; SYS-M100 is the minimum): knobs at least 13 mm, text at least 2 mm
  (renderer floors in `moog_look.py`). Re-laid out: 902, 911, 995, 911A and MIDI-CV are one unit, 907 one and a half, 914 two, 960
  four and a half. SYS-M100's knobs average 17 mm, SYS-55's were 10 mm: same page scale (4.6 px/mm) in both.
- **REFERENCE** switch (0 V = C2 or C4) on SYS-M100 and SYS-55 MIDI-CV (default C2) and BASICS KEYS (default C4); new last control
  of each module, so saved projects keep loading. Plan: `core/SIGNALS.md`. Not yet done from that plan: tell the user which
  reference a family uses on its picker tile and manual; presets that mix families set the reference.
- Bottom row: long LEVEL fader, narrow PATCH; SD88ME sand mark and sigils on cards (BASICS none); colour squares on SYS-55 tiles.

Known, not ours: tapping a knob can raise MPC's own large value overlay (`v1_c01 0.394`); it has no close control and tapping
outside did not close it for the user. Find what triggers it before deciding anything.

Device notes: the Live III's remote server is on port 6720 (`ssh -L 6721:127.0.0.1:6720`, JSON-RPC `tools/call`; `screenshot`,
`tap`, `press_button` with `name`); `tools/screenshot.sh` of mpc-vst-plugins fails on the aarch64 Live III (it builds an armv7 grabber).

## Remaining plan, in order

1. **MODULES tab (the module manager)** - the main thing left; design below. It needs the C++ skin composer first (step 2).
2. **C++ skin composer** (`core/src/skin_compose.h`, matching `core/tools/compose_skin.py`): writes TUI.json by tmp + rename with
   `rackset.txt` and `cells.png`, TUI.json last; install = rebuild skin, then the user re-adds the plugin. Test: the existing
   `modular/tests/install_test.cpp` (real sound after install), plus a byte comparison with the Python composer.
3. **Signals follow-ups** (`core/SIGNALS.md`): REFERENCE named on tiles and manuals; family presets set it; jack kinds and tinted
   rings in Patch Mode (never refusing a cable); a converter module if a 1.2 V/oct family comes.
4. **Repo check for stale generated files** (rebuild all four, fail if `git diff` shows layout/params/store changes).
5. **SYS-55 engine**: sourced values in `sys-55/docs/circuit.md` (911 Emax 5.5 V and 902 exponential 12 dB/V from secondary sources
   only). Open: the 921 / 921A / 921B schematic pages (figs. 21-23) not read in full; the 921's AUX outputs and clamp level not
   modelled; the 905 tank and the filter banks' Q assumed. Also 1:1 panel details per module (slide switch moving part on the 902).
6. **CV OUT testing: postponed by the user.** First measurement below. Then pitch calibration (1 V/oct into 0-5 V is about five octaves).
7. **Second family** (a code-named pack, so racks can mix; user to choose which). A Buchla-style one needs the converter (step 3).
8. **UI refresh and rack features** (user, 2026-12-07; plan in "UI and rack features" below). Order: the shared UI kit, then
   the Modules page, then the features. SYS-55's own theme design is **parked** (user: leave it for now).
9. **ModularMPC website** (user's request 2026-12-07): a static site with a listing of every available module, a full manual with
   screenshots, and a features page with screenshots; design below. Built privately; published only with the rest (step 9).
10. **Before any public step** (all waiting on Akai's 3.11 and SDK): catalog hosting (public); names and the "MPC" trademark
   check; Gen1 devices (memory: not measured); the history rewrite for one old commit with a device address; knob-cap source
   (the Maze knob's 5-frame origin is unrecorded: check before publishing); a licence check per pack (Fundamental's panel art is
   CC BY-NC-ND: ours are our own drawings).

## UI and rack features (user's request 2026-12-07; ideas mine, all wanted: "plan all of those ideas for ModularMPC and the system plugins")

**Scope.** "Plugins" = ModularMPC and the family plugins (SYS-M100, SYS-55, BASICS). Each takes what fits; the family plugins keep their
fixed module lists, so the MODULES tab is ModularMPC only. SYS-55's own palette and look for these pages is **parked**; until it
is taken up SYS-55 keeps its present pages (the mock-up of a black / orange SYS-55 SETTINGS and picker is in the session notes only).

**UI kit** (shared by all four plugins, each in its palette; mock-ups approved in outline 2026-12-07, "same across the whole
plugin"): cards with hairline borders and rounded corners instead of the heavy rule; a header with a short accent tick, the title
and the plugin's name; two text levels (SemiBold name, Regular grey detail, sentence case); toggles, segmented controls, outlined
and primary buttons; the accent colour only for what is active; rows 48 px, tap targets at least 44 px, the whole row tappable.
Applies to SETTINGS, the naming keyboard, the module picker and (ModularMPC) MODULES. Needs: Titillium Web Regular and SemiBold
in `core/tools/fonts` (SIL OFL; fetched 2026-12-07 from the Google Fonts repository, licence file still to add), kit functions in
`core/tools/studio.py` driven by `THEME_PALETTE`, preview with `preview_skin.py`. The skin's widget budget is the limit: rows and
controls are reused, not added.

**Modules page: layout options** (drawn 2026-12-07, none chosen yet; all share the header, the allowance strip and the queue):
- **A. Three columns** (family and kind filters, list, allowance and queue panel): the densest; best for a catalog of 60+.
- **B. Card grid with thumbnails and a basket bar:** a small drawing of each card (heading colour, knob and jack dots), search, family
  and kind chips; browsing is visual; shows about 16 modules a page; no room for descriptions.
- **C. List with a detail pane:** compact list on the left; the right shows the selected module's card preview, controls, inputs,
  outputs, how many are in the rack, skin cost, a manual blurb and Install / Remove; the allowance sits in a strip on top.
  Reads best for choosing; one tap more per module.
- **D. Shelves** (store front): a starter-pack banner, then rows by use (Installed, Oscillators, New and updated) with "See all";
  good for discovery and packs, weak for finding a known module (so it needs search).
- Likely best: C's list and detail with B's thumbnail in the pane and a search box, and D's pack banner on top when packs exist.
  The user decides.

**Rack features** (each for ModularMPC and the family plugins unless noted):
1. **Signal probe.** In Patch Mode, tapping a jack or a cable number shows, in the header, the cable's source and destination, its
   live voltage and a small scope trace. Needs: a lock-free tap of the jack's last block (max/min and a decimated trace) in
   `core`, read by the UI thread; header widgets (a handful, reused for every probe); test = a known oscillator output reads its
   voltage and shape. Moderate work; the most useful of the set.
2. **Undo and redo for patching.** Two buttons in the header or bottom row; a history of cable changes (add, remove, move) kept in
   the plugin (not saved with the project); a limit of 50 steps. Cheap: the cable list is a plain list (`cables_`); every change
   already goes through `connect` / `lift` / `release`, so history is recorded there. Test in `plugin_test`.
3. **Preset list that scales:** search and family filter, a star for favourites (stored beside the presets, never in factory
   files), a "recent" group, split Save (overwrite or save as new). Builds on the existing preset page (`core/src/preset_ui.h`).
4. **Picker with context:** a Recent and Favourites row above the grid, a card thumbnail and jack / control counts for the selected
   tile, a badge for how many of that module the rack holds, search (ModularMPC, 60+ modules). The thumbnails come from the card
   images the build already writes; the same thumbnails serve the Modules page and the website.
5. **CPU readout:** a rack CPU meter in the header and a flame on a module that costs a lot (a per-module timing in `core`,
   averaged, never on the audio thread's critical path beyond two clock reads per module). Needs a calibration against the
   host's own meter on the Live III and the Force.
6. **Empty states with a first step:** an empty rack offers "Add a module" and three starter patches (a basic voice, FM, a sequenced
   bass), built from presets; empty Modules lists say why and what to do.
7. **Touch sizing:** part of the UI kit (above): 44 px minimum, 48 px rows, the whole row a target.
8. **Cable tidy-up:** colour cables by signal type (audio, CV, gate) as an option, and fade the cables not touching the module being
   handled. Needs the jack-kind tags from `core/SIGNALS.md` ("Showing what a jack is"); the cable colours today cycle by number.

**Order:** UI kit and the Modules page first (they set the look and the manager's UI), then 2 (cheap), 1, 4, 3, 6, 8, 5. The family
plugins get the kit and 1 to 6 once ModularMPC has them (same `core`); 8 waits for the jack tags.

## The MODULES tab (the user asked for it 2026-12-07: browse, download, how many left of the allowance; the layout below is my proposal, not yet agreed; not built)

A third tab beside RACK and SETTINGS: browse, install, remove, and see what is left of the allowance.

**Allowance.** At most 64 installed module types (device finding: load and tab-switch time grow with widget count). A meter
across the top: `37 of 64 module types installed - 27 free`, a bar, and a second line for the skin's size in the RAM disk
(`/var/volatile/tmp/filmstrips`; MPC's memory climbed 400 MB to 1 GB at 100 types) so the user sees both limits. Installing past 64
is refused with the reason and a suggestion to remove one. Counted by type, not by instance: five VCOs in a rack cost one.

**Layout** (1280 x 628, like the preset page):
- Left (about 300 px): filters. FAMILY (All, SYS-M100, SYS-55, BASICS, ...), KIND (oscillators, filters, amplifiers, envelopes,
  modulators, utilities, sequencers, effects, keyboard), STATE (All, Installed, Available, Update), and a search/keyboard button
  (reuse the naming keyboard).
- Centre: the list, rows of about 46 px with a family colour square (as the picker tiles), the name and one-line description, the
  width in units, the size, a lamp (INSTALLED, UPDATE, IN USE), and one button: INSTALL / REMOVE / UPDATE. Paged with the arrow
  buttons (as presets). A tap on a row opens its detail strip: a thumbnail of the card, jacks and controls, manual text, files.
- Right (about 260 px): the allowance meter, then queue and status: what is downloading (bytes, progress), what will be applied,
  and one APPLY button. Banner: "Re-add ModularMPC on its track to see the new modules" with the reason (MPC reads skins when the
  plugin is added).
- Packs: a row can be a pack (a family, or "Essentials: KEYS, VCO, VCF, ADSR, VCA, OUT"), with INSTALL ALL and a count that
  says how many of its modules are free to add against the allowance.

**Behaviour.**
- Browse needs the network only for the catalog (a small JSON, cached; the last copy works offline). Install downloads art and
  layout only (panel PNGs, card layout, metadata, sha256 per file); DSP of every released family is in the plugin, so installing is
  a skin rebuild. A module of a new family needs a plugin update first: its row says so and offers no button.
- A queue, then APPLY: several changes cost one skin rebuild and one re-add. APPLY is disabled while a download runs.
- Removing a module that is in the current rack or a saved patch is allowed; the card becomes a "missing module" blank offering
  to install it again (already built). IN USE shows on the row for the current rack.
- Offline install from a zip on a drive (FROM DRIVE button), same files and hashes.
- Failure rules: a download writes `x.new`, checks the hash, then renames; the old skin stays until the new one is complete;
  TUI.json is renamed last; an interrupted apply leaves the old rack working.
- Network: HTTPS through the system `libcurl.so.4` with `/etc/ssl/certs/ca-certificates.crt` (device-verified 2026-12-05, as the
  OpenMPC Plugin Manager does); worker thread, never the audio thread; resume on failure.

**Build order for the tab.**
1. C++ composer + install/remove with a local folder as the "catalog" (no network), allowance counted and enforced. Test offline
   (`install_test`), then on the device.
2. The tab itself: filters, list, detail strip, meter, queue/APPLY, banner; same widget pattern as the preset page; watch the
   widget budget (the tab adds rows, not types). Preview offline with `preview_skin.py`.
3. Catalog JSON schema, test catalog on a local web server, download + hash + resume (reuse the Plugin Manager's approach).
4. Public catalog hosting after 3.11; signed or hashed catalog; update checks.

Open for the user: whether UPDATE should be automatic or manual; whether packs count against the allowance as their modules (yes
in this design); whether the tab also lists family plugins' own modules (SYS-M100 and SYS-55 are fixed lists, so no).

## The website (user's request 2026-12-07; the plan below is my proposal; not built)

Three parts, one static site, generated from data the repo already has so it cannot drift from the plugins:
- **Modules listing:** every module of every family: card picture, name, family, kind, width, one-line description, jacks and
  controls, the sound examples where we have them, whether it is in a family plugin, in ModularMPC's store, or both. Filters like
  the MODULES tab's. Generated from the module registry (ids, families, kinds, descriptions in one place, see `core/README.md`)
  and the catalog JSON the store will use, so the site and the store list the same thing.
- **Manual:** one page per family (SYS-M100, SYS-55, BASICS, ModularMPC itself) plus the shared parts: the rack and scrolling,
  Patch Mode and cable numbers, the bottom row, Q-Links and their badges, presets, the SETTINGS and MODULES tabs, signal levels
  (`core/SIGNALS.md`), CV OUT. Module pages come from each family's README / `docs/circuit.md` (what is modelled, sourced values,
  what is not) so manual text is written once. Every control and jack gets a labelled picture.
- **Features page:** the headline features with a screenshot each: mixed families in one rack, Patch Mode with numbered cables and
  coloured rings, the module store and allowance, 64 types, polyphonic cables, presets, the family looks.

**Screenshots without the device** (device screenshots stay sparing): the offline skin preview (`core/tools/preview_skin.py`,
plugin test screen dumps) renders any rack to a PNG, and the cards are files already (`build/.../Plugin Skins/card_*.png`,
`dim_*.png` for Patch Mode). A script builds a fixed set of named racks (one per manual page and feature) and writes the images,
so they are regenerated with each release. A few real device photos or screenshots (the user's call) for the features page.

**Build:** a small static generator in `docs/site/` (Python, templates, no framework) that reads the registry, READMEs and the
catalog and writes plain HTML; the site's own look follows the plugins' (near-black, crimson, Titillium Web). Same rules as the
plugins: no trademarks or logos in names (product names only to say what a family is modelled on, in text), no reference photos,
no stock skins or fonts that are not OFL; each family has its own sigil from `~/sd88me-assets` (that repo is the public website, so
names pushed there are public). Keep the repo device-generic: no addresses.

**Demo GIFs** (user: a hybrid, 2026-12-07). No `ffmpeg` on this machine; PIL writes the GIFs. (1) Scripted demos built offline for most
features: a plugin test drives the real parameters step by step, `preview_skin.py` renders each state, PIL adds a tap highlight and
assembles the GIF (regenerated each release). (2) Real captures for what needs the real feel (dragging a plug, the Modules page on
the device): the Live III's remote server can tap and drag and return screenshots (saved to files straight from `curl`, about 1-2
frames a second), or the user records the screen and the clip is cropped and converted. Device runs use a scratch project and need the
user's OK each time.

**Hosting and timing:** private until Akai's 3.11 and its SDK are public, like the repo and the catalog. Then either a section of the
existing SD88ME site (`~/sd88me-assets` is its asset repo) or a project page; decide with the user. The catalog JSON and the site
can be served from the same place.

Build order: (1) the registry export (one JSON of modules); (2) the generator with the modules listing; (3) the screenshot script;
(4) the manual pages, family by family, starting with SYS-M100 (most documented); (5) the features page; (6) review with the user,
then wait for 3.11.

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
