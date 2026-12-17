# Notices for the SD88ME pack

The code and cards in this folder are written for this project and licensed AGPL-3.0-only (see `LICENSE`).

## What CARTESIAN follows, and what it takes from nobody
- **dBiz Bene and Bene Pads** (Giovanni Ghisleni, https://github.com/dBiz/dBiz; source code GPL-3.0, graphics CC BY-NC-ND 4.0) are the model for the
  4 x 4 grid, the X and Y clocks and resets, the direction and lock behaviour, and the row and column outputs. CARTESIAN's code is a new
  implementation written from how that module behaves. No code and none of its graphics are copied.
- **Matrix Sequencer** (Retr0-code, https://github.com/Retr0-code/Matrix-Sequencer, AGPL-3.0-only) is the model for the three walks through the grid
  (along the rows, along the rows then down the columns, and the spiral). Again a new implementation; the pack lists no third-party code.
- **Make Noise René** is the hardware that Bene and this sequencer follow in kind. No Make Noise panel, name or artwork is used.

## Look
The panel look follows the SD88ME brand book. Fonts (Big Shoulders Display and Martian Mono) are under the SIL Open Font License 1.1
(`art/fonts/OFL-*.txt`). The grain texture, the sigil's construction and the name are (c) SD88ME, free for use in SD88ME plugins
(`core/tools/brand/LICENSE-SD88ME.md`). If you fork this pack and change its code, take the SD88ME look and name off your version.
