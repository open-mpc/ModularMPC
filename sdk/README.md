# ModularMPC module SDK

Write modules for ModularMPC, check them against the rules that keep every contributor's modules consistent, and send them as a pull request. No MPC needed.

| | |
| --- | --- |
| [docs/GUIDE.md](docs/GUIDE.md) | your first module, start to finish |
| [docs/CONTRACT.md](docs/CONTRACT.md) | the rules: signals, saved state, cost, polyphony, cards, licences |
| [docs/SUBMITTING.md](docs/SUBMITTING.md) | the pull request: what to send and what happens next |
| [docs/PACKS.md](docs/PACKS.md) | how modules reach the plugin: packs, version stamps, downloads, contribution |
| [docs/PERFORMANCE.md](docs/PERFORMANCE.md) | making a module cheap and proving nothing changed; measured costs on the Live III |
| [docs/DEVICE.md](docs/DEVICE.md) | what the MPC Live III taught us about screens, the host and audio |
| `template/` | a complete pack with two working modules (ATTEN, LFO) |
| `tools/new_pack.sh` | copies the template under your series' name |
| `tools/modcheck.py` | the check: build, behaviour, catalogue, cards, Q-Links, saved-state lock |
| `tools/conform.cpp` | the behaviour tests modcheck runs on every module |
| `tools/preview_cards.py` | draws your cards (print plus outlines of the parts) |
| `tools/render_module.py` | renders a module to a WAV file, so you can hear it without an MPC |
| `tools/perf.py` | what a module costs, and a bit-exact checksum to prove an optimisation changed nothing |
| `tests/selftest.py` | proves the check catches 19 planted defects |

```sh
sdk/tools/new_pack.sh my-pack "MY SERIES" "Your name"
python3 sdk/tools/modcheck.py my-pack --update-lock
python3 sdk/tools/preview_cards.py my-pack
```

Needs `g++` (C++17), Python 3 and Pillow. Licence: AGPL-3.0-only, like the rest of the repository.

**Status.** The SDK is written and tested (the checker passes the template and all 21 SYS-100M modules, and catches all 19 planted defects). Packs are real: SYS-100M and the
900 Series ship with the plugin as packs, and BASICS EXTRA (VCV Fundamental's LFO, mixer and noise) is downloaded from the Modules page; a community pack is built by the project's CI
from your repository at a commit (`packs/registry.json`). Tried on a device: the packs loading and running (outside MPC on the Live III's processor); not yet through the live Modules page on a device.
