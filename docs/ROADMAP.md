# Roadmap

Agreed or proposed work that is not started. What has been done is in [HANDOFF.md](HANDOFF.md).

## Factory presets that come with a downloaded pack

**Now (the stopgap):** a downloaded pack cannot bring presets, so the 200 SERIES' are built into the plugin
(`200-series/tools/factory_presets.h`). They are listed even without the pack installed, and load with gaps until it is; new ones need a
new plugin release.

**Planned:**

1. **Authoring:** patch a sound on the MPC, save it, and put the `.xpl` in the pack's own `presets/` folder. A script strips device
   paths and records which modules each preset uses. A pack's presets may use its own modules and BASICS.
2. **Publishing:** a small presets file beside each pack's `.mpk`, named in the catalog in an entry of its own. A download may only write
   module files and pictures today (`core/src/pack_download.h` `allowedPath`), and 1.0.0 should ignore a catalog entry it does not know,
   so it keeps getting the packs.
3. **Showing:** when the Modules page applies a change, copy into `<plugin>/Presets` the presets whose modules are all installed and
   take out the others, so the plugin's list and the MPC's PRESET picker agree. Modules of a pack can be installed one at a time.

Needs a plugin release. To check first: a preset saved on one MPC loading on another with a different set installed (the saved patch
records modules by id, so it should). Once done, move the 200 SERIES presets into the pack and out of the plugin.

## SD88ME series: a Cartesian sequencer (built and on a Live III, 2026-12-16), and the BASICS CV and MIDI modules (built, in 1.2.0)

A new downloadable pack, `sd88me/` (series SD88ME, AGPL-3.0-only like the rest), our own code and our own panels.

- **Sources to read and port from (not copy panels):** dBiz *Bene* and *Bene Pads* (code GPL-3.0; its graphics in `res/` are CC BY-NC-ND and
  are not used), and *Matrix Sequencer* by Retr0-code (AGPL-3.0): its three paths (straight rows, left-right then up-down snake, spiral).
  Credits go in `NOTICE.md`.
- **CARTESIAN:** a 4x4 grid of 16 steps, each with a pitch and an on/off gate; X and Y clocks move along the columns and rows, each with a
  direction and a lock; root note and scale (the QUANTIZER's table); outputs pitch, gate, and row and column gates; a PATH choice taking
  Matrix Sequencer's three paths.
- **The limit (decided: raise it):** the combined rack allows 32 controls per module, and this one needs about 38. Raise it to 48
  (`RACK` in `core/tools/make_skin.py`, `kPackControls` in `core/src/cm/pack_host.h`). Lamps stay at 16. The parameter table grows from
  3450 to about 3960 and the skin file a little. The ABI stamp changes, so every downloaded pack is rebuilt for the release, and the
  change goes in the next plugin release (1.2.0) with the SD88ME pack.
- **One module (decided):** CARTESIAN, with Matrix Sequencer's three paths as a PATH choice.
- **Done for 1.2.0 (on a Live III, 2026-12-18):** BASICS gained QUANTIZER, CLOCK (host-synced), CV-NOTE and CV-CC. CV-NOTE and CV-CC send MIDI through
  an ALSA sequencer port "ModularMPC / MIDI Out" (the MPC discards a plugin's own MIDI output). Checked on the device: the port appears and CLOCK -> CV-NOTE
  recorded clean notes. Not yet checked there: CV-CC, a track fed from the port (echo guard), CLOCK's FREE mode.
- **Done for 1.2.1 (on a Live III, 2026-12-19):** CARTESIAN redrawn on one grid (4 mm round the card, 2.5 mm between every two panels), 3 units wide: a knob and a lit ring a step, a tap on the knob's centre cap is the gate, push keys for DIR and LOCK, ROOT and SCALE print every choice and light the chosen one, SEQ CV top right of the grid and a SEQ CV tag under Q IN (normalled). Touching a control now gives the Q-Links its section on every card (`focusOn`), so a card can drop its heading strip. Factory preset *SD88ME - Cartesian Test* (CLOCK, CARTESIAN, a voice).
- **Pads:** the expander has no equivalent here (modules cannot be linked beside each other), and the step buttons already are touch pads.

### The SD88ME design language (from the asset pack and site, `~/sd88me-assets`, `BRAND.md`)

The other series copy hardware. SD88ME's own modules get the brand's look, so a card from this series is recognisable at a glance:

- **Panel:** Stone `#ECE8E1` with Paper `#F5F1EA` plates, over a fine paper grain (`grain-tile-256.png`); a light card among the dark ones.
  Warm black `#1F1712` for the display wells and the rack bar's side.
- **Lines:** 1.5 px Ink `#17140F` rules between sections, as on the site.
- **Type:** Big Shoulders Display 900 for the module name, Martian Mono for labels and values (no tag line on the cards).
  Baked into the artwork, since live text is limited to Titillium and Roboto.
- **Colour:** one accent only, Neon orange `#FF5A1A` (lamps, the active step, the pointer of each knob); Sand glow `#FFD08A` for highlights.
  Knobs are Ink with a cream pointer line; jacks are plain.
- **Motifs:** each module's Lissajous sigil next to its name (the brand's ratio rule); the four sand rings as the lamp: grains that gather
  into a ring when on and drift apart when off, so a lit step is a settled ring. The mark itself only on the module's corner badge.
- **Motion:** slow and settling; lamps fade in and out over about 150 ms and never flash (the lamp strips can carry in-between frames).
- **Voice on the card:** plain and calm, words like settle, stay, still, slow, quiet. No hype.
- **Licence:** the asset pack lets the marks, sigils and textures be used in SD88ME plugin skins; the fonts are OFL.
- **How:** a `STYLE = "sd88me"` card style in the skin tools (as `studio` is BASICS'), used only by the SD88ME pack, so no other series
  changes. The 200 SERIES and the other packs keep their own looks and no mark.

## SDK: what the CARTESIAN card taught (branch `sdk-card-learnings`, 2026-12-19)

Eight changes, from six passes over one card. Not released yet; they change the skin tools compatibly (no redownload once the new stamp scheme is out).
1. `core/tools/panel_layout.py`: a `Box` that docks panels with one gap; modcheck fails touching panels, unequal gaps, uneven plates and margins.
2. `core/tools/touchcheck.py` (run by modcheck): touch boxes against jacks and each other, 7 mm minimum, two-position drag switches.
3. `core/tools/cardparts.py` (lit knob, push key, gate cap, ring lamp from a palette) and `items.py` `KL` `KEY` `CAP` `RING`; make_skin falls back to a neutral look for a flagged item.
4. modcheck warns for a selector of six or more positions that does not show its names.
5. `J(..., normal="X")` prints the pill; modcheck fails a normal that is not an output.
6. Q-Link numbers with no clear place are warned about (the section corner brackets are placed at run time and are not checked); `needsHost` on a factory preset.
7. The screen stamp is a format number (`core/tools/screen_format.json`) and the parameter table, not a hash of the tools: the build stops when the tools change until `stamps.py --accept` (compatible) or `--bump`.
8. `preview_cards.py --touch` draws touch boxes, Q-Link numbers and panels with their gaps.
