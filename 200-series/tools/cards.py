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

# --- 292: four lopass gates; each channel is one column, its control voltage one row ------------------------------------------------
W292 = 1.0 * U                                           # 69.6 mm
GX = [22.4 + 11.9 * i for i in range(4)]                 # the channels' columns
GY = [40.0 + 13.6 * i for i in range(4)]                 # the knobs step down and across, each level with its control input
CARD_292 = ([dict(T("292 LOPASS GATE", W292 / 2, 6.0, 2.7, pill=True), span=(0, W292)), R(0, RULE, W292, RULE)]
    + [legend("SIGNAL OUTPUTS", 40.3, 14.4, 2.3)]
    + [jack("ALL OUT", 6.6, 22.6, out=True), legend("all", 6.6, 28.6, 2.7, case="lower"), R(0, 31.8, W292, 31.8)]
    + [jack("OUT %d" % (i + 1), GX[i], 22.6, out=True) for i in range(4)] + [legend(str(i + 1), GX[i], 28.6, 2.7) for i in range(4)]
    + [R(GX[i], 31.8, GX[i], 112.6) for i in range(4)]
    + [R(6.6, GY[i], GX[3], GY[i]) for i in range(4)]
    + [legend("CONTROL IN", 9.0, 33.8, 1.8)]
    + [jack("CV %d" % (i + 1), 6.6, GY[i], style="banana") for i in range(4)]
    + [knob("%d LEVEL" % (i + 1), GX[i], GY[i], 13.6, "black") for i in range(4)]
    + [legend("MIN", GX[3] - 10.0, 87.6, 1.8), legend("MAX", GX[3] + 7.6, 87.6, 1.8)]
    + [R(0, 90.6, W292, 90.6)]
    + [dict(W_("%d MODE" % (i + 1), GX[i], 97.8, [2, 1, 0], ["LOPASS", "COMBO", "GATE"]), colour="black") for i in range(4)]
    + [legend("lopass", 8.6, 94.4, 2.3, case="lower"), legend("combo", 8.6, 97.9, 2.3, case="lower"), legend("gate", 8.6, 101.4, 2.3, case="lower")]
    + [R(0, 105.0, W292, 105.0)]
    + [jack("IN %d" % (i + 1), GX[i], 112.6) for i in range(4)]
    + [legend("SIGNAL", 8.6, 110.6, 2.2), legend("INPUTS", 8.6, 114.6, 2.2)])

# --- 281: four function generators, one to a row; quadrature and the two OR outputs along the bottom ------------------------------
FY = [28.6 + 18.0 * i for i in range(4)]                 # the rows
AX, DX, OUTX = 29.4, 47.6, 63.4                          # attack and decay knobs, the outputs

def times(x, y):                                         # the printed scale round a time knob
    return [legend(".03", x - 6.4, y - 7.0, 1.7), legend(".3", x + 6.4, y - 7.0, 1.7), legend(".001", x - 7.0, y + 6.9, 1.7), legend("10", x + 6.8, y + 6.9, 1.7)]

def shape(*pts):                                         # a small drawing of rules
    return [R(*a, *b) for a, b in zip(pts, pts[1:])]

def modes(y):                                            # beside the lever, top to bottom: cycling, once, held
    x = 10.3
    return (shape((x, y - 6.4), (x + .65, y - 7.9), (x + 1.3, y - 6.4), (x + 1.95, y - 7.9), (x + 2.6, y - 6.4))
            + shape((x, y - 4.0), (x + 1.3, y - 5.6), (x + 2.6, y - 4.0))
            + shape((x, y - 1.6), (x + .7, y - 3.1), (x + 1.9, y - 3.1), (x + 2.6, y - 1.6)))

