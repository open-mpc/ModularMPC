# Signal passing: ours against Rack's (2026-12-09, Live III)

`bench.cpp`: 24 trivial modules in a chain, so that passing signals is most of the work. Nanoseconds a module, a sample:

| Voices | Fast core: ours / Rack's way | Slow core: ours / Rack's way |
| --- | --- | --- |
| 1 | 12.6 / 15.0 | 43.3 / 45.2 |
| 4 | 46.9 / 38.8 | 183.5 / 137.8 |
| 16 | 195.1 / 130.6 | 721.8 / 500.5 |

**Kept ours.** Rack's way costs more for mono cables, which most of the rack uses, and gains only with polyphony on modules that do almost
nothing (at 16 voices about 65 ns a module, 0.3 % of a fast core); a real polyphonic module costs many times that. Changing would also
change what every module is written against. A shortcut for the single-cable case in `Jack::readVoice` was tried and dropped: no steady gain.
