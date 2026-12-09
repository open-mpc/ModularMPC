#!/usr/bin/env python3
"""BASICS EXTRA's cards: our own layouts (mm from a card's top left; core/tools/items.py), not the panels of the modules' makers."""
from items import J, S, K, W_, T
from cardlib import PX, UNIT_PX, CARD_H_PX, STRIP_H_PX, U, H, TOPJ, BOTJ, F0, F1, STRIP, check

def head(title, units):
    return [dict(T(title, units * U / 2, 15.5, 3.0, pill=True), span=(0, units * U))]

def jacks(y, *pairs, out=False):
    return [dict(J(p[0], p[1], y, p[2] if len(p) > 2 else p[0]), out=out) for p in pairs]

W1 = (10.0, 26.4, 43.0, 59.6)                      # four columns of a one-unit card
W05 = (9.4, 25.4)                                  # two of a half-unit one

CARDS = {
    "POLY LFO": (1, head("POLY LFO", 1) + jacks(TOPJ + 2, ("SIN", W1[0]), ("TRI", W1[1]), ("SAW", W1[2]), ("SQR", W1[3]), out=True) + [
        K("FREQ", 20, 55, 22, "RATE"), K("PW", 52, 54, 15, "PULSE WIDTH"),
        W_("RANGE", 22, 77, [1, 0], ["0 - 10 V", "+/- 5 V"], label="OUTPUT"), W_("INVERT", 48, 77, [1, 0], ["INV", "NORM"], label="SHAPE"),
        K("FM", 12, 94, 11, "FM", marks=["-", "0", "+"]), K("PW CV", 57.6, 94, 11, "PWM", marks=["-", "0", "+"])]
        + jacks(BOTJ, ("FM IN", W1[0], "FM"), ("CLOCK", W1[1]), ("RESET", W1[2]), ("PW IN", W1[3], "PW"))),
    "MIXER": (1, head("MIXER", 1) + jacks(TOPJ + 2, ("MIX OUT", W1[3], "MIX"), out=True) + jacks(TOPJ + 2, ("MIX CV", W1[1], "MIX CV"))
        + [K("MIX", W1[2], TOPJ + 4, 13, "MASTER")]
        + [S("LEVEL %d" % (n + 1), x, 45, 76, str(n + 1)) for n, x in enumerate(W1)]
        + jacks(91, *[("CV %d" % (n + 1), x, "CV %d" % (n + 1)) for n, x in enumerate(W1)])
        + jacks(BOTJ, *[("IN %d" % (n + 1), x, "IN %d" % (n + 1)) for n, x in enumerate(W1)])),
    "NOISE": (0.5, head("NOISE", 0.5)
        + jacks(45, ("WHITE", W05[0]), ("PINK", W05[1]), out=True) + jacks(72, ("RED", W05[0]), ("VIOLET", W05[1]), out=True)
        + jacks(99, ("BLUE", W05[0]), ("BLACK", W05[1]), out=True)),
}
