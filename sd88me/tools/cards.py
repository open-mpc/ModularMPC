#!/usr/bin/env python3
"""SD88ME's cards: one layout per module type, in mm from the card's top left (core/tools/items.py has the parts). The look is drawn by
tools/panel_look.py from these layouts.
    PYTHONPATH=core/tools python3 sd88me/tools/cards.py --check <modules.txt>      (sdk/tools/modcheck.py does this)"""
import sys
from items import J, K, W_, T, L, KL, KEY, CAP, RING, G as G_
from panel_layout import Box
from cardlib import PX, UNIT_PX, CARD_H_PX, STRIP_H_PX, U, H, TOPJ, BOTJ, F0, F1, STRIP, check

ORANGE = (255, 90, 26)

def head(title, units, sections, title_x=10.0, right=None):
    """The module's name (large, at the left) and each section's span and plate (no heading button: touching a control gives the Q-Links its section)."""
    import importlib.util, os
    spec = importlib.util.spec_from_file_location("sd88me_panel_look_w", os.path.join(os.path.dirname(os.path.abspath(__file__)), "panel_look.py"))
    look = importlib.util.module_from_spec(spec); spec.loader.exec_module(look)
    w = look.width(title, "big", 5.2, 0.03)                     # (mm: the name is drawn from 10 mm, so its centre is here)
    return [T(title, (title_x if right is None else right - 13.5 - w) + w / 2, 8.2 if right is None else 11.0, 5.2)] + [dict(T(name, (x0 + x1) / 2, 16.4, 2.3, pill=True), span=(x0, x1), plate=(y0, y1), strip=False) for name, x0, x1, y0, y1 in sections]

def jacks(y, names, x0=10.0, step=15.4, out=False):
    """(engine name, label) along a row."""
    return [dict(J(n, x0 + step * k, y, lab), out=out) for k, (n, lab) in enumerate(names)]

