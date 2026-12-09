# Making a module cheap, and proving nothing changed

A rack is many modules, each run once for every sample at the rack's rate, so a module's cost is multiplied by 96,000 a second (twice the
host's 48 kHz when it asks for oversampling) and by how many are in the rack. A module that costs 1 % of a core is fine alone and a problem
twenty times over. This page is what we learned making the SYS-100M and 900 Series modules cheaper without changing a bit of their sound
(2026-12-09, measured on an MPC Live III), and the tools that make doing the same to yours safe.

## 1. Measure first, on the real processor

```sh
python3 sdk/tools/perf.py my-pack cost                 # on this computer: ns a tick, and % of a core at 96 kHz
python3 sdk/tools/perf.py my-pack cost --arm64 out/    # also builds a program for the Live III
scp out/perf root@<device>:/tmp/ && ssh root@<device> 'cd /tmp && taskset 20 ./perf cost'   # fast cores
ssh root@<device> 'cd /tmp && taskset 02 ./perf cost'                                       # slow cores
```

- **The Live III has two kinds of core.** Cores 4-7 (Cortex-A76) are about three to four times faster than cores 0-3 (A55): the same 921 costs
  63 ns a sample on one and 225 ns on the other. MPC puts audio threads where it likes, so judge a module by the slow core and be glad of the fast one.
- **The PC is not the device.** Rank modules on the PC, but quote numbers from the device. (`modcheck` fails a module over 5 % of a PC core.)
- **Feed it moving signals.** `perf` feeds every input a signal that changes and moves every control. A steady input lets a lazy module skip its work
  (and a module whose slow path only runs when its input changes looks cheap); a steady CV into the 165 portamento once made it look the heaviest
  module, which was an artefact of the test, not of the module.
- **Run eight of it, not one.** `perf` makes eight copies and ticks them in turn, so one module's data is not all the cache holds.
- **Read it as a share of a core.** `perf` prints `ns a tick x 96,000 / 10^9`. A full rack is the sum; the plugin's own readout (Actions menu,
  "CPU n %") is the real answer for a real patch.

### What a module costs here

| Module | Before | After | What was wrong |
| --- | --- | --- | --- |
| 914 fixed filter bank | 840 ns | 98 ns | knob curves worked out for every band on every sample |
| 907 fixed filter bank | 582 ns | 54 ns | the same |
| 131 output mixer | 447 ns | 101 ns | pan curves (`sin`, `cos`) on every sample |

(Live III, fast core, a tick at 96 kHz. A full 914 went from about 8 % of a core to about 1 %.)

## 2. The big win: work out a knob's meaning when the knob moves, not every sample

A knob is 0 to 1; what it means (a gain, a frequency, a pan law) is usually a function with `exp`, `pow`, `tan` or `sin` in it. Almost all the time
the knob is still. Written the obvious way, the function runs 96,000 times a second to return the same number:

```cpp
// every sample: an exp() per band
void tick(const Bus &) override {
    for (int i = 0; i < kBands; ++i)
        m_gain[i] = audioTaper(c(i));      // expm1(): about 30 ns
    ...
}

// only when the knob has changed
void tick(const Bus &) override {
    for (int i = 0; i < kBands; ++i)
        if (c(i) != m_seen[i]) {           // exact comparison: the same input gives the same output, so the sound is the same bit for bit
            m_seen[i] = c(i);
            m_gain[i] = audioTaper(c(i));
        }
    ...
}
```

- Reset the cache in `prepare()` to a value no knob has (`-1`), or the first tick will use stale numbers.
- Compare exactly. A tolerance ("close enough") changes the sound; the exact test cannot.
- A knob under CV control changes every sample and gets no benefit, but is no worse.
- The same goes for anything derived from `fs`: do it in `prepare()`.

## 3. Prove it changed nothing: the fingerprint

```sh
python3 sdk/tools/perf.py my-pack save before.txt      # before you touch the code
# ... optimise ...
python3 sdk/tools/perf.py my-pack check before.txt     # "5 modules: 5 identical, 0 changed", or the ones that changed
```

