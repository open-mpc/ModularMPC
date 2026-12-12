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

A template for this is in `.github/PULL_REQUEST_TEMPLATE/module_pack.md`. Also say what `perf.py cost` showed.

## What happens next

You do not send a binary. The project builds your pack from your repository, so what runs in people's MPCs is code someone could read.

1. **Registry entry.** Your pull request adds one entry to `packs/registry.json`: `{"pack": "my-pack", "repo": "https://github.com/you/my-pack", "commit": "<40 hex characters>", "path": "."}`
   (the pack's folder may be a sub-folder: `path`). A commit, not a branch: what was reviewed is what is built.
2. **CI builds it** (`.github/workflows/packs.yml`): fetches that commit, runs `modcheck`, builds the library for both processors with the plugin's headers and the pinned
   compiler, checks the plugin's parameters would not change, and keeps the pack and its catalog entry as a download. It has read access only and no secrets.
3. **A maintainer** reads the source (a pack runs inside MPC and can take it down), listens, tries it on a Live III in a rack with others (the knobs and Q-Links by hand, the CPU
   line in the Actions menu, a saved patch loaded again), and may ask for changes.
4. **Publishing** is automatic once it is merged: CI builds the pack for the released plugin and puts it on the project's site with its SHA-256. The Modules page offers it
   ("Not downloaded", its size); a user taps Download, then Apply and re-skin, then re-adds the plugin.
5. **Plugin updates.** When the plugin's headers or skin tools change, CI builds the registered packs again from the same commits: you do nothing unless they no longer compile.

Maintainers also can still bundle a pack with the plugin itself (as SYS-100M and the 900 Series are): the same build, installed in the folder the plugin ships with.

## After it is in

- Your pack's `modules.lock` guards it: later changes fail the check if they would break a patch saved with your modules.
- Fixes that do not change the sound are fine at any time. A change to the sound is a new module id, so old patches keep playing as saved.
- Retiring a module never removes it: its description says it is superseded.

## Where

Pull requests go to [the repository](https://github.com/open-mpc/modularmpc). Questions are welcome as issues there.
