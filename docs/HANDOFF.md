# ModularMPC: plan and handoff (2026-12-05)

Start here to resume ModularMPC work. SYSM-100's own state and history: [`sysm-100/docs/HANDOFF.md`](../sysm-100/docs/HANDOFF.md).

## What it is

A repo of circuit-modelled modular synth families for MPC OS devices (local folder `~/ModularMPC`, private GitHub
`sd88me/ModularMPC`):

- **Family plugins:** each family is its own plugin and release, complete and fixed. The first is SYSM-100 (`sysm-100/`, after the
  Roland System 100M: 21 module types, presets, manual in its README).
- **ModularMPC:** one plugin whose rack mixes modules from every family, with an in-plugin store (like VCV Rack's library) to install
  and remove modules.

Name: the project and the combined plugin are **ModularMPC** (user's choice 2026-12-05; working title before: ModularMPC).
Note: "MPC" is Akai's trademark; revisit before publishing.

## Rules (from the user; keep applying)

- Private: do not publish the repo or a release until Akai publishes MPC OS 3.11 and its SDK (`sysm-100/src/xpl_presets.h` and the
  preset files rest on the preview SDK), and the names are checked.
- No trademarks or logos in plugin names or panel art (hence "SYSM-100" and code names per family). Product names only to say what
  is modelled, in docs.
- Never commit Akai's stock skins, the Steinberg SDK, licensed fonts (OFL is fine) or reference photos (`sysm-100/docs/ref`,
  `sysm-100/spike/skins`).
- Keep the repo device-generic: no device addresses or serials. (One old commit of `sysm-100/docs/HANDOFF.md` still has the Live
  III's address; the user has not yet decided on a history rewrite and force-push.)
- Ask before every MPC restart (each approval is one-off). Updating a plugin and re-adding it on its track needs no restart.
- Device screenshots sparingly. Don't touch the user's projects.
- Commit trailers as the session instructs.

## Device results that shape the design (MPC Live III, 2026-12-05)

From `tests/widget-scale/` (details and table in its README):

| Finding | Consequence |
| --- | --- |
| Load and tab-switch time grow with the skin's widget count: 64 types (11k widgets) a few seconds slower to load, 1-2 s tab switch; 100 types (17k) about twice that | **At most 64 installed module types** (user's decision) |
| Changing what a screen column shows (enabling a different card) is snappy | Many types in the skin are fine at run time; only load and tab switch cost |
| Q-Links bound straight to a 66-step choice parameter did nothing; through plain 0-1 parameters (as SYSM-100's q01-q16) they work | Q-Links always drive float parameters |
| A plugin can download over HTTPS through the system `libcurl.so.4` (CA bundle `/etc/ssl/certs/ca-certificates.crt`), as the OpenMPC Plugin Manager does | In-plugin store is possible |
| A plugin can rewrite its own `Plugin Skins/` (files by `.new` + rename, TUI.json last); after remove and re-add MPC shows the new skin, **even images overwritten under the same name**; no restart | Install = rebuild the skin, then re-add |
| MPC decodes skin images into a RAM disk (`/var/volatile/tmp/filmstrips`, 3.9 GB, emptied only by a reboot or with MPC stopped); the 100-type load added 197 MB there; MPC's memory 402 MB -> ~1 GB | Watch skin image size; Gen1 devices have far less memory (not measured) |

Decision: **option 1** of the layout ideas: wide cards (3 and 4 units) start only on whole-unit columns (cuts their copies);
half, 1.5 and 2-unit cards anywhere. Grid-snapped panels and a focus view were declined for now.

## The design

- **Rack set:** up to 64 installed module types, chosen by the user from the catalog. The skin carries only these.
- **Store page** in the plugin (built like SYSM-100's preset page: rows, paging, filter buttons, lamps): browse by family and type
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
- Family plugins (SYSM-100 ...) stay as they are: fixed type lists, exact panels, under the widget budget.

## Plan

1. **Split SYSM-100 into a core and a pack**, with no visible change to SYSM-100.
   - `core/`: rack (`rack.h`, cables, keyboard bus, oversampling), module base (`module.h`, `parts.h`), the plugin shell
     (patching, scrolling, Q-Links, presets, state), the skin builder (`make_skin.py` minus the module data), Blender renders,
     preview/audit tools.
   - `packs/sysm100/` (or keep `sysm-100/`): module headers, `cards.py`, Q-Link layouts, factory presets, renders' inputs.
   - Done when `./build.sh test` in `sysm-100/` still passes and the built plugin is byte-for-byte the same skin.
2. **Fixed IDs and parameter table in the core.** Module registry with ID, family, type, width, description (one place, feeding
   the picker filters, Q-Links and docs). State format with IDs (keep loading SYSM-100's existing saves: map old menu indices to
   IDs). "Missing module" card. Option 1 placement rule.
3. **ModularMPC plugin from local packs.** Builds from the core with every pack's DSP; a rack-set file in its folder; the plugin
   rebuilds its skin from per-module fragments (card widgets with placeholders for column and place, plus images). The skin
   generator must therefore run on the device, in C++ (or from pre-made per-module JSON fragments merged by the plugin). Test
   with SYSM-100's modules only.
4. **Store page and downloads.** Catalog JSON (modules, packs, files, sha256), download with resume and hash check (reuse the Plugin
   Manager's approach), install / remove, re-add prompt. A small test catalog first.
5. **Second family** (a code-named pack after another maker's modular), so racks can mix.

## State: steps 1 and 2 done (2026-12-05, offline only)

- Step 1: `core/` + `sysm-100/` as pack ([`core/README.md`](../core/README.md)). Verified: skin, `params.h`, `layout.h` and
  factory presets identical to before; engine and plugin tests pass.
- Step 2: module registry with ids, categories, descriptions; saves by id (older saves load); Missing module; the 64-place rack
  profile with the whole-unit rule. Verified: `sysm-100/./build.sh test` (with new identity checks) and `core/tests/rack.sh`.
  SYSM-100 keeps its own table (25 / 40 / 8); its only change on screen is the missing plate. Rack profile with all of SYSM-100:
  3556 + 85 widgets.
- Not on any device. Next test on hardware: install the new SYSM-100, reload a project saved with the old build.
- Next: step 3. The VCV decision (polyphonic cables, per-module sample rate) is still open: it touches `core/src/cm`, and a
  change of cable or jack numbering is cheapest before step 3's saves exist.
- For step 3: the picker needs paging / filters beyond about 19 tiles; `layout.h` is still compiled in, so the on-device skin
  rebuild must also load the layout at run time.

## Step 3, parts 1 and 2 (2026-12-05, PC only)

[`modular/`](../modular/README.md): the combined ModularMPC plugin (uid MMPC) with both packs compiled in, the rack profile, a
paged picker with family and type filters, and both factory banks (36 presets, all load and sound in the host test). 4165 + 85
widgets, TUI.json 3.3 MB, 25 MB installed. Next: part 3, install / remove modules (skin rebuilt on the device; `layout.h` must
become data), then step 4 (catalog). Open: the families' pitch references differ (see modular/README.md); BASICS was installed
on the Live III (no restart) and awaits the user's test, as does the updated SYSM-100.

## VCV support (user's decision 2026-12-05: include it)

Done, PC only: polyphonic cables, 1x rate for self-anti-aliasing modules, `MidiPoly`, `core/src/cm/hosted.h` +
`core/rack-compat/`, and the pack [`basics/`](../basics/README.md) (KEYS, VCO, VCF, ADSR, VCA; own panels). `basics/build.sh
test` passes (polyphony, save/load, unload); SYSM-100's tests still pass. The zig unload crash from Rack's static objects is
fixed by a no-op hidden `__cxa_atexit` in the shim. `host_sim test` reports state round-trip failures for screen parameters, as
for SYSM-100. Not yet: on a device (CPU in the plugin, the poly synth, the 1x rate), MPC-Rack mixing both packs (a mixed rack
runs at 2x, and the packs' module classes and file names must not clash), lights.

## VCV Rack modules as packs (tested 2026-12-05)

Question from the user: build our own ecosystem, or use VCV Rack's? Proposed answer: **our own core, plus a shim so open-source
Rack modules can be packs**. Rack itself cannot be the host: MPC skins cannot draw its panels, and its library ships no ARM
Linux builds. [`tests/rack-shim/`](../tests/rack-shim/README.md) built Fundamental's VCO, VCF, ADSR and VCA-1 unchanged (DSP)
with a ~40-line shim and ran them in SYSM-100's rack on the Live III and the Force: CPU about the same as our models (16.9 % vs
18.2 % of an A76 for 4 voices; 83 % vs 66 % of the Force's A17).

- Panels are ours to draw: Fundamental's panel design is CC BY-NC-ND (no derivatives), so cards cannot be rendered from its
  SVGs. Other packs need a per-pack check. No "VCV" in names.
- Each pack still needs: a card layout (control and jack positions can be read from its widget code), descriptions, Q-Links.
- Core questions it raises (settle in plan step 2): polyphonic cables; per-module sample rate (these could run at 48 kHz).
- Licences: Rack and Fundamental code GPL-3; an ModularMPC with them stays AGPL-3 / GPL-3 compatible and must ship source.
- Decided: it is part of the plan (above).

Open questions for the user: catalog hosting; whether ModularMPC is also built for Gen1 (memory); which family comes second; the
history rewrite for the old device address.

## Where things are

| Path | What |
| --- | --- |
| `sysm-100/` | the SYSM-100 plugin: `./build.sh test`, `./render.sh`, `tools/screenshots.sh`; manual in its README |
| `tests/rack-shim/` | VCV Fundamental modules in SYSM-100's rack: CPU benchmark (command line) |
| `tests/widget-scale/` | the scale and install tests (installed on the Live III in the Patch Lab slot, uid `S1Lb`; it is a test plugin, safe to overwrite) |
| `docs/HANDOFF.md` | this file |

SYSM-100 on the Live III: latest build installed (single modules, chunked cable redraw, shorter tails); the user confirmed held
buttons, Q-Link banks and the new pages. Not yet confirmed: the scroll glitch fix with CABLES on, the DUAL / SINGLE picker caps.

Commands (from the repo root): SDK at `~/mpc-plugin-builder-sdk-next` (`$SDK`); install a built folder with
`python3 $SDK/tools/mpc_remote.py <device> --drive <n> --yes update "<folder>"`; host check
`$SDK/.sdk-tools/host_sim <plugin.so> test`. The device runs BusyBox (no `head -N`).

## CV OUT (2026-12-06, PC-tested only)
BASICS and ModularMPC have a CV OUT module (`core/src/cm/cvout.h`, `core/src/cv_port.h`; manual in `basics/README.md`) writing
MPC's `Private` rawmidi port in append mode. Read on the Live III (read only): MPC holds both its writing handles on that card
with O_APPEND, so a second writer can open it. Next: device test with a meter or CV input: slot-to-jack map, voltage range,
that MPC's own panel traffic is unharmed, jitter. Then record the results in mpc-vst-plugins `docs/CV_OUTPUTS.md` + NOTES.md.