`save` runs every module for a second at 96 kHz with signals on its inputs (one input in four left unpatched), a gate, a polyphonic cable, and
every control moved to a new place every 4,000 samples, and writes a checksum of every output sample's exact bits (and the lamps). `check` does it
again. Identical means the module's output is identical in every sample: a refactor, not a change of sound. A module that is *meant* to sound
different is a new module id (CONTRACT section 2), so its old patches keep their sound.

We did all 43 modules this way: 40 untouched and identical, 3 optimised and identical.

## 4. Other things we measured

| Question | Answer |
| --- | --- |
| Does the cost of a pack's module differ from a built-in one? | Not with the current packs: the pack hands over real modules built against the plugin's headers and the rack calls them as it calls its own (61.2 ns and 61.4 ns for a 921). The first design put a C interface between plugin and pack and cost about 95 ns more per module and sample, so it was dropped. |
| Would Rack's way of passing signals (the engine copies and sums each cable into an array in the input before the module runs) be cheaper than ours (the input reads through pointers to the outputs on its net)? | No. Mono cables cost more with copying (15 against 12.6 ns a module on the fast core), polyphonic ones less (130 against 195 ns at 16 voices) for modules that do nothing else. A real polyphonic module costs many times that. We kept ours (`tests/rack-signal/`). |
| What do the rack's guards cost? | Checking every patched output for infinity and not-a-number costs about 4 ns a module-sample, so a rack of 24 modules about 1 % of a fast core (2.6 % of a slow one). The per-module meter, only on while the Actions menu is open, adds about 4 ns more. A small cost for a rack that cannot be silenced for good by one module's mistake. (`tests/rack-signal/rack_cost.cpp`.) |
| Is `oversample()` worth it? | It doubles the cost of every module in the rack, because the whole rack then runs at twice the rate. Return 2 for a circuit that needs the headroom, 1 (or 0, no say) for a module that anti-aliases itself. The rack runs at 2x if any module asks for it. |
| A module with a polyphonic cable | `readVoice(c)` for each voice, each of which finds the cable's sources. Read a cable once per voice, not once per use; skip voices that are not sounding. |
| Loading | A skin check at start-up cost 50 ms on every load; it is skipped when nothing it reads has changed (`skin.checked`). Anything a plugin does at load, it does every time a track is added. |

## 5. Rules of thumb

1. `tick()` does arithmetic and table reads. `exp`, `pow`, `tan`, `sin`, `cos`, `log` and divisions go in `prepare()` or behind a "has it changed" test.
2. Nothing in `tick()` allocates, locks, logs or calls the system (CONTRACT section 3).
3. Branch on what changes slowly (a switch) outside the inner loop, or make one version of the loop per case.
4. A module with several independent halves (a dual filter) should do no work for a half that is not patched, if the answer is not needed.
5. Denormals: a filter ringing out to nothing slows the CPU badly on very small numbers. Add a tiny offset or flush states to zero (the check
   "silence after a burst must not cost more than ten times the burst" is in `conform`).
6. Do not trust a small win in a micro-benchmark with trivial modules. A change that helps a 13 ns module may do nothing for a 400 ns one. Measure the
   module you changed.
7. Build flags are the SDK's (`-O2`, zig). 32-bit ARM: LLVM cannot build Rack's vector rounding when it vectorises the loop; packs of Rack modules are built for it with
   `-fno-vectorize -fno-slp-vectorize` (`make_pack.py` does it).

## 6. In the plugin

- **CPU readout** (Actions menu): the share of the audio time the whole rack takes, twice a second, and, while the menu is open, the share of the module that has
  the Q-Links, measured on one sample in 61 (a prime, so it is not in step with anything periodic).
- **Bypass** (Actions menu): a bypassed module is not run, so it costs nothing: a quick way to find what is expensive in a patch.
- **If the whole patch is too heavy**, the remedy is fewer modules, not a faster one: a rack of 24 small modules read 28 % in the plugin's readout on the Live III.
