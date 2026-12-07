# Centum-M: design (draft, 2026-12-04)

A modular plugin after the Roland System 100M. Name: **Centum-M** (chosen 2026-12-04, "for now"); the product must not use
Roland's "System-100M" or logo (same rule as Jupe-6). The panels keep the
module numbers (110, 112 ...) and their layout, with our name where "SYSTEM-100M" is printed and no Roland logo.

## 1. Sources (`~/roms/roland/100m`)

| File | What it gives us |
| --- | --- |
| `system-100m-service-notes.pdf` (18 p, 1980) | Schematics, parts lists, PCB layouts and trim procedures for 110, 112, 121, 130, 131, 132, 140, 150, 172, 182, 180, 181, 190/191J. Page 1 has a sharp front view of the 110 and drawings of the knob (N-127) and slider caps. |
| `system-100m-165-173-174-service-notes.pdf` (8 p, 1983) | 165 portamento, 173 signal gate + multiple jacks, 174 parametric EQ: schematics plus front-panel drawings. |
| `system-100m-184-service-notes.pdf` (7 p) | 184 4-CV keyboard (CV/GATE assign logic). |
| `Roland100mBrochure.pdf` (5 p) | Specs for each module, rack sizes, the official module combinations (brochure p.6 "System 1-4"). Panel photos only ~100 px wide. |

| `1.jpg` (1600 x 1039, added 2026-12-04) | A whole 191J case straight on: 112, 121, 130, 140, 150 (~270 px wide each) and the case's bottom strip. |
| `Roland-100M-172_hg.jpg` (1938 x 4256) | The 172, very sharp: the knob (black, knurled skirt, red pointer), legend font, panel grain. |
| `10.jpg` (800 x 532) | The case from an angle: depth of the strip, slider caps and knobs in side view, the wood end. |

**Still missing** for exact panel art: 131, 132 and 182 (straight on, sharp). The 110 comes from the service notes' page 1.