def row281(i):
    n, y = "ABCD"[i], FY[i]
    return ([jack("%s TRIG" % n, 5.6, y - 4.5, style="banana_orange"),
             dict(W_("%s MODE" % n, 16.2, y - 4.5, [2, 1, 0], ["CYCLE", "ONCE", "HOLD"]), colour="black"),
             jack("%s ATTACK CV" % n, 5.6, y + 4.2, style="banana"), jack("%s DECAY CV" % n, 15.6, y + 4.2, style="banana"),
             legend("attack", 5.6, y + 9.2, 1.7, case="lower"), legend("decay", 15.6, y + 9.2, 1.7, case="lower"),
             knob("%s ATTACK" % n, AX, y, 11.6, "skirtblue"), knob("%s DECAY" % n, DX, y, 11.6, "skirtblue"),
             jack("%s PULSE" % n, OUTX, y - 4.5, out=True, style="banana_red"), jack("%s OUT" % n, OUTX, y + 4.2, out=True, style="banana_blue"),
             L(n, 56.6, y + 0.2), legend(n, 56.6, y + 3.8, 1.9),
             R(0, y + 9.2, 1.4, y + 9.2), R(9.9, y + 9.2, 11.9, y + 9.2), R(19.4, y + 9.2, W292, y + 9.2)]   # (the captions break the rule)
            + modes(y) + times(AX, y) + times(DX, y))

CARD_281 = ([dict(T("281 QUAD FUNCTION", W292 / 2, 6.0, 2.7, pill=True), span=(0, W292)), R(0, RULE, W292, RULE)]
    + [legend("INPUTS", 10.6, 15.0, 2.2), legend("ATTACK", AX, 15.0, 2.2), legend("DECAY", DX, 15.0, 2.2), legend("OUTS", OUTX, 15.0, 2.2)]
    + [p for i in range(4) for p in row281(i)]
    + [R(21.4, 92.0, 21.4, 122.2), legend("QUADRATURE", 10.8, 95.4, 1.9), legend("A-B", 6.0, 99.4, 1.9), legend("C-D", 15.6, 99.4, 1.9),
       switch("A-B QUAD", 6.0, 106.6, "black"), switch("C-D QUAD", 15.6, 106.6, "black"),
       legend("TRIG A", 6.0, 113.8, 1.7), legend("TRIG B", 15.6, 113.8, 1.7)]
    + [knob("B LEVEL", 34.0, 99.6, 10.4, "blue"), knob("D LEVEL", 34.0, 113.0, 10.4, "blue"),
       legend("B", 25.6, 99.6, 2.2), legend("D", 25.6, 113.0, 2.2), legend("A", 45.0, 96.0, 2.2), legend("C", 45.0, 109.4, 2.2),
       R(40.2, 99.6, 59.0, 99.6), R(47.0, 96.0, 52.0, 99.6), R(40.2, 113.0, 59.0, 113.0), R(47.0, 109.4, 52.0, 113.0),
       legend("OR", 51.5, 103.0, 1.9), legend("OR", 51.5, 116.4, 1.9),
       jack("AB OUT", OUTX, 99.6, out=True, style="banana_blue"), jack("CD OUT", OUTX, 113.0, out=True, style="banana_blue")])

# --- 259: the modulation oscillator on the left, the principal one right of the pre-patch switches, harmonics at the edge -----------
W259 = 2.0 * U                                           # 139.2 mm

def scale259(cx, cy, hi, lo):                            # the coarse knob's scale: nine marks over its 270 degrees
    import math
    out = []
    for n, (a, b) in enumerate(zip(hi, lo)):
        t = math.radians(-135 + 33.75 * n)
        x, y = round(cx + 16.8 * math.sin(t), 1), round(cy - 16.2 * math.cos(t), 1)
        out += [legend(a, x, y - 1.0, 1.7), legend(b, x, y + 1.3, 1.7)]
    return out

def toggle2(name, x, y):
    return switch(name, x, y, "black")

