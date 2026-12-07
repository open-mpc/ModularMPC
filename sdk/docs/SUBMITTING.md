# Submitting a pack

## Before you open the pull request

```sh
python3 sdk/tools/modcheck.py <your-pack>        # 0 failures; read every warning
python3 sdk/tools/preview_cards.py <your-pack>   # look at the cards
python3 sdk/tests/selftest.py                    # only if you changed sdk/tools
```

Commit with the pack: `pack.json`, `src/`, `tools/`, `modules.lock` (from `--update-lock`), a `README.md` (one table row per module: type, id, what it is), and the cards preview
(`build/sdk/cards/cards.png`, as a screenshot in the pull request, not a committed file).

## The pull request says

- **What each module is**, in a sentence, and what it is modelled on (a circuit, a paper, an open-source module, your own idea).
- **How you judged the sound**: a recording, a comparison with the circuit or a reference, or a description of what you listened for. The checks cannot tell a good filter from a bad one.
- **Where the code comes from**: yours, or third-party (name, licence, url: they are in `pack.json` `third_party` too).
- **Anything the check warned about** and why it is fine (CPU over 1 %, spacing in a faithful panel, a control with no Q-Link).
- **For a change to a released module**: that jacks, controls and lamps were only appended, that the width did not change, and whether any default or sound changed (a change in sound is a new id: CONTRACT section 2).

A template for this is in `.github/PULL_REQUEST_TEMPLATE/module_pack.md`.

## What the maintainers do

You write the pack; the rest is wiring that needs the whole repository and a device:

1. **Wire it in**: add the pack to `modular/tools/packs.py` (`PACKS`), include its `entries.h` and call its `add<Pack>()` in `modular/src/cm/all.h`, and add it to `EXTRA` and the render loop in `modular/build.sh`. (If a type name is shared with another pack, the first pack wins; the check already refuses that for new packs.)
2. **Render the card art** (Blender, in Docker; `./render.sh`): the same layout as your preview in the studio finish, with the parts (knobs, switches, faders) as filmstrips.
3. **Build** (`modular/build.sh test`): the full host test with every pack, the skin, the store (`modular/store/`, which the Modules page installs from), and the 64-type allowance.
4. **Listen and try on a Live III**: the module in a rack with others, the knobs and Q-Links by hand, the CPU line in the Actions menu, a saved patch loaded again.
5. **Release** with the plugin; the module appears in the Modules page (installed or available).

## After it is in

- Your pack's `modules.lock` guards it: later changes fail the check if they would break a patch saved with your modules.
- Fixes that do not change the sound are fine at any time. A change to the sound is a new module id, so old patches keep playing as saved.
- Retiring a module never removes it: its description says it is superseded.

## Until the repository is public

The repository is private until MPC OS 3.11 is public. Until then, modules come from invited collaborators; everything above applies the same way.
