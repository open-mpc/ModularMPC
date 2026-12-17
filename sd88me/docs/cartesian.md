# CARTESIAN

A sequencer of sixteen steps laid out as a four by four grid. Every step has a pitch (a knob) and a gate (a pad that switches it on or off; its lamp, in the pad's centre, shows the step playing).
Two clocks walk the grid: **X** moves along a row and **Y** moves down the columns. The step they stand on plays. 3.5 units wide. The Y inputs run down the left, one to a row, and each row's pitches come out at its right end; each column has its X input along the bottom and its pitches along the top. PITCH, GATE and TRIG, the ROOT and SCALE inputs and the set-up controls are in the panel on the right.

## Playing
- **X CLK** moves one step right (or left, if X DIR is on). At the end of a row it goes to the next row, unless X LOCK is on, which keeps it in the row.
- **Y CLK** moves one step down (up with Y DIR). At the bottom it goes to the next column, unless Y LOCK is on.
- With only X CLK patched the sequencer plays all sixteen steps, row after row. With both patched, the two clocks can drift against each other.
- **X RST** and **Y RST** put the column or the row back at the first step.
- **PITCH** is the pitch of the step playing, moved to the nearest note of the scale. **GATE** is high while the step is on (GATE LEN shortens it to a
  part of the step). **TRIG** is a 5 ms pulse each time an "on" step starts.
- **ROW 1-4** are the pitches of the four steps in the row that is playing, **COL 1-4** of the four in its column: four more voices from the same grid.

## Paths
**PATH** chooses how the clocks walk. **GRID** is the above. **ROWS**, **R+C** and **SPIRAL** walk all sixteen steps from either clock:
along the rows; along the rows and then down the columns (32 steps before it repeats); and round the outside of the grid and in. X DIR reverses a
path. The locks and Y DIR do nothing in a path.

## Notes
- **ROOT** and **SCALE** (the same sixteen scales as BASICS' QUANTIZER) set the notes. **RANGE** is how many octaves a pitch knob covers (1 to 5)
  and **OCTAVE** moves everything up or down two. **ROOT CV** adds semitones (1 V an octave); **SCALE CV** moves one scale a volt.
- 0 V is a C.

## Directions and locks
X DIR, X LOCK, Y DIR and Y LOCK are switches. The jacks of the same names work as gates: while one is held high above 1.5 V, it turns the
switch the other way.

## Differences from Bene
The Y clock follows Y DIR (Bene's follows X DIR); the direction and lock jacks are gates (Bene's toggle on a pulse); there is no pad expander (every
step has a pad). The paths are new.

## Q-Links
STEPS: the sixteen pitches, four to a row. SETUP: ROOT, SCALE, RANGE, OCTAVE; PATH, GATE LEN, X DIR, Y DIR; X LOCK, Y LOCK. The gate pads are touched on the screen.