HZ = ["27.5", "55", "110", "220", "440", "880", "1760", "3520", "7040"]
CARD_259 = ([dict(T("259 PROGRAMMABLE COMPLEX WAVEFORM GENERATOR", W259 / 2, 6.0, 2.7, pill=True), span=(0, W259)), R(0, RULE, W259, RULE)]
    # the outputs, close under the title so that everything below has more height
    + [jack("MOD TRI", 7.0, 16.6, out=True), jack("MOD CV OUT", 20.0, 16.6, out=True, style="banana_blue"), jack("MOD OUT", 36.0, 16.6, out=True),
       legend("triangle", 7.0, 22.2, 1.7, case="lower"), legend("c.v.", 20.0, 22.2, 1.7, case="lower"), legend("signal", 36.0, 22.2, 1.7, case="lower"),
       legend("MODULATION  OSC. OUTPUTS", 23.0, 25.4, 2.0)]
    + [jack("SINE", 77.0, 16.6, out=True), jack("SQUARE", 90.0, 16.6, out=True), jack("FINAL", 106.0, 16.6, out=True),
       legend("sine", 77.0, 22.2, 1.7, case="lower"), legend("square", 90.0, 22.2, 1.7, case="lower"), legend("final", 106.0, 22.2, 1.7, case="lower"),
       legend("PRINCIPAL  OSC. OUTPUTS", 93.0, 25.4, 2.0)]
    + [legend("PRE-PATCHED", 58.2, 17.0, 2.0), legend("FROM  MOD.", 58.2, 21.0, 1.7),
       R(0, 27.8, 116.5, 27.8), R(46.4, RULE, 46.4, 122.2), R(70.0, RULE, 70.0, 122.2), R(116.5, RULE, 116.5, 122.2)]
    # range and waveshape
    + [toggle2("M RANGE", 15.0, 35.4), legend("high", 7.0, 33.2, 1.9, case="lower"), legend("low", 7.0, 37.8, 1.9, case="lower"), legend("RANGE", 11.0, 43.0, 2.0),
       R(23.5, 27.8, 23.5, 45.8),
       dict(W_("WAVE", 39.5, 35.4, [2, 1, 0], ["SAW", "SQR", "TRI"]), colour="black"),
       L("SAW", 27.0, 31.2), L("SQR", 27.0, 35.4), L("TRI", 27.0, 39.6),
       legend("saw", 32.2, 31.4, 1.7, case="lower"), legend("sqr", 32.2, 35.6, 1.7, case="lower"), legend("tri", 32.2, 39.8, 1.7, case="lower"),
       legend("WAVESHAPE", 35.0, 43.2, 2.0), R(0, 45.8, 46.4, 45.8)]
    # the pre-patched connections
    + [p for k, (name, lamp, a, b) in enumerate((("PHASE LOCK", "LOCK", "phase", "lock"), ("AMPL MOD", "AM", "ampl.", "mod."),
                                                 ("PITCH MOD", "PM", "pitch", "mod."), ("TIMBRE MOD", "TM", "timbre", "mod.")))
       for y in [34.0 + 10.4 * k]
       for p in [L(lamp, 49.6, y), legend(a, 56.0, y - 1.2, 1.8, case="lower"), legend(b, 56.0, y + 1.5, 1.8, case="lower"), toggle2(name, 64.4, y)]]
    # phase lock input
    + [jack("LOCK IN", 90.0, 36.0), knob("LOCK GAIN", 107.0, 36.0, 10.6, "blue"), legend("input", 81.0, 33.4, 1.8, case="lower"),
       legend("gain", 98.6, 33.4, 1.8, case="lower"), legend("PHASE  LOCK", 93.0, 43.2, 2.0), R(70.0, 45.8, 116.5, 45.8)]
    # the two coarse knobs, their scales and fine tunes
    + [knob("M FREQ", 21.0, 72.6, 24.0, "skirtbig"), knob("M FINE", 40.2, 53.0, 10.0, "blue"), L("MOD", 4.6, 50.6)]
    + scale259(21.0, 72.6, HZ, [".25", ".5", "1", "2", "4", "8", "16", "32", "64"]) + [legend("FREQUENCY  (Hz)", 23.0, 89.6, 2.0)]
    + [knob("PITCH", 92.0, 72.6, 24.0, "skirtbig"), knob("FINE", 110.2, 53.0, 10.0, "blue")]
    + scale259(92.0, 72.6, HZ, ["A1", "A2", "A3", "A4", "A5", "A6", "A7", "A8", "A9"]) + [legend("PITCH  (Hz)", 93.0, 89.6, 2.0)]
    + [knob("MOD INDEX", 58.2, 78.0, 14.0, "skirtmid"), legend("MOD. INDEX", 58.2, 89.6, 2.0)]
    # harmonics and timbre
    + [jack("SYM CV", 133.4, 16.6, style="banana"), knob("SYMMETRY", 128.6, 30.0, 10.6, "blue"), L("SYM", 120.0, 23.4),
       legend("Sym-", 122.0, 13.8, 1.9, case="lower"), legend("metry", 122.4, 17.2, 1.9, case="lower"),
       legend("even", 121.0, 37.6, 1.7, case="lower"), legend("odd", 134.8, 37.6, 1.7, case="lower"),
       jack("ORDER CV", 133.4, 44.8, style="banana"), knob("ORDER", 128.6, 57.0, 10.6, "blue"), L("ORDER", 120.0, 50.6),
       legend("Order", 123.0, 43.4, 1.9, case="lower"), legend("low", 120.6, 63.8, 1.7, case="lower"), legend("high", 135.0, 63.8, 1.7, case="lower"),
       legend("HARMONICS", 127.8, 67.8, 2.0), R(116.5, 70.8, W259, 70.8),
       knob("TIMBRE", 127.8, 80.6, 14.0, "skirtmid"), legend("TIMBRE", 127.8, 91.0, 2.0)]
    # the attenuators and the inputs along the bottom
    + [knob(n, x, 101.6, 14.0, "skirtmid") for n, x in (("M FM AMT", 10.0), ("M CV AMT", 29.0), ("INDEX CV AMT", 58.2), ("FM AMT", 80.0),
                                                         ("PITCH CV AMT", 99.0), ("TIMBRE CV AMT", 127.8))]
    + [legend("-     +", x, 92.4, 2.0) for x in (29.0, 58.2, 99.0)]
    + [jack("M FM IN", 10.0, 115.0), jack("M CV IN", 27.0, 115.0, style="banana"), jack("M KEY IN", 40.4, 115.0, style="banana"),
       jack("INDEX CV", 58.2, 115.0, style="banana"),
       jack("FM IN", 80.0, 115.0), jack("PITCH CV", 97.0, 115.0, style="banana"), jack("KEY IN", 110.4, 115.0, style="banana"),
       jack("TIMBRE CV", 127.8, 115.0, style="banana")]
    + [legend(t, x, 120.4, 1.7, case="lower") for t, x in (("f.m. in", 10.0), ("c.v. in", 27.0), ("keyboard", 40.4), ("c.v. in", 58.2),
                                                          ("f.m. in", 80.0), ("c.v. in", 97.0), ("keyboard", 110.4), ("c.v. in", 127.8))])

