#!/usr/bin/env python3
"""EXAMPLE's cards: one layout per module type, in mm from the card's top left (core/tools/items.py has the parts).
A card is the module's face, and what the rack draws, so it follows the rules of sdk/docs/CONTRACT.md section 5:
jacks where the module reads best (the usual rows are outputs along the top, TOPJ, inputs along the bottom, BOTJ), 15 mm or more between jack centres, nothing but the header
between 11 and 20 mm from the top (that strip is the touch area that gives a card the Q-Links), names exactly as the engine's.
    PYTHONPATH=core/tools python3 sdk/template/tools/cards.py --check <modules.txt>      (sdk/tools/modcheck.py does this)"""
import sys
from items import J, S, K, W_, B, T, L, R
from cardlib import PX, UNIT_PX, CARD_H_PX, STRIP_H_PX, U, H, TOPJ, BOTJ, F0, F1, STRIP, check

def head(title, units):
    return [dict(T(title, units * U / 2, 15.5, 3.0, pill=True), span=(0, units * U))]

def jacks(y, *pairs, out=False):
    """(engine name, x[, label]) along a row; out: drawn on the card's output plate."""
    return [dict(J(p[0], p[1], y, p[2] if len(p) > 2 else p[0]), out=out) for p in pairs]

W1 = (10.0, 26.4, 43.0, 59.6)                      # four columns of a one-unit card (jacks 16 mm apart or more)
W05 = (9.4, 25.4)                                  # two of a half-unit one

CARDS = {
    # (width in units, items): half units are 34.8 mm wide, units 69.6
    "ATTEN": (0.5, head("ATTEN", 0.5)
        + jacks(TOPJ + 2, ("OUT", W05[0]), ("INV", W05[1]), out=True)
        + [K("GAIN", U / 4, 52, 15, "GAIN", marks=["-", "0", "+"]), K("OFFSET", U / 4, 80, 12, "OFFSET", marks=["-", "0", "+"])]
        + jacks(BOTJ, ("IN", U / 4))),
    "LFO": (1, head("LFO", 1)
        + [L("RATE", W1[0], TOPJ + 2)] + jacks(TOPJ + 2, ("OUT", W1[2]), ("UNI", W1[3]), out=True)
        + [K("RATE", 21, 58, 22, "RATE"), W_("SHAPE", 54, 60, [0, 1, 2], ["TRI", "SAW", "SQR"], label="SHAPE"),
           K("DEPTH", 53, 90, 12, "DEPTH")]
        + jacks(BOTJ, ("RATE", W1[0], "RATE IN"), ("RESET", W1[1]))),
}

if __name__ == "__main__":
    if len(sys.argv) > 2 and sys.argv[1] == "--check":
        sys.exit(1 if check(CARDS, sys.argv[2]) else 0)
