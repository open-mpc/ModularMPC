# How the patch cables are drawn in the skin

The MPC's plugin skin format (`TUI.json`) has no line or curve widget. A cable is therefore a chain of small discs ("beads"),
each one an XY pad whose position the plugin sets. Sources: `core/tools/make_skin.py` (the widgets), `core/src/rack_plugin.h`
(`layoutChains`, `updateHeld`, `pump`, `Curve`), `core/src/layout.h` (the counts).

## Beads

- A bead is an `XYPad` widget covering the whole page. Its X and Y are two plugin parameters (the "pucks" `p<colour>_<n>x` / `y`),
  and its image is an 11 px flat disc (`cord()` in `make_skin.py`). The plugin writes the two parameters; the MPC moves the disc.
  Discs placed closer than their width run together into a solid cord.
- For each cable the plugin computes a sagging quadratic curve between its two jacks (`Curve`: the sag grows with the distance;
  a cable into the bottom row, or along it, loops up and over so it clears what is in the row). It cuts the curve into steps of
  about 5.5 px of arc length and puts one bead on each step.
- **Four colours** (red, yellow, blue, green), each with a **pool of 128 beads**. If the cables of one colour need more than 128,
  the spacing is widened to fit. A colour's pool is split in 8 chunks of 16, and each chunk is shown or hidden by a skin visibility
  rule (`IndexedEnabling` on a `pv<nn>` parameter). The plugin only shows the chunks it uses, and only moves the beads it shows.
- **The cable in your hand** is a separate pool of 24 beads per colour (`h<colour>_<n>`), redrawn from the fixed jack to the finger
  at most every 66 ms (`kHeldMs`), with a larger plug image (`drag plug`) following the finger. The jacks the cable may reach take
  the new cable's colour. A plug held within 30 px of a side scrolls the rack, and two edge strips show it.

## Numbers and views

- Each cable has a number (1 to 48 in ModularMPC, 24 in the series plugins), worn by both ends as a small tag. A tag is another
  XY pad (`tg<nn>a/b x, y`) plus a show/hide parameter (`tv<nn>a/b`), placed by the plugin.
- **Tails** (default): no full cables. Each plug shows its number tag. **Full** (Patch Mode): the beads are drawn over the
  controls, a second transparent touch pad goes above them, and the controls underneath are locked (`locked`, `pview`), so the whole
  patch can be read.
- The `cable_col` setting (In turn / Random / By function) only decides which of the four colours a new cable takes. It needs no
  extra widgets.

## Touch

A full-page XY pad under the controls (`touch`, with `ResetOnGestureEnd/` on both axes to mark the release) reports where the finger
is. The plugin finds the jack under it (`nearestJack`), so a drag from jack to jack, or a tap on two jacks, makes a cable. A second
copy of the pad sits above the full cables while they are shown.

## Limits we hit (Live III, MPC OS 3.11 unless noted)

- **Parameter traffic is the hard limit.** Redrawing 300 jack film strips at 50 Hz (about 15,000 host notifications a second) plus a
  `requestDisplayUpdate()` deadlocked the MPC: the main thread and the plugin's worker both waited, the MPC sat at 1% CPU and had to be
  restarted. About 3,000 a second ran for minutes (Patch Lab, 2026-12-04, `sys-100m/docs/DESIGN.md`). Later, a preset load that pushed
  about 1,800 notifications from the worker in one burst deadlocked it the same way.
- **What the plugin does about it:** every worker-thread push goes through `pace()` at 2,000 a second with bursts of 32; only beads
  whose value changed are written; a load places all slots first and then syncs the screen once (`bulk_`); the host is asked to
  re-read names from the worker, not the audio thread. After this, Stress A (24 modules, 24 cables) and Stress B (12 dense cards,
  48 cables) load and the audio never stops (`docs/HANDOFF.md`).
- **Bead count.** The first plan was a chain of about 200 beads, and at 96 values per finger move the Patch Lab notes called it
  "likely out". Patch Lab then used a pool of 112 per colour and 32 beads for the held cable; the plugin uses 128 per colour, shown
  16 at a time, and 24 for the held cable.
- **Skin size.** The Patch Lab skin had 1,296 parameters, 744 widgets and a package of about 4 MB, and ran on the Live III. The
  ModularMPC `TUI.json` is about 3 MB.
- **Widget scale** (`tests/widget-scale/`): load and tab-switch time grow with the widget count, and switching what a column shows
  costs almost nothing.

  | Module types | Rack widgets | TUI.json | Result on the Live III |
  |---|---|---|---|
  | 21 | 4,286 | 3.4 MB | loads, fine |
  | 64 | 11,123 | 8.6 MB | loads a few seconds slower; the SETTINGS tab lags 1 to 2 s |
  | 100 | 16,935 | 13.0 MB | load and tab switch about twice the 64-type times; the MPC's memory goes from about 400 MB to about 1 GB |

  `docs/HANDOFF.md` ties the plugin's 64-type allowance to these two limits (load time and the MPC's memory).

## Result

- A glitch in the sound when scrolling with CABLES on was put down to the burst of bead moves. The chunked, paced redraw fixed it:
  the owner confirms there is no glitch now on a Gen2 device (the Live III).
  It has not been checked on a Gen1 device (Force, Live 2).
- The pacing was developed and tested on the Live III. There are no recorded timings from a Gen1 device (Force, Live 2).

## Cost

Every bead and tag is a widget, so a skin with full cables is large. The cords are flat discs: no shading and no physics.
