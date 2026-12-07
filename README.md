# ModularMPC

Modular synthesizer plugins for Akai MPC OS standalone devices: module families, each its own plugin, and one combined plugin
whose rack takes modules from every family. Nothing is released yet.

> **Private repository. Do not publish it, or a release, yet.** It contains code that rests on Akai's preview SDK, and the names
> still need a trademark check. Not affiliated with or endorsed by Akai or the makers of the original hardware.

Shared by every family: [`core/`](core/README.md).

## The combined plugin
[`modular/`](modular/README.md): **ModularMPC**, one rack for every family's modules, with a filtered module picker.

## Module SDK
[`sdk/`](sdk/README.md): write modules for the rack, check them against the module contract (signals, saved state, cost, cards, licences) and
send them as a pull request. A template pack, a checker, a card preview, and the rules in [`sdk/docs/CONTRACT.md`](sdk/docs/CONTRACT.md).

## Families

| Folder | Plugin | Modelled on | State |
| --- | --- | --- | --- |
| [`sysm-100/`](sysm-100/README.md) | SYS-M100 | the Roland System 100M | 21 module types; in development, partly tried on an MPC Live III; manual and screenshots in its README |
| [`sys-55/`](sys-55/README.md) | SYS-55 | a 1970s studio modular system (the Moog 900 series) | 10 module types; engine and host tests on the PC; panels flat for now |
| [`basics/`](basics/README.md) | BASICS | open-source modules (VCV Fundamental code), polyphonic | 6 module types; PC-tested, an earlier build is on an MPC Live III awaiting a verdict |

## Plan

- Plan and handoff: [`docs/HANDOFF.md`](docs/HANDOFF.md).
- A device test of how big a combined skin can get: [`tests/widget-scale/`](tests/widget-scale/README.md).
- A test of open-source VCV Rack modules running in SYS-M100's rack: [`tests/rack-shim/`](tests/rack-shim/README.md).
- Done: the shared parts (rack, cables, keyboard bus, presets, skin builder) are a common core; each family keeps its own folder
  and plugin; the combined plugin has every family's modules, with a picker filtered by family and type.
- Next: installing and removing modules on the device, then a download catalog.

## Licence

AGPL-3.0-only (see [`LICENSE`](LICENSE)).
