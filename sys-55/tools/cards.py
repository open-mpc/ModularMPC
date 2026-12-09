#!/usr/bin/env python3
"""The 900 Series' cards in the 1970s studio modular's manner (drawn by tools/moog_look.py): mm from a card's top left (core/tools/items.py).
Widths follow the originals': a one-unit-wide original is our half unit (160 px), the filters and the oscillator one unit.
Rotary selectors stand for the originals' multi-position switches; knobs carry printed dial scales.
    python3 tools/cards.py --check build/modules.txt"""
import sys
from items import J, K, W_, B, T, R, L, F
from cardlib import PX, UNIT_PX, CARD_H_PX, STRIP_H_PX, U, H, TOPJ, BOTJ, F0, F1, STRIP, check

TEN = [str(v) for v in range(11)]
DOTS = [None] * 11
TIME = ["2", "5", "10", "20", "50", "100", "200", "500", "1", "2", "5", "10"]
CV6 = ["-6", None, "-4", None, "-2", None, "0", None, "2", None, "4", None, "6"]
HALF = U / 2                       # 34.8 mm
MID = HALF / 2                     # a half unit's middle
LJ, RJ = 9.6, 25.2                 # a half unit's two jack columns

def timed(name, x, y, d=11.0, label=None):
    """A time knob (2 ms .. 10 s), M-SEC and SEC either side."""
    return dict(K(name, x, y, d, label, marks=TIME), sides=("M-SEC", "SEC"))

