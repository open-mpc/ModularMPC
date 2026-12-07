# ModularMPC module SDK

Write modules for ModularMPC, check them against the rules that keep every contributor's modules consistent, and send them as a pull request. No MPC needed.

| | |
| --- | --- |
| [docs/GUIDE.md](docs/GUIDE.md) | your first module, start to finish |
| [docs/CONTRACT.md](docs/CONTRACT.md) | the rules: signals, saved state, cost, polyphony, cards, licences |
| [docs/SUBMITTING.md](docs/SUBMITTING.md) | the pull request: what to send and what happens next |
| `template/` | a complete pack with two working modules (ATTEN, LFO) |
| `tools/new_pack.sh` | copies the template under your series' name |
| `tools/modcheck.py` | the check: build, behaviour, catalogue, cards, Q-Links, saved-state lock |
| `tools/conform.cpp` | the behaviour tests modcheck runs on every module |
| `tools/preview_cards.py` | draws your cards (print plus outlines of the parts) |
| `tools/render_module.py` | renders a module to a WAV file, so you can hear it without an MPC |
| `tests/selftest.py` | proves the check catches 19 planted defects |

```sh
sdk/tools/new_pack.sh my-pack "MY SERIES" "Your name"
python3 sdk/tools/modcheck.py my-pack --update-lock
python3 sdk/tools/preview_cards.py my-pack
```

Needs `g++` (C++17), Python 3 and Pillow. Licence: AGPL-3.0-only, like the rest of the repository.

**Status.** The repository is private until MPC OS 3.11 is public; the SDK is written and tested now (the checker passes the template and all 21 SYS-100M modules, and catches all 19 planted defects), so modules can be prepared. A pack that passes is not yet in the plugin: maintainers wire it in, render its art and try it on a device.

**What is not here yet:** rendering a module's audio to a file to hear it offline (listen through the plugin for now); a catalogue download for community packs (the Modules page installs the packs built into the plugin).