**The case's bottom strip (191J)** is part of the rack, not a module: KEYBOARD (DIN socket; CV, GATE, TRIG each with an INPUT
and an OUTPUT jack), MULTIPLE JACK (9 rows of 4 linked jacks, a-d; the first of rows 1-3 is a large 1/4" jack), JACK A/B (two
1/4"-to-mini adapters, rows 1-2), POWER. The panels are dark grey (not black) with white legends; slider caps light grey.

## 2. What the MPC skin can and cannot do (SDK `docs/ui-reference.md`)

- The skin is static JSON: images, film strips, knobs, sliders, buttons and labels at fixed bounds, shown or hidden by
  `IndexedEnabling` on a parameter. The plugin cannot draw on screen.
- **No widget draws a line between two points that move.** `Path` draws a fixed vector path; `Envelope` draws only its own shape.
  This is why Twenty, KutilXXL, DroneXXL and Anvil all show **plugs in jacks** (coloured and numbered), not cables.
- The parameter count is fixed at load, but names and value text can change: `requestDisplayUpdate()` re-reads them and
  rebuilds the page. So one set of per-slot controls can be renamed for whichever module is in the slot.
- **`XYPad`** is the only widget that (a) reports where a finger is and (b) draws an image (its puck) at a position set by
  parameters. It is "less tested" in the SDK docs, so it needs a device test. It is what makes drag-to-patch possible (section 5).
- Taps go to the topmost component (learned on TR-MPC/Euclid). An XYPad placed **under** the knobs and sliders gets every touch
  that does not land on a control, so the panel's own controls keep working with no PATCH/PLAY mode switch.
- The plugin area is 1280 x 628.

## 3. The rack: one page = one 191J case

A 100M module is 104 x 230 mm. With a 36 px header, a module drawn 552 px tall is 250 px wide (2.4 px/mm), so **five modules
fill the width**, the same as the real 5-module 191J case. Each page is one case: wood end cheeks, top and bottom rails with
screws, five slots.

- **Size:** with the strip, a module can only be ~472 px tall (216 px wide), as the test plugin's RACK A page shows; without it
  ~576 px (257 px wide, RACK B). The device test decides between the two, or a strip that slides out (a STRIP key).
- **Cases:** 3 by default (15 slots), set on SETUP from 1 to 4. The brochure's own "System 4" uses four 191J cases. `<` `>`
  in the header switch cases. Each case's slots can stay empty (blank panel with screws).
- **Choose a module:** tap an empty slot, or the module's top strip (number plate): a menu lists every module. Changing a module
  pulls the cables from the jacks it loses (with UNDO).
- **Module zoom page:** the rack view is already the largest that a whole module fits at full height. For fingers, a ZOOM tab shows the
  selected module at 2x, split into its top and bottom halves side by side (2 x 500 px wide), with jacks about 40 px across.
  The controls, patching and Q-Links work the same as on the rack.
- **Q-Links:** follow the selected module (tap a module to select it): its sliders and knobs in panel order, 16 per bank,
  "next bank" for the 182. The rack page's overview bank holds one main control per slot.

### Modules (all from the service notes)

| Module | Contents |
| --- | --- |
| 110 | VCO-VCF-VCA voice (internally normalled VCO > VCF > VCA, broken by plugging in) |
| 112 | Dual VCO (sync, PWM) |
| 121 | Dual VCF (-24 dB, fixed HPF switch, peak LEDs) |
| 130 | Dual VCA (lin/exp) |
| 131 | Output mixer, 4 ch with pan (feeds the plugin's stereo out) |
| 132 | Dual CV/audio mixer and voltage processor |
| 140 | Dual ADSR + LFO |
| 150 | Ring mod, noise, S&H, LFO |
| 165 | Dual portamento |
| 172 | Phase shifter, BBD audio delay, gate delay |
| 173 | Quad signal gate + multiple jacks |
| 174 | Parametric EQ |
| 182 | 2 x 8-step analog sequencer |
| **MIDI-CV** (our own, 100M style) | MPC MIDI to voltages: up to 4 CV/GATE pairs (assign MONO / POLY 2-4 / UNISON, as the 184), TRIG, velocity, mod wheel, aftertouch, pitch-bend CV, clock and reset (MPC transport), portamento and transpose like the 180. |
| **OUTPUT** (our own, 100M style) | L / R / MONO inputs, level, limiter LED: the simplest path to the plugin's audio out (the 131 also goes there). |

**The rack bus (as on the 190/191J):** keyboard CV, GATE and TRIG reach every module through the case's DIN bus, so a 110
plays from the MPC pads with no cables. The bus is fed from MIDI; a plugged cable overrides the normal.

**Polyphony, done as the original did it:** the MIDI-CV module's four CV/GATE outs in POLY mode, patched to four voices
(the brochure's 4-voice systems). No hidden voice cloning, so CPU is exactly what you patch.

## 4. Parameters and state

- Per slot: `sN_module` (choice) and `sN_c01..c28` generic controls (28 = the most any module has, the 182). The plugin renames
  them for the module in the slot. 15 slots x 29 ≈ 435 for 3 cases, 580 for 4 (all created up front; the count cannot change).
- Per slot jack display: `sN_j01..j24`, written by the plugin, each selecting the frame of that jack's film strip (empty,
  or plug colour x tail direction). Not automatable.
- Patch gesture: `touch_x`, `touch_y` (the XYPad), plus a few UI params (held cable, colour, undo).
- **Cables are not parameters.** They live in the plugin's extra state (`saveExtraState`) and in presets: from (slot, jack),
  to (slot, jack), colour. So cables are saved in projects, but cannot be automated.
- About 600-950 parameters in total. Twenty has 182 and TR-MPC 361, so the device test checks that the host and the
  Q-Link display stay quick at this count.

## 5. Patching

### Plan A: drag a cable, like a real one (needs the XYPad test)

One full-page XYPad sits under all controls. Its puck image is a plug at the end of a short cable stub.

1. Touch a jack: the plug lifts from it (an output starts a new cable; a plugged jack picks up that cable's end).
2. Drag: the plug follows the finger, drawn a little above it so the finger does not hide it. The nearest compatible jack lights.
3. Let go over a jack: the cable is plugged in. Let go anywhere else: a new cable is dropped, or a picked-up end is unplugged.
4. Across cases: drop the plug on the `<` / `>` arrow. The cable hangs off the case edge, the page turns, and you tap the
   target jack.

Release is detected with `ResetOnGestureEnd/` on the XYPad handles (they jump back to a parked value when the finger lifts).
The plugin hit-tests jacks itself (it knows every jack's position for every module), so jacks need no buttons of their own.

### Plan B: tap, tap (proven by Twenty and KutilXXL)

Tap a jack (it lights and its compatible targets glow), then tap the other jack. Tapping a plugged jack shows where its
cable goes (the other end blinks, even on another case), with UNPLUG. Used if the XYPad cannot do Plan A, and always available
on the zoom page.

### Rules (as the hardware)

- **Stacking plugs is allowed** (decided 2026-12-04), as with stackable patch cords: a jack takes several plugs, the top one is
  drawn with the others under it. Touching a plugged jack picks up its top cable, so a stacked cable is made by starting at the other
  end and dropping on the plugged jack. The case's 36 multiple jacks and the 173's mults work too.
- Output to output is refused; input to input is allowed only through a mult.
- Inputs with normals (110's internal paths, the rack bus) switch over when a plug goes in.
- Feedback works: a loop is run with one sample of delay at the point where it closes.

### How cables look

- **Shipped look:** each jack shows a rendered plug with its cable's colour, and a short drooping tail pointing towards the
  other end (8 directions). The two ends share a colour and number tag. The cable list on the PATCH page names every cable
  ("112-1 SAW > 121-1 IN 1") with delete and colour keys.
- **Full cables, if the device allows:** a cable drawn as a chain of XYPad pucks along a catenary, its positions set by the
  plugin. It costs 2 parameters per bead (about 40 beads per cable), so it is a device test only and not a promise.

## 6. Engine

- Lemus-style circuit models per module from the service-note schematics (as Jupe-6): IR3109-style OTA filters, VCO cores,
  the 140's ADSR, BBD in the 172, the 131/132 mixers. Each jack is a voltage (audio ±5 V, CV 1 V/oct, gates +15 V as the spec
  says), so any output can go into any input, as on the hardware.
- The patch graph is run sample by sample in dependency order. Oscillators, filters and the ring mod are oversampled.
  ECO/HQ, as Jupe-6.
- Each module is created off the audio thread when picked (TR-MPC's lazy engines), so empty slots and unused modules cost nothing.
- CPU per module is measured on both devices. On the Force (Gen1) the sizes that fit are set by measurement, e.g. 2 cases.

## 7. Art

- Blender renders (as Jupe-6's `tools/blender`) of the parts in the service notes: the anodised black panel with white
  legends, slider caps (2247012900), rotary knob N-127 (2247012700), SJ-409 mini-jacks with nuts, LEDs, rack rails, screws and
  the wood ends. Each module is rendered at 2x for the zoom page and scaled down for the rack.
- Legends are traced from the panel references. The font is an open (OFL) look-alike; licensed fonts are never committed.
- Film strips: slider caps and knobs per control size, jacks (empty + plug colours x tail directions), LEDs.

## 8. Device test first (Live III, then the Force)

Built 2026-12-04 as `spike/` ("Patch Lab", uid S1Lb, local only: its pages use the case photo, so `spike/skins` and the package
must never be committed or published). `spike/tools/make_spike.py` finds the 123 jacks in the photo (`find_jacks.py`) and writes
the skin and `src/geometry.h`; `spike/tests/gesture_test.cpp` plays drag, drop, stack, unplug, timeout release and tap-tap into
the native build (all pass, offline). Installed on the Live III 2026-12-04. Log: `<plugin folder>/patchlab.log`.

A throwaway test plugin, before any module work:

1. XYPad: does a touch jump the puck to the finger, do values stream while dragging, does `ResetOnGestureEnd/` mark the
   release, does an XYPad under sliders still leave the sliders working?
2. 1000 parameters: load time, Q-Link and page speed; renaming with `requestDisplayUpdate()`.
3. 300 jack film strips whose frames the plugin changes: how quickly they redraw.
4. Bead-chain cable: 200 pucks moved by the plugin. Smooth enough, and how much CPU does the UI use?
5. The 5-slot rack page at 2.4 px/mm: are jacks and sliders big enough to hit?

Results decide Plan A vs B and whether full cables are possible. Then: 110 + MIDI-CV + OUTPUT end to end (one module set,
offline host test, Live III), then the remaining modules in the order 140, 121, 112, 130, 150, 131, 132, 182, 172, 165, 173, 174.

### Results so far (Live III, MPC OS 3.11, 2026-12-04, clicked through MPC's remote screen with a mouse)

- **XYPad gives absolute positions:** the first value of a touch is where the finger (click) is, so drag-to-patch can start on
  the touched jack. Its **y is 0 at the bottom** (inverted against page pixels).
- **`ResetOnGestureEnd/` on both XYPad handles marks the release** (both go to 0); a 250 ms timeout works where it is not used.
- Touch values arrived at 10-30 per second from the remote's mouse (finger rate still to measure).
- **Plugin-driven parameter updates must stay sparse:** 300 film strips at 50 Hz (about 15,000 host notifications a second)
  plus a `requestDisplayUpdate()` deadlocked MPC (main thread and the plugin's worker both waiting, MPC at 1 % CPU; restart needed).
  3,000 a second ran for minutes. So jack frames change only on patch events, and the bead-chain cable (96 values per finger
  move) is likely out.
- Aiming (second round): touch-down always found the right jack, but drops missed. The plug was drawn 40 px above the pointer
  and the drop target was the plug, so a mouse aimed at the jack hit the one above. The 250 ms "no movement" release also fired
  while the pointer rested on the target. Now the target is the finger point, with the plug snapping into the nearest jack
  (LIFT is an option, for fingers), and only `ResetOnGestureEnd` ends a gesture (a jump of more than 220 px counts as a new touch).

### Patching decisions (2026-12-04)

- **One gesture does both:** touch a jack and move more than 12 px = drag a cable; touch and let go without moving = tap (select,
  then tap the other jack). Tapping a plugged jack selects it and lights the far end of each of its cables (the status line names
  them, also on another case); a tap on another jack then makes a stacked cable from it. A **PATCHING setting (Both / Drag / Tap)**
  stays in the plugin for users; default Both.
- **Cases are one RACK tab, not one tab per case:** a plugin can't change the MPC's tab, but it can change a parameter. So the
  rack is a single tab whose case on screen is a `case_view` parameter; the five slots' art, controls and jack strips are bound to
  "view" proxy parameters that the plugin refills when the case changes (one burst of about 250 values: well inside the update budget).
  The real per-slot parameters stay for automation and presets. This lets the plugin turn the case during a drag.
- **Across cases:** drag the plug to the left or right edge of the rack and hold it there for half a second: the next case slides in,
  and you carry on to the target jack. With taps: tap a jack, change case (CASE keys or the edge), tap the target; the selection stays.
  A plug whose cable goes to another case points its tail at that side's edge; selecting it names the other end.
  Tested offline in Patch Lab's CASES tab (two cases); on the device next.