def env911():
    out = []
    for n, (name, mark) in enumerate((("T1 ATTACK", "T1"), ("T2 DECAY", "T2"), ("T3 RELEASE", "T3"), ("E SUS", "E SUS"))):
        x, y = (20.0, 50.0)[n % 2], 36.0 + 33.0 * (n // 2)
        out.append(T(mark, x - 12.0, y - 11.0, 2.9, align="l"))
        out.append(timed(name, x, y, 13.0) if n < 3 else K(name, x, y, 13.0, None, marks=TEN))
    return out + [J("TRIGGER IN", 17.0, 106.0, "TRIGGER"), J("OUTPUT", 52.0, 106.0, "OUTPUT")]

def amp902():
    xs = (10.0, 26.4, 43.0, 59.6)
    return [W_("RESPONSE", 17.0, 33.0, [0, 1], ["LIN", "EXP"], orient="h", label="CONTROL MODE"),
            T("FIXED", 51.0, 22.5, 2.2), T("CONTROL VOLTAGE", 51.0, 25.2, 2.2),
            K("FIXED CONTROL VOLTAGE", 51.0, 42.0, 14.0, None, marks=["0", "1", "2", "3", "4", "5", "6"]),
            F(1.4, 62.0, U - 1.4, 87.0), R(U / 2, 62.0, U / 2, 87.0), F(1.4, 89.0, U - 1.4, 114.0),
            T("INPUTS", 18.2, 65.6, 2.1), T("OUTPUTS", 51.3, 65.6, 2.1), T("CONTROL INPUTS", U / 2, 92.0, 2.1),
            J("SIGNAL IN 1", xs[0], 79.0), J("SIGNAL IN 2", xs[1], 79.0), J("OUTPUT", xs[2], 79.0), J("OUTPUT INV", xs[3], 79.0),
            T("+", 3.4, 79.0, 2.4), T("-", 33.0, 79.0, 2.6), T("+", 36.8, 79.0, 2.4), T("-", U - 3.2, 79.0, 2.6),
            J("CONTROL IN 1", 18.0, 105.0), J("CONTROL IN 2", 34.8, 105.0), J("CONTROL IN 3", 51.6, 105.0)]

def filt904(out, range_marks):
    return [T("FIXED CONTROL VOLTAGE", U / 2, 19.0, 2.1),
            K("FIXED CONTROL VOLTAGE", U / 2, 37.5, 17.0, None, marks=CV6),
            K("RANGE", 17.0, 73.0, 13.0, "FREQUENCY RANGE", marks=range_marks, steps=len(range_marks)),
            K("REGENERATION", 52.6, 73.0, 13.0, "REGENERATION", marks=TEN),
            T("SIGNAL INPUT", 11.3, 92.0, 1.95), T("SIGNAL OUTPUT", 58.3, 92.0, 1.95), J("SIGNAL IN", 11.3, 98.8), J(out, 58.3, 98.8),
            T("CONTROL INPUTS", U / 2, 102.2, 1.95)] + [J("CONTROL IN %d" % (n + 1), 21.7 + 13.0 * n, 109.0) for n in range(3)]

def osc921():
    return [K("RANGE", 18.0, 36.0, 13.0, "FREQUENCY RANGE", marks=["LO", "32'", "16'", "8'", "4'", "2'", "1'"], steps=7),
            K("FREQUENCY", 50.0, 36.0, 16.0, "FREQUENCY", marks=["-1", None, None, None, "0", None, None, None, "+1"]),
            K("WIDTH CV", 18.0, 64.0, 13.0, "WIDTH CV", marks=["-", None, None, None, "0", None, None, None, "+"]),
            K("WIDTH", 50.0, 64.0, 13.0, "PULSE WIDTH", marks=TEN),
            J("SINE", 10.0, 86.0, "SINE"), J("SAWTOOTH", 26.4, 86.0, "SAW"), J("TRIANGLE", 43.0, 86.0, "TRI"), J("PULSE", 59.6, 86.0, "PULSE"),
            J("FREQ IN 1", 10.0, 107.0, "FREQ 1"), J("FREQ IN 2", 26.4, 107.0, "FREQ 2"), J("PW IN", 43.0, 107.0, "WIDTH"),
            J("SYNC IN", 59.6, 107.0, "SYNC")]

def mixer():
    xs = (10.0, 26.4, 43.0, 59.6)
    return ([J("INPUT %d" % (n + 1), x, 30.0, str(n + 1)) for n, x in enumerate(xs)]
            + [K("LEVEL %d" % (n + 1), x, 53.0, 13.0, None, marks=DOTS) for n, x in enumerate(xs)]
            + [T("INPUTS", U / 2, 22.6, 1.95), T("LEVELS", U / 2, 65.0, 2.2),
               K("MASTER", 22.0, 94.0, 15.0, "MASTER", marks=TEN),
               J("OUTPUT +", 54.0, 88.0, "OUT +"), J("OUTPUT -", 54.0, 106.0, "OUT -")])

def bank(cols, names, labels, w):
    out = []
    for n, (name, lab) in enumerate(zip(names, labels)):
        c, r = n % len(cols), n // len(cols)
        out.append(K(name, cols[c], 36.0 + 20.0 * r, 13.0, lab, marks=DOTS))
    return out + [J("SIGNAL IN", 14.0, 112.0, "INPUT"), J("SIGNAL OUT", w - 14.0, 112.0, "OUTPUT")]

def bank907():
    names = ["LOW PASS"] + ["%d HZ" % h for h in (250, 350, 500, 700, 1000, 1400, 2000, 2800)] + ["HIGH PASS"]
    shown = ["LOW PASS", "250", "350", "500", "700", "1000", "1400", "2000", "2800", "HIGH PASS"]
    return bank((20.0, 52.0, 84.0), names, shown, 1.5 * U)

def bank914():
    names = ["LOW PASS"] + ["%d HZ" % h for h in (125, 175, 250, 350, 500, 700, 1000, 1400, 2000, 2800, 4000, 5600)] + ["HIGH PASS"]
    shown = ["LOW PASS", "125", "175", "250", "350", "500", "700", "1000", "1400", "2000", "2800", "4000", "5600", "HIGH PASS"]
    return bank((20.0, 52.0, 84.0, 116.0), names, shown, 2 * U)

def att995():
    out = []
    for n in range(3):
        y = 38.0 + 30.0 * n
        out += [K("LEVEL %d" % (n + 1), 20.0, y, 13.0, None, marks=DOTS),
                J("INPUT %d" % (n + 1), 52.0, y - 5.0, "IN"), J("OUTPUT %d" % (n + 1), 52.0, y + 11.0, "OUT")]
    return out

def delay911a():
    return [timed("DELAY 1", 20.0, 38.0, 13.0), J("TRIG IN 1", 52.0, 30.0, "IN"), J("TRIG OUT 1", 52.0, 46.0, "OUT"),
            K("COUPLING", 20.0, 68.0, 13.0, "COUPLING MODE", marks=["OFF", "PARALLEL", "SERIES"], steps=3),
            timed("DELAY 2", 20.0, 98.0, 13.0), J("TRIG IN 2", 52.0, 90.0, "IN"), J("TRIG OUT 2", 52.0, 106.0, "OUT")]

def follow912():
    return [K("RESPONSE", MID, 37.0, 13.0, "RESPONSE", marks=["SHORT", "MED", "LONG"], steps=3),
            K("THRESHOLD", MID, 70.0, 13.0, "THRESHOLD", marks=TEN),
            J("SIGNAL IN", LJ, 97.0, "IN"), J("ENVELOPE OUT", RJ, 97.0, "ENV"),
            J("CONTROL IN", LJ, 113.0, "CTRL"), J("TRIGGER OUT", RJ, 113.0, "TRIG")]

def iface961():
    return [J("AUDIO IN", 10.0, 34.0, "AUDIO IN"), K("SENSITIVITY", 30.0, 34.0, 13.0, "SENSITIVITY", marks=DOTS),
            J("TRIG OUT A", 48.0, 34.0, "TRIG A"), J("TRIG OUT B", 60.0, 34.0, "B"), R(2.0, 47.0, U - 2.0, 47.0),
            T("TRIGGER LENGTH", U / 2, 51.0, 1.85),
            J("IN 1A", 10.0, 60.0, "1A"), J("IN 1B", 10.0, 76.0, "1B"), K("SWITCH-ON TIME 1", 34.8, 68.0, 13.0, None, marks=TEN),
            J("OUT 1", 59.6, 68.0, "OUT"), R(2.0, 85.0, U - 2.0, 85.0),
            J("IN 2A", 10.0, 94.0, "2A"), J("IN 2B", 10.0, 109.0, "2B"), K("SWITCH-ON TIME 2", 34.8, 101.0, 13.0, None, marks=TEN),
            J("OUT 2", 59.6, 101.0, "OUT")]

def switch962():
    xs = (10.0, 26.4, 43.0)
    return ([J("SIGNAL IN %d" % (n + 1), x, 32.0, "IN %d" % (n + 1)) for n, x in enumerate(xs)] + [J("OUTPUT", 59.6, 32.0, "OUTPUT")]
            + [L("LAMP %d" % (n + 1), x, 46.0, (250, 60, 40)) for n, x in enumerate(xs)]
            + [B("STAGE %d" % (n + 1), x, 61.0, str(n + 1)) for n, x in enumerate(xs)]
            + [J("TRIG IN %d" % (n + 1), x, 84.0, "TRIG IN %d" % (n + 1)) for n, x in enumerate(xs)] + [J("SHIFT IN", 59.6, 84.0, "SHIFT")]
            + [J("TRIG OUT %d" % (n + 1), x, 105.0, "OUT %d" % (n + 1)) for n, x in enumerate(xs)])

def seq960():
    """Eight columns of three step knobs with their lamps and jacks; row outputs, start and stop at the left; the clock at the right."""
    xs = [34.0 + 26.0 * i for i in range(8)]
    rows = (("A", 36), ("B", 53), ("C", 70))
    out = [T(str(i + 1), x, 24.5, 2.8) for i, x in enumerate(xs)]
    out += [K("%s %d" % (r, i + 1), x, y, 13.0, None, marks=DOTS) for r, y in rows for i, x in enumerate(xs)]
    out += [L("STEP %d" % (i + 1), x, 83, (250, 60, 40)) for i, x in enumerate(xs)]
    out += [J("STEP IN %d" % (i + 1), x, 95) for i, x in enumerate(xs)] + [J("STEP OUT %d" % (i + 1), x, 111) for i, x in enumerate(xs)]
    out += [T("STEP IN", 22.0, 95.0, 1.9, align="r"), T("STEP OUT", 22.0, 111.0, 1.9, align="r")]
    out += [J("%s OUT" % r, 12, y, r, lpos="left") for r, y in rows]
    out += [J("START IN", 12, 95, "START"), J("STOP IN", 12, 111, "STOP")]
    out += [R(232.0, 20.0, 232.0, 114.0)]
    out += [K("CLOCK", 250.0, 36.0, 13.0, "CLOCK", marks=TEN), W_("RUN", 284.0, 36.0, [1, 0], ["RUN", "STOP"], label="RUN")]
    out += [K("CLOCK RANGE", 250.0, 64.0, 13.0, "RATE", marks=["1/4", "1", "4", "16", "64"], steps=5),
            W_("TIMING", 284.0, 64.0, [1, 0], ["C", "OFF"], label="TIMING")]
    out += [K("RANGE %s" % r, x, 92.0, 13.0, r, marks=["1", "2", "4"], steps=3) for r, x in (("A", 246.0), ("B", 268.0), ("C", 290.0))]
    out += [J("CLOCK CV IN", 246.0, 113.0, "CV"), J("SHIFT IN", 268.0, 113.0, "SHIFT"), J("CLOCK OUT", 290.0, 113.0, "CLOCK")]
    return out

def midi():
    return [K("TRANSPOSE", 20.0, 36.0, 13.0, "TRANSPOSE", marks=["-2", "-1", "0", "+1", "+2"], steps=5),
            K("BEND RANGE", 50.0, 36.0, 13.0, "BEND", marks=["0"] + [None] * 11 + ["12"], steps=13),
            K("PORTAMENTO", 20.0, 68.0, 13.0, "PORTA", marks=TEN),
            W_("REFERENCE", 50.0, 68.0, [0, 1], ["C2", "C4"], label="0 V")] + [
            dict(J(n, (14.0, 34.8, 55.6)[i % 3], 94.0 + 16.0 * (i // 3), lab), out=True)
            for i, (n, lab) in enumerate((("CV", "CV"), ("GATE", "GATE"), ("TRIG", "TRIG"), ("VELOCITY", "VEL"), ("MOD", "MOD"), ("BEND", "BEND")))]

CARDS = {
    "921": (1, osc921()),
    "904A": (1, filt904("LOW PASS OUT", ["1", "2", "3"])),
    "904B": (1, filt904("HIGH PASS OUT", ["LOW", "HIGH"])),
    "902": (1, amp902()),
    "911": (1, env911()),
    "CP3A": (1, mixer()),
    "903A": (0.5, [K("LEVEL", MID, 43.0, 13.0, "LEVEL", marks=TEN), J("WHITE NOISE", MID, 89.0, "WHITE"), J("PINK NOISE", MID, 105.0, "PINK")]),
    "907": (1.5, bank907()),
    "995": (1, att995()),
    "911A": (1, delay911a()),
    "912": (0.5, follow912()),
    "960": (4.5, seq960()),
    "961": (1, iface961()),
    "962": (1, switch962()),
    "905": (0.5, [K("REVERBERATION", MID, 50.0, 14.0, "REVERB", marks=TEN), J("SIGNAL IN", MID, 84.0, "INPUT"), J("SIGNAL OUT", MID, 104.0, "OUTPUT")]),
    "914": (2, bank914()),
    "MIDI-CV": (1, midi()),
}

if __name__ == "__main__":
    if len(sys.argv) > 2 and sys.argv[1] == "--check":
        sys.exit(1 if check(CARDS, sys.argv[2]) else 0)