# --- 266: noise, then the three random voltages with their inputs left and outputs right; integrator and sample and hold below ------
IX, KX, LX, OX6 = 7.0, 27.0, 83.5, 95.0                   # inputs, the choosing knobs, lamps, outputs

def section(text, y):
    return [R(0, y, W, y), legend(text, W / 2, y + 2.6, 2.0)]

def ticks(x, y, heights, step=1.5):                      # a little distribution graph
    return [R(x + step * i, y, x + step * i, y - h) for i, h in enumerate(heights)]

CARD_266 = (head("266 UNCERTAINTY")
    + [legend("NOISE", 14.0, 19.6, 2.4), legend("SOURCE", 14.0, 24.0, 2.4)]
    + [jack("NOISE " + n, x, 22.6, out=True) for n, x in (("-3", 42.0), ("FLAT", 66.0), ("+3", 90.0))]
    + [legend("-3db/oct", 42.0, 28.8, 2.0, case="lower"), legend("flat", 66.0, 28.8, 2.0, case="lower"), legend("+3db/oct", 90.0, 28.8, 2.0, case="lower")]
    + section("FLUCTUATING RANDOM VOLTAGES", 31.6)
    + [jack("FRV 1 CV", IX, 40.2, style="banana"), jack("FRV 2 CV", 19.0, 49.8, style="banana"),
       knob("FRV 1 RATE", 40.0, 42.0, 10.6, "skirtblue"), knob("FRV 2 RATE", 66.0, 48.6, 10.6, "skirtblue"),
       L("FRV 1", LX, 40.2), L("FRV 2", LX, 49.8), jack("FRV 1", OX6, 40.2, out=True, style="banana_blue"), jack("FRV 2", OX6, 49.8, out=True, style="banana_blue"),
       legend(".05", 32.0, 47.2, 1.7), legend("50", 48.0, 47.2, 1.7), legend(".05", 58.0, 53.8, 1.7), legend("50", 74.0, 53.8, 1.7),
       legend("probable rate of change", 30.0, 54.6, 2.0, case="lower")]
    + section("QUANTIZED RANDOM VOLTAGES", 57.0)
    + [jack("QUANT PULSE", IX, 65.2, style="banana_orange"), jack("QUANT CV", IX, 74.6, style="banana"), knob("QUANTIZE", KX, 70.2, 11.6, "skirtblue"),
       legend("1", KX - 8.0, 75.6, 1.7), legend("2", KX - 8.6, 68.4, 1.7), legend("3", KX - 4.6, 63.2, 1.7),
       legend("4", KX + 4.6, 63.2, 1.7), legend("5", KX + 8.6, 68.4, 1.7), legend("6", KX + 8.0, 75.6, 1.7)]
    + ticks(48.0, 67.4, [3.6] * 8) + ticks(48.0, 76.4, [0.8, 1.6, 2.8, 3.6, 3.6, 2.8, 1.6, 0.8])
    + [legend("2^n states", 69.0, 65.4, 2.0, case="lower"), legend("n+1 states", 69.0, 74.4, 2.0, case="lower"),
       L("2N", LX, 65.2), L("N+1", LX, 74.6), jack("2N OUT", OX6, 65.2, out=True, style="banana_blue"), jack("N+1 OUT", OX6, 74.6, out=True, style="banana_blue")]
    + section("STORED RANDOM VOLTAGES", 79.6)
    + [jack("STORED PULSE", IX, 87.8, style="banana_orange"), jack("STORED CV", IX, 96.6, style="banana"), knob("PROBABILITY", KX, 92.4, 11.6, "skirtblue"),
       legend("low", KX - 9.0, 98.6, 1.7, case="lower"), legend("high", KX + 9.0, 98.6, 1.7, case="lower")]
    + shape((48.0, 89.6), (49.6, 86.6), (58.0, 86.6), (59.6, 89.6))
    + shape((48.0, 98.2), (51.0, 95.2), (54.0, 98.2)) + shape((51.0, 98.2), (55.0, 95.2), (59.6, 98.2))
    + [legend("even", 69.0, 87.6, 2.0, case="lower"), legend("shaped", 69.0, 96.4, 2.0, case="lower"),
       L("EVEN", LX, 87.8), L("SHAPED", LX, 96.6), jack("EVEN OUT", OX6, 87.8, out=True, style="banana_blue"), jack("SHAPED OUT", OX6, 96.6, out=True, style="banana_blue")]
    + [R(0, 100.8, W, 100.8), R(42.6, 100.8, 42.6, 122.2), legend("INTEGRATOR", 21.0, 103.0, 1.9), legend("SAMPLE AND HOLD", 73.0, 103.0, 1.9)]
    + [jack("INT IN", 7.0, 108.6, style="banana"), jack("INT CV", 7.0, 117.6, style="banana"), knob("TIME", 21.6, 111.6, 11.0, "skirtblue"),
       legend("time", 21.6, 119.8, 1.7, case="lower"), jack("INT OUT", 35.6, 108.6, out=True, style="banana_blue")]
    + [jack("SAMPLE PULSE", 50.0, 108.6, style="banana_orange"), jack("SAMPLE IN", 50.0, 117.6, style="banana"),
       jack("PULSE 1", 66.0, 108.6, out=True, style="banana_red"), jack("PULSE 2", 81.0, 108.6, out=True, style="banana_red"),
       jack("SAMPLE 1", 66.0, 117.6, out=True, style="banana_blue"), jack("SAMPLE 2", 81.0, 117.6, out=True, style="banana_blue"),
       jack("SAMPLE OUT", 96.4, 117.6, out=True, style="banana_blue"),
       legend("pulse", 56.6, 108.6, 1.7, case="lower"), legend("in", 56.6, 117.6, 1.7, case="lower"),
       legend("1", 72.0, 117.6, 1.8), legend("2", 87.0, 117.6, 1.8), legend("last", 96.4, 111.6, 1.7, case="lower")])

