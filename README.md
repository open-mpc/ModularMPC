# ModularMPC

Modular synthesizer plugins for Akai MPC OS standalone devices: circuit-modelled module families, each released as its own plugin,
and later one combined plugin whose rack takes modules from every family.

> **Private repository. Do not publish it, or a release, yet.** It contains code that rests on Akai's preview SDK, and the names
> still need a trademark check. Not affiliated with or endorsed by Akai or the makers of the original hardware.

Shared by every family: [`core/`](core/README.md).

## The combined plugin
[`modular/`](modular/README.md): **ModularMPC**, one rack for every family's modules, with a filtered module picker.

## Families

| Folder | Plugin | Modelled on | State |
| --- | --- | --- | --- |
| [`sysm-100/`](sysm-100/README.md) | SYSM-100 | the Roland System 100M | in development; manual and screenshots in its README |
| [`basics/`](basics/README.md) | BASICS | open-source modules (VCV Fundamental code), polyphonic | first build, PC tests only |

## Plan

- Plan and handoff: [`docs/HANDOFF.md`](docs/HANDOFF.md).
- A device test of how big a combined skin can get: [`tests/widget-scale/`](tests/widget-scale/README.md).
- A test of open-source VCV Rack modules running in SYSM-100's rack: [`tests/rack-shim/`](tests/rack-shim/README.md).
- Split the shared parts of SYSM-100 (rack, cables, keyboard bus, presets, skin builder) into a common core.
- Each family keeps its own folder, plugin and releases.
- The combined plugin takes every family's modules, with a picker filtered by family and type (oscillators, filters, amplifiers,
  envelopes, modulators, utilities, sequencers, effects).

## Licence

AGPL-3.0-only (see [`LICENSE`](LICENSE)).
