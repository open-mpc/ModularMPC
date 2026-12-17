#!/usr/bin/env python3
"""SD88ME's cards: one layout per module type, in mm from the card's top left (core/tools/items.py has the parts). The look is drawn by
tools/panel_look.py from these layouts.
    PYTHONPATH=core/tools python3 sd88me/tools/cards.py --check <modules.txt>      (sdk/tools/modcheck.py does this)"""
import sys
from items import J, K, W_, T, L
from cardlib import PX, UNIT_PX, CARD_H_PX, STRIP_H_PX, U, H, TOPJ, BOTJ, F0, F1, STRIP, check

ORANGE = (255, 90, 26)

def head(title, units, sections):
    """The module's name (large, at the left) and a pill over each section's heading (a tap on it gives the Q-Links that section)."""
    import importlib.util, os
    spec = importlib.util.spec_from_file_location("sd88me_panel_look_w", os.path.join(os.path.dirname(os.path.abspath(__file__)), "panel_look.py"))
    look = importlib.util.module_from_spec(spec); spec.loader.exec_module(look)
    w = look.width(title, "big", 5.2, 0.03)                     # (mm: the name is drawn from 10 mm, so its centre is here)
    return [T(title, 10.0 + w / 2, 8.2, 5.2)] + [dict(T(name, (x0 + x1) / 2, 16.4, 2.3, pill=True), span=(x0, x1), plate=(y0, y1)) for name, x0, x1, y0, y1 in sections]

def jacks(y, names, x0=10.0, step=15.4, out=False):
    """(engine name, label) along a row."""
    return [dict(J(n, x0 + step * k, y, lab), out=out) for k, (n, lab) in enumerate(names)]

def cartesian():
    W = 3.5 * U
    sections = [("STEPS", 18.0, 138.0, 36.0, 102.0), ("SETUP", 154.0, W, 22.5, 118.5)]
    it = head("CARTESIAN", 3.5, sections)
    rows = [46.0 + 16.0 * r for r in range(4)]
    cols = [36.0 + 26.0 * c for c in range(4)]
    def jack(name, label, x, y, group, out, box=None):
        d = dict(J(name, x, y, label), out=out, plate=group)
        if box: d["plate_box"] = box
        return d
    for n in range(16):                       # the grid: a pitch knob and a gate pad for each step; the pad holds the step's lamp
        cx, cy = cols[n % 4], rows[n // 4]
        it += [K("PITCH %d" % (n + 1), cx, cy, 11.0), W_("GATE %d" % (n + 1), cx + 13.0, cy + 2.4, [0, 1], ["OFF", "ON"]),
               L("STEP %d" % (n + 1), cx + 13.0, cy + 2.4, ORANGE)]
    for name, x, y, marks, steps in (("RANGE", 172.0, 56.0, ["1", "2", "3", "4", "5"], 5), ("OCTAVE", 198.0, 56.0, ["-2", "-1", "0", "+1", "+2"], 5),
                                     ("PATH", 224.0, 56.0, ["GRID", "ROWS", "R+C", "SPIRAL"], 4), ("ROOT", 172.0, 84.0, ["C", "F#", "B"], 12),
                                     ("SCALE", 198.0, 84.0, None, 16), ("GATE LEN", 224.0, 84.0, ["FULL", "75", "50", "25", "10"], 5)):
        it.append(K(name, x, y, 11.0, name, marks=marks, steps=steps))
    for name, x, y in (("X DIR", 219.5, 32.0), ("X LOCK", 232.5, 32.0), ("Y DIR", 219.5, 106.0), ("Y LOCK", 232.5, 106.0)):    # X's pair at the top, Y's at the bottom
        it.append(W_(name, x, y, [0, 1], ["OFF", "ON"], label=name))
    # jacks beside what they act on: Y down the left and the pitch of each row at its end; X along the bottom, the pitch of each column along the top
    for r, (n, lab) in enumerate((("Y CLK", "Y CLK"), ("Y RESET", "Y RST"), ("Y DIR IN", "Y DIR"), ("Y LOCK IN", "Y LOCK"))):
        it.append(jack(n, lab, 10.0, rows[r], "y", False))
        it.append(jack("ROW %d" % (r + 1), "ROW %d" % (r + 1), 143.5, rows[r], "rows", True))
    for c, (n, lab) in enumerate((("X CLK", "X CLK"), ("X RESET", "X RST"), ("X DIR IN", "X DIR"), ("X LOCK IN", "X LOCK"))):
        it.append(jack(n, lab, cols[c], 113.5, "x", False))
        it.append(jack("COL %d" % (c + 1), "COL %d" % (c + 1), cols[c], 29.0, "cols", True))
    for k, n in enumerate(("PITCH", "GATE", "TRIG")):                      # the module's own outputs, then the notes' two CV inputs, in the panel
        it.append(jack(n, n, 172.0 + 17.0 * k, 32.0, "out", True))
    for k, (n, lab) in enumerate((("ROOT CV", "ROOT"), ("SCALE CV", "SCALE"))):
        it.append(jack(n, lab, 172.0 + 26.0 * k, 108.0, "mod", False))
    return (3.5, it)

CARDS = {"CARTESIAN": cartesian()}

if __name__ == "__main__":
    if len(sys.argv) > 2 and sys.argv[1] == "--check":
        sys.exit(1 if check(CARDS, sys.argv[2]) else 0)