# --- 284: four envelope generators, one to a row, as the panel has them: inputs, control, the four times, outputs -----------------
EY = [28.0 + 25.4 * i for i in range(4)]                 # the rows
EKX = (20.6, 40.4, 60.4, 90.2, 110.2)                    # control, delay, attack, duration, decay

def marks284(x, y):                                      # the printed times round a knob
    return [legend(".025", x - 6.6, y - 9.0, 1.7), legend(".5", x + 6.8, y - 9.0, 1.7), legend(".002", x - 6.6, y + 9.2, 1.7), legend("10", x + 6.8, y + 9.2, 1.7)]

def row284(i):
    n, y = str(i + 1), EY[i]
    return ([jack("%s CONTROL IN" % n, 5.8, y - 6.3, style="banana"), jack("%s PULSE IN" % n, 5.8, y + 6.3, style="banana_red"),
             knob("%s CONTROL" % n, EKX[0], y, 13.6, "black"), legend("-     +", EKX[0], y + 9.2, 2.0),
             knob("%s DELAY" % n, EKX[1], y, 13.6, "black"), knob("%s ATTACK" % n, EKX[2], y, 13.6, "black"),
             switch("%s SUSTAIN" % n, 76.0, y - 2.0, "red"), legend("sustain", 76.2, y + 5.6, 1.9, case="lower"),
             knob("%s DURATION" % n, EKX[3], y, 13.6, "black"), knob("%s DECAY" % n, EKX[4], y, 13.6, "black"),
             jack("%s OUT" % n, 130.6, y - 6.3, out=True, style="banana_blue"), L(n, 123.6, y + 6.3), jack("%s PULSE" % n, 132.6, y + 6.3, out=True, style="banana_red"),
             legend(n, 123.4, y - 6.3, 2.2), R(0, y + 12.2, W259, y + 12.2)]
            + [p for x in EKX[1:] for p in marks284(x, y)])

