#!/usr/bin/env python3
"""SYS-55's cards: our own layouts (mm from a card's top left; core/tools/items.py), not the panels of the modules they model.
    python3 tools/cards.py --check build/modules.txt"""
import sys
from items import J, S, K, W_, B, T, R, L
from cardlib import PX, UNIT_PX, CARD_H_PX, STRIP_H_PX, U, H, TOPJ, BOTJ, F0, F1, STRIP, check

def head(title, units):
    return [dict(T(title, units * U / 2, 15.5, 3.0, pill=True), span=(0, units * U))]

def jacks(y, *pairs, out=False):
    """(engine name, x[, label]) along a row; out: drawn on the card's output plate."""
    return [dict(J(p[0], p[1], y, p[2] if len(p) > 2 else p[0]), out=out) for p in pairs]

def amount(name, x, y, d=11, label=None):          # a -1..+1 style amount, lit from its middle
    return K(name, x, y, d, label, marks=["", "", ""] if label is None else ["-", "0", "+"])

# Half units are 34.8 mm wide, units 69.6. Jacks keep 15 mm or more between centres, faders and small knobs 10 mm of their own,
# and nothing sits between 11 and 20 mm from the top (the tap area that gives a card the Q-Links).
W1 = (10.0, 26.4, 43.0, 59.6)                      # four columns of a one-unit card
W05 = (9.4, 25.4)                                  # two of a half-unit one

def bank907():
    xs = [11.0 + 13.0 * i for i in range(10)]
    names = ["LOW PASS"] + ["%d HZ" % h for h in (250, 350, 500, 700, 1000, 1400, 2000, 2800)] + ["HIGH PASS"]
    shown = ["LP"] + ["250", "350", "500", "700", "1K", "1.4K", "2K", "2.8K"] + ["HP"]
    return [S(n, x, 40, 96, l) for n, x, l in zip(names, xs, shown)] + [
        T("HZ", 3.0 * U / 2 - 4, 101, 2.0)] + jacks(BOTJ, ("SIGNAL IN", 11.0, "IN")) + jacks(BOTJ, ("SIGNAL OUT", 128.0, "OUT"), out=True)

def seq960():
    """The 960: eight columns of three step pots with their lamps and jacks; the row outputs on the left; the clock on the right."""
    xs = [34.0 + 26.0 * i for i in range(8)]
    rows = (("A", 36), ("B", 52), ("C", 68))
    out = [T(str(i + 1), x, 26, 2.4) for i, x in enumerate(xs)]
    out += [K("%s %d" % (r, i + 1), x, y, 11) for r, y in rows for i, x in enumerate(xs)]
    out += [L("STEP %d" % (i + 1), x, 79, (250, 60, 40)) for i, x in enumerate(xs)]
    out += jacks(92, *[("STEP IN %d" % (i + 1), x, "IN") for i, x in enumerate(xs)])
    out += jacks(110, *[("STEP OUT %d" % (i + 1), x, "OUT") for i, x in enumerate(xs)])
    out += [dict(J("%s OUT" % r, 12, y, r), out=True) for r, y in rows]
    out += jacks(92, ("START IN", 12, "START")) + jacks(110, ("STOP IN", 12, "STOP"))
    out += [K("CLOCK", 242, 34, 13, "CLOCK"), W_("RUN", 266, 34, [0, 1], ["STOP", "RUN"])]
    out += [W_("RANGE %s" % r, x, 55, [0, 1, 2], ["X1", "X2", "X4"], label=r) for r, x in (("A", 236), ("B", 250), ("C", 264))]
    out += [W_("CLOCK RANGE", 236, 80, [0, 1, 2, 3, 4], ["1/4", "1", "4", "16", "64"], label="RATE"),
            W_("TIMING", 262, 76, [0, 1], ["OFF", "C"], label="TIMING")]
    out += jacks(111, ("CLOCK CV IN", 236, "CV")) + jacks(96, ("SHIFT IN", 262, "SHIFT")) + jacks(111, ("CLOCK OUT", 262, "CLOCK"))
    return out

def bank914():
    xs = [12.0 + 14.0 * i for i in range(14)]
    names = ["LOW PASS"] + ["%d HZ" % h for h in (125, 175, 250, 350, 500, 700, 1000, 1400, 2000, 2800, 4000, 5600)] + ["HIGH PASS"]
    shown = ["LP", "125", "175", "250", "350", "500", "700", "1K", "1.4K", "2K", "2.8K", "4K", "5.6K", "HP"]
    return [S(n, x, 40, 96, l) for n, x, l in zip(names, xs, shown)] + jacks(BOTJ, ("SIGNAL IN", xs[0], "IN")) + jacks(BOTJ, ("SIGNAL OUT", xs[-1], "OUT"), out=True)