def cartesian():
    """One grid of gaps: 4 mm round the card, 2.5 mm between every two panels, jack panels 12 mm tall (top and bottom bands), the knob grid
    square between them, a corner cell for each pair of keys, the SEQ CV jack and the PATH knob."""
    W = 3.0 * U
    G, M = 2.5, 4.0                                    # the gap between panels, the margin round the card
    KEYS = 19.4                                        # a corner cell: two keys side by side
    pitch_x, pitch_y, ring = 20.0, 21.0, 6.5
    f = Box(W, H, M, G)                                # (core/tools/panel_layout.py: panels are docked, the gap is taken for you)
    ycol = f.left(KEYS)                                # the left column: Y's keys, then its jacks
    gcol = f.left(3 * pitch_x + 2 * (ring + 4.6))      # the grid's column
    rcol = f.left(KEYS)                                # the right-hand cell column
    setup = f.box                                      # what remains is the setup panel
    top, bot = (M, M + 12.0), (H - M - 12.0, H - M)    # the jack bands (y)
    gy0, gy1 = top[1] + G, bot[0] - G                  # the grid panel's rows
    gx0, gx1 = gcol[0], gcol[2]
    cols = [gx0 + ring + 4.6 + pitch_x * c for c in range(4)]
    rows = [(gy0 + gy1) / 2 + (r - 1.5) * pitch_y for r in range(4)]
    rx0, rx1, sx0 = rcol[0], rcol[2], setup[0]
    sections = [("STEPS", gx0 - 4.0, gx1 + 4.0, gy0, gy1), ("SETUP", sx0 - 4.0, W + 4.0, top[1] + G, bot[1])]
    it = head("CARTESIAN", 3.0, sections, right=W - M)
    ycx, rcx = M + KEYS / 2, rx0 + KEYS / 2
    jy_top, jy_bot = top[0] + 7.4, bot[1] - 4.6        # a jack row in a band: its label above, the panel's edge beyond the socket
    def jack(name, label, x, y, group, out, box):
        return dict(J(name, x, y, label), out=out, plate=group, plate_box=box)
    for n in range(16):                       # the grid: one knob a step. Its ring lights when the step plays; the cap in its centre is the gate (tap it)
        cx, cy = cols[n % 4], rows[n // 4]
        it += [K("PITCH %d" % (n + 1), cx, cy, 11.5), CAP("GATE %d" % (n + 1), cx, cy, "PITCH %d" % (n + 1)), RING("STEP %d" % (n + 1), cx, cy, ORANGE)]
    # the corners: Y's two keys top left, X's bottom right (the name is on the key), SEQ CV top right, PATH bottom left
    ky_t, ky_b = top[1] - 4.2, bot[0] + 4.2               # (each pair flush with its band's inner edge: the top one clears the screw)
    for name, x, y in (("Y DIR", ycx - 5.0, ky_t), ("Y LOCK", ycx + 5.0, ky_t), ("X DIR", rcx - 5.0, ky_b), ("X LOCK", rcx + 5.0, ky_b)):
        it.append(KEY(name, x, y))
    it.append(dict(K("PATH", ycx, ky_b + 0.2, 10.0, None, marks=["GRID", "ROWS", "R+C", "SPRL"], steps=4), mro=3.0))
    it.append(T("PATH", ycx, bot[1] - 0.2, 1.9))
    it.append(jack("SEQ CV", "SEQ CV", rcx, jy_top, "seqcv", True, (rx0, top[0], rx1, top[1])))
    # the jack panels: Y down the left and each row's pitch down the right, as tall as the grid; X along the bottom and each column's pitch along the top, as wide as it
    ybox, rbox = (M, gy0, M + KEYS, gy1), (rx0, gy0, rx1, gy1)
    cbox, xbox = (gx0, top[0], gx1, top[1]), (gx0, bot[0], gx1, bot[1])
    for r, (n, lab) in enumerate((("Y CLK", "Y CLK"), ("Y RESET", "Y RST"), ("Y DIR IN", "Y DIR"), ("Y LOCK IN", "Y LOCK"))):
        it.append(jack(n, lab, ycx, rows[r], "y", False, ybox))
        it.append(jack("ROW %d" % (r + 1), "ROW %d" % (r + 1), rcx, rows[r], "rows", True, rbox))
    for c, (n, lab) in enumerate((("X CLK", "X CLK"), ("X RESET", "X RST"), ("X DIR IN", "X DIR"), ("X LOCK IN", "X LOCK"))):
        it.append(jack(n, lab, cols[c], jy_bot, "x", False, xbox))
        it.append(jack("COL %d" % (c + 1), "COL %d" % (c + 1), cols[c], jy_top, "cols", True, cbox))
    # SETUP: the outputs along the top, three knobs, then the quantizer (ROOT and SCALE: the chosen name lights on the knob) with its CV jacks and Q IN beneath
    ix0, ix1 = sx0 + G, W - M - G                      # inside the setup panel
    cx = (ix0 + ix1) / 2
    obox = (ix0, top[1] + 2 * G, ix1, top[1] + 2 * G + 12.0)
    for k, n in enumerate(("PITCH", "GATE", "TRIG")):                       # the outputs: the quantized pitch, the gate, a trigger on each step
        it.append(jack(n, n, cx + (k - 1) * 16.0, obox[1] + 7.4, "out", True, obox))
    for name, dx, marks in (("RANGE", -20.0, ["1", "3", "5"]), ("OCTAVE", 0.0, ["-2", "0", "+2"]), ("GATE LEN", 20.0, ["FULL", "50", "10"])):
        it.append(K(name, cx + dx, 48.2, 12.5, name, marks=marks, steps=5))
    it.append(T("QUANTIZER", cx, 66.0, 1.9))
    it.append(KL("ROOT", cx - 22.0, 86.0, 13.0, ["C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"]))
    it.append(KL("SCALE", cx + 14.4, 86.0, 14.0, ["CHR", "MAJ", "MIN", "HRM", "MEL", "DOR", "PHR", "LYD", "MIX", "LOC", "PMJ", "PMN", "BLU", "WHL", "DIM", "R+5"]))
    mbox = (ix0, bot[1] - G - 15.2, ix1, bot[1] - G)
    for dx, (n, lab) in ((-20.0, ("ROOT CV", "ROOT")), (0.0, ("Q IN", "Q IN")), (20.0, ("SCALE CV", "SCALE"))):
        it.append(dict(jack(n, lab, cx + dx, mbox[1] + 7.4, "mod", False, mbox), normal="SEQ CV" if n == "Q IN" else None))      # Q IN hears SEQ CV: the pill under it names it
    return (3.0, it)

def panels(items, width):
    """The boxes this pack draws on a card (modcheck's even-gaps check): each jack group's plate and each section's plate."""
    out = []
    for i in items:
        if i.get("plate_box") and tuple(i["plate_box"]) not in out:
            out.append(tuple(i["plate_box"]))
        if i["kind"] == "text" and i.get("pill") and "span" in i:         # (panel_look.py draws a section's plate 4 mm in from its span)
            x0, x1 = i["span"]; out.append((max(x0, 0) + 4.0, i["plate"][0], min(x1, width) - 4.0, i["plate"][1]))
    return out

CARDS = {"CARTESIAN": cartesian()}

if __name__ == "__main__":
    if len(sys.argv) > 2 and sys.argv[1] == "--check":
        sys.exit(1 if check(CARDS, sys.argv[2]) else 0)
