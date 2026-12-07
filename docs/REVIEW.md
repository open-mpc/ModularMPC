# Review checklist (2026-12-07)

Everything built and installed that still needs your eyes, in the order that is quickest to go through. ModularMPC on the Live III is the build of
commit `2031a77` (its code is `805d540`); SYS-M100 and SYS-55 are older builds. **After any install, remove the plugin from its track and add it again.**
For each item: fine, or say what is wrong (what you tapped, what you saw, what you expected). A screenshot helps most for layout.

## 1. ModularMPC: the bottom row and the Actions menu
- [ ] The button at the bottom right says ACTIONS and has **no lamp** (the red lamp used to sit above it).
- [ ] Tapping it opens a menu above it: Patch mode (a switch), Undo, Redo. Is it big enough to hit comfortably?
- [ ] Patch mode switch turns Patch Mode on and off; the menu closes afterwards.
- [ ] Undo and Redo step through cable changes (add, move, remove, Clear). Greyed when there is nothing to step to.
- [ ] Tapping outside the menu closes it.

## 2. Cables and the signal probe
- [ ] Cables are plugs with numbers, no tails; the numbers sit on the plug centre, also near the screen edges.
- [ ] Pick a jack: free jacks of the other direction get a dashed ring in the **new cable's colour**; the picked jack's own ring is the same colour.
- [ ] **Probe:** a panel appears at the top with the jack's name and "+x.xx V  min  max", live. Tap KEYS CV and play a note. Closes when you drop the jack.
- [ ] Does the panel cover anything you need while patching?
- [ ] **CPU:** the Actions menu has a line at the bottom, "CPU n %". Is it believable against MPC's own meter?

## 3. ModularMPC: SETTINGS tab
- [ ] Text and controls are big enough: Patching (Drag / Tap / Both), Q-Link numbers switch, Clear.
- [ ] Preset list: names show, the selected row is outlined; Prev, Next, Load, Delete, Save preset work and are easy to hit.
- [ ] **Star** (new): select a preset, tap Star; it moves to the top with "* " in front. Tap Star again to unstar. Starred presets stay starred after a restart.
- [ ] Save preset opens the naming keyboard in the new look (flat keys, Save in crimson, Cancel outlined).

## 4. ModularMPC: MODULES tab
- [ ] Opens without a long wait; switching tabs does not lag. (Skin is about 27 MB, 6,700 widgets.)
- [ ] Rows show "110 - VCO, VCF and VCA" style names, family / type / width underneath, a type colour square at the left, a state dot at the right.
- [ ] The first row is selected on opening; the detail pane shows the card picture, full name, sentence, controls, inputs, outputs.
- [ ] Chips (All, Installed, Available, In rack, Queued) have their words and filter the list; the Family and Type lists on the left filter and show counts.
- [ ] The allowance reads "43 of 64 types - 21 free" with a bar.
- [ ] Install / Remove queues a change (row mark, "1 change waiting"); Keep or Cancel undoes it; Clear queue empties it.
- [ ] **Apply and re-skin** (top right): after it, "Re-add the plugin on its track"; after re-adding, the removed module is gone from the picker.
- [ ] Prev / Next page the list.
- [ ] Fonts: does the text look like Titillium Web (Regular for detail, SemiBold for names)? If everything is one weight, MPC does not have those style names.

## 5. ModularMPC: module picker
- [ ] Tapping an empty slot opens the picker: card panel, header "Choose a module", pill chips for filters, outlined Prev / Next and close.
- [ ] Module tiles keep each family's own look (decision below).

## 6. SYS-55 and SYS-M100 (family plugins)
- [ ] SYS-55: knobs and text are readable and operable (knobs at least 13 mm, text at least 2 mm); the widened cards (902, 911, 995, 911A, MIDI-CV, 907, 914, 960) fit.
- [ ] SYS-55 and SYS-M100 MIDI-CV: the REFERENCE switch (C2 / C4) is there and moves the pitch two octaves.
- [ ] SYS-M100 shows under that name in the plugin list (MPC was restarted).

## 7. Known and open
- [ ] MPC's own large value overlay (shows `v1_c01 0.394`): what exactly opens it, and is it a problem? It has no close control.
- [ ] CV OUT testing is postponed (your call); say when.

## 8. Big patch test (two presets already on the Live III)
Open ModularMPC, go to SETTINGS, pick a preset, Load. They are in the preset list as **Stress A full rack** and **Stress B big cards**.
Remove them when done: select, Delete (twice). Stress B is starred, so it is listed first.
- **To play A:** hold a pad or play a key on the track: KEYS > VCO > VCF > VCA goes straight to the bottom row, with the knobs set for a loud
  note (checked on the PC through the same Load path: peak 0.17). If you hear nothing, tell me; I could not confirm a played note on the device
  (the remote driver's MIDI does not reach the track; a pad hold registered only once).
- **B drones quietly** without a note (it is a wiring and load test, not a voice).
- **A, full rack:** 24 small modules from all three families in all 24 places, 24 cables (the most that get a number).
- **B, big cards:** 12 dense cards (110, 112, 121, 130, 140, 150, 172, 182, 132, 131, 165, 173), 48 cables: 24 get numbers, 24 do not.
- [ ] Load time of each preset, and tab switching RACK <-> SETTINGS <-> MODULES with each loaded (measured: RACK 1.2 s, the others 0.5 s with B).
- [ ] Scrolling the rack across the modules (the arrows at the bottom): smooth, or stuttering?
- [ ] Drag a plug and pick a jack with each loaded: does the cable follow without a lag? Does the probe panel update?
- [ ] CPU line in the Actions menu: note the number for A and B (measured: A 28 %, B 20 %, idle) and with an empty rack for comparison.
- [ ] In B, cables past the 24th have no number: do they still draw and move properly?
- [ ] Does anything flicker, drop out or stay blank (cables, rings, labels)?
Make more with `python3 tests/stress/make_stress.py` (edit the lists at the top).

## Done for you on the device (2026-12-07, by the remote driver; so no need to repeat)
- Stress A and B load without freezing; presets select and Load; the Modules page selects rows, families and types in 0 to 3 ms; the Actions menu opens and shows the CPU line.
- Still for you: how it feels (sizes, taps, scrolling), the Modules page's text size, and the cable behaviour with a big patch in your hands.

## Decisions for you
1. Should the module tiles in the picker also use the new kit (flat cards), or keep each family's look?
2. Should Patching (Drag / Tap / Both) stay in SETTINGS, or move into the Actions menu?
3. Modules page: should **Update** be automatic or manual when downloads exist? Do packs count against the 64 as their modules (the design says yes)?
4. Search on the Modules page, and a Manual button per module: build now, or after downloads?
5. SYS-55's own look for these pages is parked: when should it come back?
6. Website: the look and layout (previews sent), the manual chapters' wording, and which demo GIFs to record yourself.
