# Rack shim test: VCV Fundamental modules in SYS-M100's rack

Can open-source VCV Rack modules run inside ModularMPC, and what do they cost? This builds Fundamental's VCO, VCF, ADSR and VCA-1
against Rack's own headers and a very small shim, hosts them as SYS-M100 rack modules, and measures CPU. It is a command-line
benchmark: no plugin, no screen, no MPC restart.

> The shim has since moved to [`../../core/rack-compat/`](../../core/rack-compat) and is used by the [`basics`](../../basics) pack.

## Method
- The modules' DSP code is unchanged; `strip.py` cuts off each file's widget (panel) code and adds a factory function.
- Rack's own `engine/Module`, `ParamQuantity`, `PortInfo`, `Quantity`, `random` and `string` are compiled in. `shim.cpp` and
  `stubs.c` (about 40 lines) stand in for what they refer to and never call; `stand-ins/` replaces graphics headers that only
  need to parse. Rack's engine, window and plugin loader are not used, and Cardinal was not needed.
- `bench.cpp`'s `Hosted` class makes a Rack module a SYS-M100 rack module (volts pass straight through: both use +-5 V audio,
  1 V/oct and 10 V-class gates). Mono only inside the rack: SYS-M100's cables carry one channel.
- Upstream sources are fetched at pinned commits into `build/` (`fetch.sh`) and never committed.

    ZIG=<path to zig> ./build.sh arm64 arm32     # zig 0.14; fetches the sources first
    scp build/bench-arm64 <device>:/tmp/ && ssh <device> /tmp/bench-arm64

## Results (2026-12-05, over ssh with MPC running, 4 s per row, mean % of one core at 48 kHz)

All four modules compiled for arm64 and armv7 and produced sound.

| voices in SYS-M100's rack (96 kHz inside) | Live III A76 | Live III A55 | Force A17 |
| --- | --- | --- | --- |
| 1 x SYS-M100 (110 + 140) | 5.4 | 18.9 | 19.9 |
| 1 x Fundamental (VCO, VCF, ADSR, VCA) | 5.0 | 16.3 | 22.4 |
| 4 x SYS-M100 | 18.2 | 66.2 | 66.1 |
| 4 x Fundamental | 16.9 | 58.4 | 83.4 |

| one module alone, 48 kHz, 1 / 16 voices | Live III A76 | Live III A55 | Force A17 |
| --- | --- | --- | --- |
| VCO | 1.0 / 4.3 | 3.1 / 13.7 | 5.6 / 27.2 |
| VCF | 0.9 / 3.7 | 2.8 / 11.5 | 5.0 / 24.0 |
| ADSR | 0.2 / 0.6 | 0.5 / 2.3 | 0.7 / 4.9 |
| VCA-1 | 0.1 / 0.7 | 0.3 / 2.8 | 0.7 / 7.2 |

Worst 128-frame blocks were mostly within 1.2-2 x the mean for the voice patches (single outliers higher on the light rows).
Which core MPC gives a plugin's audio was not measured.

## What it shows
- **The approach works** and Fundamental costs about the same as our circuit models: a bit less on the Live III, up to a quarter
  more on the Force (32-bit).
- Rack modules are polyphonic in groups of 4 (SIMD): 16 voices cost about 4 x one voice. SYS-M100's mono cables waste that;
  polyphonic cables would be a change to the core.
- These modules anti-alias themselves, so inside ModularMPC they could run at 48 kHz and cost roughly half (the rack runs
  everything at 96 kHz).

## Not covered
- Four simple modules only. Modules that use Rack's engine, files, expanders, their own displays or extra libraries need more
  shim, or do not fit.
- No panels, Q-Links or presets. **Fundamental's panel design is CC BY-NC-ND 4.0 (no derivative works)** and "VCV" is a
  trademark: its modules would need panels of our own and other names. Source code is GPL-3 (usable in this AGPL-3 repo).
  Check each pack's art and code licences separately.
- Not run inside a plugin in MPC.