CARDS = {
    "921": (1, head("921", 1) + jacks(TOPJ + 2, ("SINE", W1[0], "SINE"), ("TRIANGLE", W1[1], "TRI"), ("SAWTOOTH", W1[2], "SAW"), ("PULSE", W1[3], "PULSE"), out=True) + [
        W_("RANGE", 10, 68, [0, 1, 2, 3, 4, 5, 6], ["LO", "32'", "16'", "8'", "4'", "2'", "1'"], label="RANGE"),
        K("FREQUENCY", 44, 56, 20, "FREQUENCY", marks=["-", "0", "+"]), K("WIDTH", 50, 83, 12, "WIDTH"),
        amount("WIDTH CV", 35, 98, 8, None)]
        + jacks(BOTJ, ("FREQ IN 1", W1[0], "FREQ 1"), ("FREQ IN 2", W1[1], "FREQ 2"), ("PW IN", W1[2], "PW"), ("SYNC IN", W1[3], "SYNC"))),
    "904A": (1, head("904A", 1) + jacks(TOPJ + 2, ("SIGNAL IN", W1[0], "IN")) + jacks(TOPJ + 2, ("LOW PASS OUT", W1[3], "OUT"), out=True) + [
        W_("RANGE", 13, 66, [0, 1, 2], ["1", "2", "3"], label="RANGE"),
        K("FIXED CONTROL VOLTAGE", 45, 58, 20, "FIXED CV", marks=["-6", "0", "+6"]), K("REGENERATION", 45, 87, 13, "REGEN")]
        + jacks(BOTJ, ("CONTROL IN 1", W1[0], "CV 1"), ("CONTROL IN 2", W1[1], "CV 2"), ("CONTROL IN 3", W1[2], "CV 3"))),
    "904B": (1, head("904B", 1) + jacks(TOPJ + 2, ("SIGNAL IN", W1[0], "IN")) + jacks(TOPJ + 2, ("HIGH PASS OUT", W1[3], "OUT"), out=True) + [
        W_("RANGE", 13, 66, [1, 0], ["HIGH", "LOW"], label="RANGE"),
        K("FIXED CONTROL VOLTAGE", 45, 58, 20, "FIXED CV", marks=["-6", "0", "+6"]), K("REGENERATION", 45, 87, 13, "REGEN")]
        + jacks(BOTJ, ("CONTROL IN 1", W1[0], "CV 1"), ("CONTROL IN 2", W1[1], "CV 2"), ("CONTROL IN 3", W1[2], "CV 3"))),
    "902": (1, head("902", 1) + jacks(TOPJ + 2, ("SIGNAL IN 1", W1[0], "IN +"), ("SIGNAL IN 2", W1[1], "IN -")) + jacks(TOPJ + 2, ("OUTPUT INV", W1[2], "INV"), ("OUTPUT", W1[3], "OUT"), out=True) + [
        K("FIXED CONTROL VOLTAGE", 33, 62, 20, "FIXED CV"), W_("RESPONSE", 58, 66, [0, 1], ["LIN", "EXP"], label="RESPONSE")]
        + jacks(BOTJ, ("CONTROL IN 1", W1[0], "CV 1"), ("CONTROL IN 2", W1[1], "CV 2"), ("CONTROL IN 3", W1[2], "CV 3"))),
    "911": (1, head("911", 1) + jacks(TOPJ + 2, ("TRIGGER IN", W1[0], "TRIG")) + jacks(TOPJ + 2, ("OUTPUT", W1[3], "OUT"), out=True) + [
        S("T1 ATTACK", W1[0], 43, 100, "T1"), S("T2 DECAY", W1[1], 43, 100, "T2"), S("E SUS", W1[2], 43, 100, "E SUS"),
        S("T3 RELEASE", W1[3], 43, 100, "T3"), T("ATTACK", W1[0], 108, 2.0), T("DECAY", W1[1], 108, 2.0), T("SUSTAIN", W1[2], 108, 2.0),
        T("RELEASE", W1[3], 108, 2.0)]),
    "CP3A": (1, head("CP3A", 1) + jacks(TOPJ + 2, ("INPUT 1", W1[0], "1"), ("INPUT 2", W1[1], "2"), ("INPUT 3", W1[2], "3"), ("INPUT 4", W1[3], "4")) + [
        S("LEVEL 1", W1[0], 43, 92, "1"), S("LEVEL 2", W1[1], 43, 92, "2"), S("LEVEL 3", W1[2], 43, 92, "3"), S("LEVEL 4", W1[3], 43, 92, "4"),
        K("MASTER", 14, 104, 13, "MASTER")]
        + jacks(BOTJ, ("OUTPUT +", W1[2], "OUT +"), ("OUTPUT -", W1[3], "OUT -"), out=True)),
    "903A": (0.5, head("903A", 0.5) + [K("LEVEL", U / 4, 44, 16, "LEVEL")]
        + jacks(87, ("WHITE NOISE", U / 4, "WHITE"), out=True) + jacks(109, ("PINK NOISE", U / 4, "PINK"), out=True)),
    "907": (2, head("907", 2) + bank907()),
    "995": (0.5, head("995", 0.5) + [K("LEVEL %d" % (n + 1), U / 4, 30 + 35 * n, 11, "LEVEL") for n in range(3)] + [
        j for n in range(3) for j in (dict(J("INPUT %d" % (n + 1), W05[0], 44 + 35 * n, "IN"), out=False), dict(J("OUTPUT %d" % (n + 1), W05[1], 44 + 35 * n, "OUT"), out=True))]),
    "911A": (1, head("911A", 1) + jacks(TOPJ + 2, ("TRIG IN 1", W1[0], "IN 1"), ("TRIG IN 2", W1[1], "IN 2"))
        + jacks(TOPJ + 2, ("TRIG OUT 1", W1[2], "OUT 1"), ("TRIG OUT 2", W1[3], "OUT 2"), out=True) + [
        K("DELAY 1", 18, 58, 17, "DELAY 1"), K("DELAY 2", 51, 58, 17, "DELAY 2"),
        W_("COUPLING", 27, 95, [0, 1, 2], ["OFF", "PARALLEL", "SERIES"], label="COUPLING")]),
    "912": (1, head("912", 1) + jacks(TOPJ + 2, ("SIGNAL IN", W1[0], "IN")) + jacks(TOPJ + 2, ("ENVELOPE OUT", W1[2], "ENV"), ("TRIGGER OUT", W1[3], "TRIG"), out=True) + [
        W_("RESPONSE", 12, 66, [0, 1, 2], ["SHORT", "MED", "LONG"], label="RESPONSE"),
        K("THRESHOLD", 48, 66, 17, "THRESHOLD")] + jacks(BOTJ, ("CONTROL IN", W1[2], "CONTROL"))),
    "960": (4, head("960", 4) + seq960()),
    "961": (1, head("961", 1) + jacks(TOPJ + 2, ("AUDIO IN", W1[0], "AUDIO")) + jacks(TOPJ + 2, ("TRIG OUT A", W1[2], "TRIG A"), ("TRIG OUT B", W1[3], "TRIG B"), out=True) + [
        K("SENSITIVITY", 35, 52, 13, "SENSITIVITY"),
        K("SWITCH-ON TIME 1", 43, 82, 10, "TIME"), K("SWITCH-ON TIME 2", 43, 110, 10, "TIME")]
        + jacks(82, ("IN 1A", W1[0], "1A"), ("IN 1B", W1[1], "1B"), ("OUT 1", W1[3], "OUT 1"))
        + jacks(110, ("IN 2A", W1[0], "2A"), ("IN 2B", W1[1], "2B"), ("OUT 2", W1[3], "OUT 2"))),
    "962": (1, head("962", 1) + jacks(TOPJ + 2, ("SIGNAL IN 1", W1[0], "IN 1"), ("SIGNAL IN 2", W1[1], "IN 2"), ("SIGNAL IN 3", W1[2], "IN 3"))
        + jacks(TOPJ + 2, ("OUTPUT", W1[3], "OUT"), out=True)
        + [L("LAMP %d" % (n + 1), x, 47, (250, 60, 40)) for n, x in enumerate(W1[:3])]
        + [B("STAGE %d" % (n + 1), x, 62, str(n + 1)) for n, x in enumerate(W1[:3])]
        + jacks(88, ("TRIG IN 1", W1[0], "IN 1"), ("TRIG IN 2", W1[1], "IN 2"), ("TRIG IN 3", W1[2], "IN 3"), ("SHIFT IN", W1[3], "SHIFT"))
        + jacks(110, ("TRIG OUT 1", W1[0], "OUT 1"), ("TRIG OUT 2", W1[1], "OUT 2"), ("TRIG OUT 3", W1[2], "OUT 3"))),
    "905": (0.5, head("905", 0.5) + jacks(TOPJ + 2, ("SIGNAL OUT", U / 4, "OUT"), out=True) + [K("REVERBERATION", U / 4, 64, 17, "REVERB")]
        + jacks(BOTJ, ("SIGNAL IN", U / 4, "IN"))),
    "914": (3, head("914", 3) + bank914()),
    "MIDI-CV": (0.5, [
        K("TRANSPOSE", U / 4, 27, 14, "TRANSPOSE", marks=["-2", "0", "+2"], steps=5),
        K("BEND RANGE", U / 4, 47.5, 14, "BEND", marks=["0", "12"], steps=13),
        K("PORTAMENTO", U / 4, 68, 14, "PORTA", marks=["0", "10"])] + [
        dict(J(n, 9 + 17 * (i // 3), 87.5 + 11.5 * (i % 3), n.replace("VELOCITY", "VEL")), out=True) for i, n in enumerate(("CV", "GATE", "TRIG", "VELOCITY", "MOD", "BEND"))] + [
        dict(kind="frame", x0=2.6, y0=78.4, x1=16.0, y1=115.0), dict(kind="tag", text="KYBD BUS", x=14.5, y=118.0, size=2.1)]),
}

if __name__ == "__main__":
    if len(sys.argv) > 2 and sys.argv[1] == "--check":
        sys.exit(1 if check(CARDS, sys.argv[2]) else 0)