CARD_284 = ([dict(T("284 QUAD VOLTAGE CONTROLLED ENVELOPE GENERATOR", W259 / 2, 6.0, 2.7, pill=True), span=(0, W259)), R(0, RULE, W259, RULE)]
    + [legend(t, x, 13.4, 2.1) for t, x in (("INPUT", 6.4), ("CONTROL", EKX[0]), ("DELAY", EKX[1]), ("ATTACK", EKX[2]), ("DURATION", 82.0), ("DECAY", EKX[4]), ("OUTPUTS", 129.6))]
    + [R(x, RULE, x, EY[3] + 12.2) for x in (11.4, 30.4, 50.4, 70.4, 100.4, 120.0)]
    + [p for i in range(4) for p in row284(i)])

# --- 291: two bandpass filters, one above the other -------------------------------------------------------------------------------
def half291(n, dy):
    return ([jack("%s SIGNAL" % n, 12.6, 22.0 + dy), jack("%s BW CV" % n, 23.8, 22.0 + dy, style="banana"), jack("%s FM" % n, 35.0, 22.0 + dy),
             jack("%s CF CV" % n, 46.4, 22.0 + dy, style="banana"), jack("%s OUT" % n, 61.6, 22.0 + dy, out=True), legend("IN", 4.4, 22.2 + dy, 2.2)]
            + [legend(t, x, 16.0 + dy, 1.9, case="lower") for t, x in (("signal", 12.6), ("b.w.", 23.8), ("f.m.", 35.0), ("c.f.", 46.4), ("out", 61.6))]
            + [R(0, 27.4 + dy, 55.0, 27.4 + dy), R(55.0, RULE if n == "1" else 66.8, 55.0, 27.4 + dy),
               knob("%s Q" % n, 7.2, 37.2 + dy, 10.0, "small"), legend("Q", 7.2, 31.0 + dy, 2.2),
               knob("%s BW CV AMT" % n, 23.8, 36.0 + dy, 13.6, "black"), knob("%s CF CV AMT" % n, 46.4, 36.0 + dy, 13.6, "black"),
               legend("-        +", 23.8, 29.2 + dy, 2.0), legend("-        +", 46.4, 29.2 + dy, 2.0),
               legend("BAND-", 9.6, 43.6 + dy, 1.9), legend("WIDTH", 10.0, 46.6 + dy, 1.9), legend("F.M.", 35.0, 45.6 + dy, 2.2),
               legend("CENTER", 59.6, 43.6 + dy, 1.9), legend("FREQ.", 59.6, 46.6 + dy, 1.9),
               knob("%s BANDWIDTH" % n, 12.6, 55.6 + dy, 13.6, "black"), knob("%s FM AMT" % n, 35.0, 55.6 + dy, 13.6, "black"),
               knob("%s CENTER FREQ" % n, 56.8, 55.6 + dy, 13.6, "black"),
               legend("narrow", 6.6, 64.4 + dy, 1.7, case="lower"), legend("wide", 20.0, 64.4 + dy, 1.7, case="lower"),
               legend("30 Hz", 48.6, 64.4 + dy, 1.7, case="lower"), legend("15 kc", 64.0, 64.4 + dy, 1.7, case="lower")])

