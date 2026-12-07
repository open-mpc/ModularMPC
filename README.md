# ModularMPC

Modular synthesizer plugins for Akai MPC OS standalone devices. Patch real cables on the touchscreen between 43 modules from three series, in one
rack. It is a community project: anyone can write a module with the [SDK](sdk/README.md).

**Status: beta 0.9.0** (the combined plugin, tested on an MPC Live III with MPC OS 3.10.1). Download and install steps: see the release notes in
[`docs/RELEASE_NOTES_0.9.0-beta.1.md`](docs/RELEASE_NOTES_0.9.0-beta.1.md); the zip is built by [`modular/release.sh`](modular/release.sh).

> **Publication gate.** This repository stays private, and no release is public, until MPC OS 3.11 is public, Akai's terms for sharing builds made with its
> preview SDK are confirmed, and the names have had a trademark check (checklist: [`docs/LAUNCH.md`](docs/LAUNCH.md)). Not affiliated with or endorsed by
> Akai, Roland, VCV or the makers of the original hardware ([`NOTICE.md`](NOTICE.md)).

Website sources: [`docs/site/`](docs/site) (`python3 docs/site/build_site.py`). Launch posts (drafts): [`docs/LAUNCH.md`](docs/LAUNCH.md).

Shared by every series: [`core/`](core/README.md).

## The combined plugin
[`modular/`](modular/README.md): **ModularMPC**, one rack for every series' modules, with a filtered module picker.

## Module SDK
[`sdk/`](sdk/README.md): write modules for the rack, check them against the module contract (signals, saved state, cost, cards, licences) and
send them as a pull request. A template pack, a checker, a card preview, and the rules in [`sdk/docs/CONTRACT.md`](sdk/docs/CONTRACT.md).

## Series

| Folder | Plugin | Modelled on | State |
| --- | --- | --- | --- |
| [`sys-100m/`](sys-100m/README.md) | SYS-100M | the Roland System 100M (circuit by circuit) | 21 module types; tried on an MPC Live III; manual and screenshots in its README |
| [`sys-55/`](sys-55/README.md) | SYS-55 | a 1970s studio modular system (the Moog 900 series) | 16 module types; engine and host tests on the PC, panels rendered; in ModularMPC |
| [`basics/`](basics/README.md) | BASICS | open-source modules (VCV Fundamental code), polyphonic | 6 module types; PC-tested, an earlier build is on an MPC Live III awaiting a verdict |

## Plan

- Plan and handoff: [`docs/HANDOFF.md`](docs/HANDOFF.md).
- A device test of how big a combined skin can get: [`tests/widget-scale/`](tests/widget-scale/README.md).
- A test of open-source VCV Rack modules running in SYS-100M's rack: [`tests/rack-shim/`](tests/rack-shim/README.md).
- Done: the shared parts (rack, cables, keyboard bus, presets, skin builder) are a common core; each series keeps its own folder
  and plugin; the combined plugin has every series' modules, with a picker filtered by series and type.
- Done: installing and removing modules on the Modules page (Apply and re-skin), factory presets, the SDK.
- Next: a download catalog for community modules; see the plan in [`docs/HANDOFF.md`](docs/HANDOFF.md).

## Licence

AGPL-3.0-only (see [`LICENSE`](LICENSE)); third-party code, fonts and what is not under the AGPL: [`NOTICE.md`](NOTICE.md).
