#!/usr/bin/env python3
"""200 SERIES's cards: one layout per module type, in mm from the card's top left (core/tools/items.py has the parts).
Each card follows its hardware panel's own arrangement (pack.json: "geometry": "faithful"). The panels are rendered in Blender from these
layouts (tools/blender/render.sh), so run that again after any change here: pack.py refuses a picture that does not match its layout.
    PYTHONPATH=<modularmpc>/core/tools python3 tools/cards.py --check <modules.txt>      (sdk/tools/modcheck.py does this)"""
import sys
from items import J, S, K, W_, L, T, R
from cardlib import PX, UNIT_PX, CARD_H_PX, STRIP_H_PX, U, H, STRIP, check

W = 1.5 * U                                        # both cards: 104.35 mm
RULE = 10.4                                        # the rule under the title, as on every panel of the series

def head(title):
    return [dict(T(title, W / 2, 6.0, 2.7, pill=True), span=(0, W)), R(0, RULE, W, RULE)]

def jack(name, x, y, out=False, style="nickel"):
    return dict(J(name, x, y, None), out=out, style=style)

def legend(text, x, y, size=2.9, align="c", case="upper"):
    return dict(T(text, x, y, size, align=align), case=case)

def switch(name, x, y, colour):
    return dict(W_(name, x, y, [1, 0], ["ON", "OFF"]), colour=colour)      # up is on

def knob(name, x, y, d, style):
    return dict(K(name, x, y, d), style=style)

def fader(name, x, y0, y1):
    return dict(S(name, x, y0, y1), y=(y0 + y1) / 2)

# --- 205: one of the two matrices of the dual panel (a card holds 32 controls; the whole panel has 50) ------------------------
MX = [11.0 + 19.0 * i for i in range(5)]                 # the inputs are the columns
MY = [36.4 + 18.5 * o for o in range(4)]                 # the outputs are the rows
OX = [22.5 + 16.4 * o for o in range(4)]
CARD_205 = (head("205 MATRIX MIXER")
    + [legend("SIGNAL", 8.4, 15.8), legend("OUT", 8.4, 19.6), R(81.6, RULE, 81.6, 26.6), R(0, 26.6, W, 26.6)]
    + [jack("OUT " + "ABCD"[o], OX[o], 20.0, out=True) for o in range(4)]
    + [legend("ABCD"[o], OX[o] - 6.0, 22.4) for o in range(4)]
    + [jack("MONITOR OUT", 98.6, 20.0, out=True), legend("monitor", 88.2, 22.4, 2.4, case="lower")]
    + [knob("%d>%s" % (i + 1, "ABCD"[o]), MX[i], MY[o], 15.2, "red" if o % 2 == 0 else "navy") for o in range(4) for i in range(5)]
    + [legend("ABCD"[o], 99.2, MY[o], 3.2) for o in range(4)]
    + [R(0, 102.2, W, 102.2)]
    + [jack("IN %d" % (i + 1), MX[i] - 4.2, 109.4) for i in range(5)]
    + [switch("%d MON" % (i + 1), MX[i] + 5.0, 109.4, "yellow") for i in range(5)]
    + [legend(str(i + 1), MX[i] + 0.4, 113.6, 3.0) for i in range(5)]
    + [legend("MON", 99.6, 109.4, 2.2), R(0, 117.2, W, 117.2)])

# --- 207: the mixer of the panel; its bottom row, the microphone preamp, has no use in a rack without an audio input --------------
CX = [11.2, 26.8, 42.4, 61.9, 77.5, 93.1]
MID = (CX[2] + CX[3]) / 2                                # the scale's numbers stand between C and D
CARD_207 = (head("207 MIXER")
    + [R(34.6, RULE, 34.6, 28.6), R(0, 28.6, W, 28.6), R(0, 45.6, W, 45.6)]
    + [jack("L EXP IN", CX[0], 20.0), jack("R EXP IN", CX[1], 20.0), legend("L", CX[0] - 6.0, 17.0), legend("R", CX[1] - 6.0, 17.0),
       legend("EXPANSION IN", (CX[0] + CX[1]) / 2, 26.1)]
    + [jack("MONITOR OUT", CX[2], 20.0, out=True), legend("monitor", CX[2] + 0.6, 26.1, 2.7, case="lower")]
    + [jack("L OUT", 69.7, 20.0, out=True), jack("R OUT", CX[5], 20.0, out=True), legend("L", 63.4, 15.4), legend("R", 86.8, 15.4),
       R(62.4, 20.0, 65.2, 20.0), R(85.8, 20.0, 88.6, 20.0), legend("SIGNAL OUTPUTS", 81.4, 26.1)]
    + [jack("A PAN CV", CX[0], 35.0, style="banana"), jack("F PAN CV", CX[5], 35.0, style="banana")]
    + [knob("%s PAN" % c, CX[k], 35.2, 10.6, "blue") for k, c in ((1, "B"), (2, "C"), (3, "D"), (4, "E"))]
    + [legend("CHANNEL ASSIGNMENT", MID, 43.2), dict(R(4.0, 43.2, 17.0, 43.2), arrow=True), dict(R(W - 4.0, 43.2, W - 17.0, 43.2), arrow=True)]
    + [L("A LEFT", CX[0] - 6.4, 47.9), L("A RIGHT", CX[0] + 6.4, 47.9), L("F LEFT", CX[5] - 6.4, 47.9), L("F RIGHT", CX[5] + 6.4, 47.9)]
    + [fader("%s LEVEL" % c, CX[k], 47.2, 85.6) for k, c in enumerate("ABCDEF")]
    + [legend("LEVEL", 34.6, 88.2, 2.5), legend("ADJUSTMENTS", 70.6, 88.2, 2.5), R(0, 90.8, W, 90.8), R(0, 100.2, W, 100.2), R(0, 109.6, W, 109.6)]
    + [switch("%s PROG" % c, CX[k], 95.5, "blue") for k, c in enumerate("ABCDEF")] + [legend("PROG", MID, 97.6)]
    + [switch("%s MON" % c, CX[k], 104.9, "yellow") for k, c in enumerate("ABCDEF")] + [legend("MON", MID, 107.0)]
    + [jack("IN %s" % c, CX[k], 115.6) for k, c in enumerate("ABCDEF")]
    + [legend(c, CX[k] - 6.0, 112.6) for k, c in enumerate("ABCDEF")] + [legend("IN-", MID - 1.4, 115.2, 2.5), legend("PUTS", MID - 0.4, 118.4, 2.5)])

CARDS = {"205 MATRIX MIXER": (1.5, CARD_205), "207 MIXER": (1.5, CARD_207)}

if __name__ == "__main__":
    if len(sys.argv) > 2 and sys.argv[1] == "--check":
        sys.exit(1 if check(CARDS, sys.argv[2]) else 0)