CARD_291 = ([dict(T("291 DUAL FILTER", W292 / 2, 6.0, 2.7, pill=True), span=(0, W292)), R(0, RULE, W292, RULE)]
    + half291("1", 0.0) + [R(0, 66.8, W292, 66.8)] + half291("2", 54.8))

# --- 258: two oscillators, one above the other; the first goes to sawtooth, the second to square ----------------------------------
def half258(n, dy):
    y = 29.8 + dy                                        # the drawing of the far waveform
    wave = (shape((43.6, y + 1.4), (48.4, y - 2.4), (48.4, y + 1.4)) if n == "1" else
            shape((43.6, y + 1.4), (43.6, y - 2.2), (46.0, y - 2.2), (46.0, y + 1.4), (48.4, y + 1.4), (48.4, y - 2.2)))
    return ([jack("%s CV" % n, 8.0, 21.4 + dy, style="banana"), jack("%s FM" % n, 17.6, 21.4 + dy), jack("%s CV 2" % n, 27.2, 21.4 + dy, style="banana"),
             jack("%s SHAPE CV" % n, 36.8, 21.4 + dy, style="banana"), jack("%s KEY IN" % n, 49.4, 21.4 + dy, style="banana"),
             jack("%s OUT" % n, 62.2, 21.4 + dy, out=True), legend("INPUTS", 22.4, 16.0 + dy, 2.1), legend("key", 49.4, 16.0 + dy, 1.9, case="lower"),
             legend("OUTPUT", 62.2, 16.0 + dy, 2.1),
             legend("F M", 17.6, 27.0 + dy, 2.0), legend("WAVE SHAPE", 34.0, 27.0 + dy, 2.0),
             knob("%s FM AMT" % n, 17.6, 35.8 + dy, 13.6, "black"), knob("%s SHAPE" % n, 36.0, 35.8 + dy, 13.6, "black"),
             knob("%s FINE" % n, 62.4, 30.8 + dy, 10.0, "small"), legend("fine", 54.6, 30.8 + dy, 1.9, case="lower"),
             legend("FREQ", 55.6, 37.2 + dy, 2.2), knob("%s FREQ" % n, 55.6, 50.8 + dy, 21.0, "big"),
             knob("%s CV AMT" % n, 9.4, 52.8 + dy, 13.6, "black"), knob("%s CV 2 AMT" % n, 27.6, 52.8 + dy, 13.6, "black"),
             legend("-        +", 9.4, 62.2 + dy, 2.0), legend("-        +", 27.6, 62.2 + dy, 2.0),
             legend("5cps", 45.0, 63.6 + dy, 1.7, case="lower"), legend("20kc", 66.0, 63.6 + dy, 1.7, case="lower")] + wave)

CARD_258 = ([dict(T("258 DUAL OSC", W292 / 2, 6.0, 2.7, pill=True), span=(0, W292)), R(0, RULE, W292, RULE)]
    + half258("1", 0.0) + [R(0, 66.2, W292, 66.2)] + half258("2", 54.8))

CARDS = {"284 QUAD ENVELOPE": (2.0, CARD_284), "291 DUAL FILTER": (1.0, CARD_291), "258 DUAL OSC": (1.0, CARD_258), "266 UNCERTAINTY": (1.5, CARD_266), "259 COMPLEX OSC": (2.0, CARD_259), "281 QUAD FUNCTION": (1.0, CARD_281), "292 LOPASS GATE": (1.0, CARD_292), "205 MATRIX MIXER": (1.5, CARD_205), "207 MIXER": (1.5, CARD_207)}

if __name__ == "__main__":
    if len(sys.argv) > 2 and sys.argv[1] == "--check":
        sys.exit(1 if check(CARDS, sys.argv[2]) else 0)
