#!/usr/bin/env python3
"""Front panels of every module: where each jack and control sits (mm from the panel's top left, 104 x 230 mm) and its legends.

Sources: 112 / 121 / 130 / 140 / 150 measured on ~/roms/roland/100m/1.jpg (jack centres from spike/tools/find_jacks.py, the rest read
off a mm grid), 172 on Roland-100M-172_hg.jpg, 165 / 173 / 174 on the 1983 service notes' panel photos, 110 on the 1980 notes' front
view. 131 / 132 / 182: PROVISIONAL (only blurry brochure photos; laid out on the 100M grid from their schematics) until sharp photos.
MIDI-CV and OUTPUT are our own, in the same style.

Names are the engine's (src/cm/*.h): `python3 tools/panels.py --check build/modules.txt` compares them.
"""
import sys

W, H = 104.0, 230.0

def J(name, x, y, label=None, big=False, lpos="above"):
    return dict(kind="jack", name=name, x=x, y=y, label=label, big=big, lpos=lpos)
def S(name, x, y0, y1, label=None, scale="10"):
    return dict(kind="slider", name=name, x=x, y0=y0, y1=y1, label=label, scale=scale)
def K(name, x, y, d=14.0, label=None, marks=None, steps=None):
    return dict(kind="knob", name=name, x=x, y=y, d=d, label=label, marks=marks, steps=steps)
def W_(name, x, y, values, labels, orient="v", label=None):
    return dict(kind="switch", name=name, x=x, y=y, values=values, labels=labels, orient=orient, label=label)
def B(name, x, y, label=None, colour=(200, 30, 30)):
    return dict(kind="button", name=name, x=x, y=y, label=label, colour=colour)
def L(name, x, y, colour=(220, 30, 30)):
    return dict(kind="led", name=name, x=x, y=y, colour=colour)
def T(text, x, y, size=2.6, pill=False, align="c"):
    return dict(kind="text", text=text, x=x, y=y, size=size, pill=pill, align=align)
def R(x0, y0, x1, y1):     # a printed line (dividers, boxes are drawn as four)
    return dict(kind="line", x0=x0, y0=y0, x1=x1, y1=y1)

def A(*pts, head=True):   # a printed signal path
    return dict(kind="route", pts=pts, head=head)
def G(text, x, y, size=1.7):   # a boxed legend
    return dict(kind="tag", text=text, x=x, y=y, size=size)
def F(x0, y0, x1, y1):     # a printed box
    return dict(kind="frame", x0=x0, y0=y0, x1=x1, y1=y1)

UP, LO = (45, 67), (160, 183)   # the usual short slider tracks (top and bottom rows)

def half_112(p, dx, jx):
    return [
        T("VCO", 23 + dx, 16, 3.2, pill=True),
        J(p + "EXT PW MOD", jx[0], 29.8, "EXT\nP W MOD"), J(p + "VCO OUT 1", jx[1], 29.8, "1"), J(p + "VCO OUT 2", jx[2], 29.8, "2"),
        T("VCO OUT", 36 + dx, 21, 2.2),
        S(p + "EXT PW", 15.5 + dx, *UP), S(p + "MANUAL PW", 29.5 + dx, *UP, label="MANUAL", scale="min50"),
        W_(p + "WAVE", 43.5 + dx, 56.5, [0, 1, 2], ["~", "/|", "_|"]),
        K(p + "RANGE", 23 + dx, 100, 21, "RANGE", marks=["32'", "16'", "8'", "4'", "2'"], steps=5),
        J(p + "SYNC OUT", jx[3], 92.8, "OUT"), J(p + "SYNC IN", jx[3] + 0.2, 107.1, "IN"), T("SYNC", 44 + dx, 83, 2.4),
        K(p + "PITCH", 23 + dx, 135, 21, "PITCH", marks=["-", "0", "+"]),
        W_(p + "SYNC", 44.5 + dx, 135, [0, 1], ["WEAK", "STRONG"]),
        S(p + "MOD 1", 17.5 + dx, *LO), S(p + "MOD 2", 31.5 + dx, *LO), S(p + "MOD 3", 45.5 + dx, *LO),
        J(p + "MOD IN 1", jx[4], 199.8, "1", lpos="below"), J(p + "MOD IN 2", jx[5], 199.8, "2", lpos="below"),
        J(p + "MOD IN 3", jx[6], 199.8, "3", lpos="below"), T("MOD IN", 31.5 + dx, 207, 2.2),
    ]

def half_121(p, dx):
    return [
        T("VCF", 23 + dx, 16, 3.2, pill=True), T("SIG IN", 29.5 + dx, 20.5, 2.2),
        J(p + "SIG IN 1", 15.1 + dx, 29.0, "1"), J(p + "SIG IN 2", 29.9 + dx, 29.0, "2"), J(p + "SIG IN 3", 43.5 + dx, 29.0, "3"),
        S(p + "SIG 1", 15.5 + dx, *UP), S(p + "SIG 2", 29.5 + dx, *UP), S(p + "SIG 3", 43.5 + dx, *UP),
        L(p + "LED G", 25 + dx, 83, (40, 200, 60)), L(p + "LED R", 33.5 + dx, 83), T("VCF\nOUT", 43.5 + dx, 83, 2.2),
        J(p + "VCF OUT 1", 43.9 + dx, 93.2, "1", lpos="right"), J(p + "VCF OUT 2", 43.9 + dx, 107.3, "2", lpos="right"),
        S(p + "CUTOFF", 16 + dx, 101, 139, "CUTOFF\nFREQ"), S(p + "RES", 30.5 + dx, 101, 139, "RES"),
        W_(p + "HPF", 44 + dx, 137, [3, 2, 1, 0], ["3", "2", "1", "OFF"], label="FIXED\nHPF"),
        S(p + "MOD 1", 16.5 + dx, *LO), S(p + "MOD 2", 30.5 + dx, *LO), S(p + "MOD 3", 44.5 + dx, *LO),
        J(p + "MOD IN 1", 16.7 + dx, 199.5, "1", lpos="below"), J(p + "MOD IN 2", 30.7 + dx, 199.5, "2", lpos="below"),
        J(p + "MOD IN 3", 45.0 + dx, 199.5, "3", lpos="below"), T("MOD IN", 30.5 + dx, 207, 2.2),
    ]

def half_130(p, dx):
    return [
        T("VCA", 23 + dx, 16, 3.2, pill=True), T("SIG IN", 29.5 + dx, 20.5, 2.2),
        J(p + "SIG IN 1", 16.1 + dx, 29.2, "1"), J(p + "SIG IN 2", 30.6 + dx, 29.2, "2"), J(p + "SIG IN 3", 44.0 + dx, 29.2, "3"),
        S(p + "SIG 1", 16 + dx, *UP), S(p + "SIG 2", 30 + dx, *UP), S(p + "SIG 3", 43.5 + dx, *UP),
        L(p + "LED G", 26.5 + dx, 83, (40, 200, 60)), L(p + "LED R", 34.5 + dx, 83), T("VCA\nOUT", 44 + dx, 83, 2.2),
        J(p + "VCA OUT HIGH", 44.0 + dx, 93.0, "HIGH", lpos="left"), J(p + "VCA OUT LOW", 44.0 + dx, 107.1, "LOW", lpos="left"),
        K(p + "INITIAL GAIN", 23 + dx, 134, 21, "INITIAL GAIN", marks=["0", "5", "10"]),
        W_(p + "CURVE", 44.5 + dx, 134, [0, 1], ["LINEAR", "EXPONENTIAL"]),
        S(p + "MOD 1", 16.5 + dx, *LO), S(p + "MOD 2", 30.5 + dx, *LO), S(p + "MOD 3", 44 + dx, *LO),
        J(p + "MOD IN 1", 16.4 + dx, 200.0, "1", lpos="below"), J(p + "MOD IN 2", 30.2 + dx, 200.0, "2", lpos="below"),
        J(p + "MOD IN 3", 44.4 + dx, 200.0, "3", lpos="below"), T("MOD IN", 30.5 + dx, 207, 2.2),
    ]

def lfo_140(xr, lfo_y=177):
    return [
        T("LFO", 52, 146, 3.2, pill=True),
        W_("FREQ RANGE", 16, 172, [2, 1, 0], ["H", "M", "L"], label="FREQ\nRANGE"),
        S("FREQ", xr[0], *LO, "FREQ"), S("DELAY", xr[1], *LO, "DELAY"),
        K("WAVEFORM", 66.5, lfo_y, 21, "WAVE FORM", marks=["~", "/\\", "_|", "/|", "|\\"], steps=5),
        W_("OUTPUT LEVEL", 87.5, 173, [1, 0], ["x1", "x1/10"], label="OUTPUT\nLEVEL"),
        W_("KYBD TRIG", 16, 198, [1, 0], ["ON", "OFF"], label="KYBD\nTRIG"),
        L("LFO LED", 58.5, 200.5),
    ]

PANELS = {
    "110": [
        T("VCO", 17, 16, 3.2, pill=True), T("VCF", 52, 16, 3.2, pill=True), T("VCA", 87, 16, 3.2, pill=True),
        R(34.7, 12, 34.7, 212), R(69.3, 12, 69.3, 212),
        J("EXT PW MOD", 11.5, 29.5, "EXT\nP.W. MOD"), J("VCO OUT", 25.5, 29.5, "VCO\nOUT", big=True),
        S("PW", 11.5, *UP, "MANUAL", scale="min50"), W_("WAVE", 25.5, 56.5, [0, 1, 2], ["~", "/|", "_|"]),
        K("RANGE", 18, 96, 21, "RANGE", marks=["32'", "16'", "8'", "4'", "2'"], steps=5),
        K("PITCH", 18, 132, 21, "PITCH", marks=["-", "0", "+"]),
        S("VCO MOD 1", 11.5, *LO), S("VCO MOD 2", 25.5, *LO),
        J("VCO MOD IN 1", 11.5, 200, "1", lpos="below"), J("VCO MOD IN 2", 25.5, 200, "2", lpos="below"), T("MOD IN", 18.5, 207, 2.2),
        T("SIG IN", 52, 20.5, 2.2),
        J("VCF SIG IN 1", 45, 29.5, "1"), J("VCF SIG IN 2", 59, 29.5, "2"),
        S("VCF SIG 1", 45, *UP), S("VCF SIG 2", 59, *UP),
        S("CUTOFF", 45, 101, 139, "CUTOFF\nFREQ"), S("RES", 59, 101, 139, "RES"),
        S("VCF MOD 1", 45, *LO), S("VCF MOD 2", 59, *LO),
        J("VCF MOD IN 1", 45, 200, "1", lpos="below"), J("VCF MOD IN 2", 59, 200, "2", lpos="below"), T("MOD IN", 52, 207, 2.2),
        T("SIG IN", 86.5, 20.5, 2.2),
        J("VCA SIG IN 1", 79.5, 29.5, "1"), J("VCA SIG IN 2", 93.5, 29.5, "2"),
        S("VCA SIG 1", 79.5, *UP), S("VCA SIG 2", 93.5, *UP),
        J("VCA OUT LOW", 79.5, 93, "LOW", big=True), J("VCA OUT HIGH", 93.5, 93, "HIGH", big=True), T("VCA OUT", 86.5, 84, 2.2),
        K("INITIAL GAIN", 86.5, 132, 21, "INITIAL GAIN", marks=["0", "5", "10"]),
        S("VCA MOD 1", 79.5, *LO), S("VCA MOD 2", 93.5, *LO),
        J("VCA MOD IN 1", 79.5, 200, "1", lpos="below"), J("VCA MOD IN 2", 93.5, 200, "2", lpos="below"), T("MOD IN", 86.5, 207, 2.2),
    ],
    "112": [R(52, 12, 52, 212)] + half_112("A ", 0, [15.4, 29.3, 43.1, 43.9, 18.1, 32.4, 45.8])
                                + half_112("B ", 43.5, [58.5, 72.8, 87.1, 87.8, 61.6, 75.5, 89.4]),
    "121": [R(52, 12, 52, 212)] + half_121("A ", 0) + half_121("B ", 44.2),
    "130": [R(52, 12, 52, 212)] + half_130("A ", 0) + half_130("B ", 43.8),
    "140": [
        T("ENV-1", 52, 17, 3.2, pill=True), T("ENV-2", 52, 81, 3.2, pill=True), R(4, 76, 100, 76), R(4, 140, 100, 140),
        B("ENV-1 MANUAL", 17, 31, "MANUAL GATE"), J("EXT GATE 1", 16.9, 44.5, "EXT GATE"),
        W_("ENV-1 GATE", 16.5, 66, [2, 0, 1], ["EXT", "GATE\n+TRIG", "GATE"]),
        S("ENV-1 ATTACK", 31.5, 36, 69, "ATTACK\nTIME"), S("ENV-1 DECAY", 46, 36, 69, "DECAY\nTIME"),
        S("ENV-1 SUSTAIN", 60.5, 36, 69, "SUSTAIN\nLEVEL"), S("ENV-1 RELEASE", 74.5, 36, 69, "RELEASE\nTIME"),
        T("ENV-1 OUT", 89, 23, 2.2), J("ENV-1 OUT 1", 89.4, 30.9, "1", lpos="right"), J("ENV-1 OUT 2", 89.4, 45.2, "2", lpos="right"),
        J("ENV-1 OUT INV", 89.0, 59.9, "INV", lpos="right"),
        B("ENV-2 MANUAL", 17, 94, "MANUAL GATE"), J("EXT GATE 2", 16.6, 107.8, "EXT GATE"),
        W_("ENV-2 GATE", 16.5, 129, [2, 0, 1], ["EXT", "GATE\n+TRIG", "GATE"]),
        S("ENV-2 ATTACK", 31.5, 99, 132, "ATTACK\nTIME"), S("ENV-2 DECAY", 46, 99, 132, "DECAY\nTIME"),
        S("ENV-2 SUSTAIN", 60.5, 99, 132, "SUSTAIN\nLEVEL"), S("ENV-2 RELEASE", 74.5, 99, 132, "RELEASE\nTIME"),
        T("ENV-2 OUT", 89, 86, 2.2), J("ENV-2 OUT 1", 88.6, 94.3, "1", lpos="right"), J("ENV-2 OUT 2", 88.2, 108.6, "2", lpos="right"),
        J("ENV-2 OUT INV", 88.2, 122.5, "INV", lpos="right"),
        J("FREQ CV IN", 30.4, 201.4, "FREQ CV IN", lpos="below"),
        J("LFO OUT 1", 72.4, 201.0, "1", lpos="below"), J("LFO OUT 2", 87.1, 201.4, "2", lpos="below"), T("LFO OUT", 80, 208, 2.2),
    ] + lfo_140((31, 45)),
    "150": [
        R(39, 12, 39, 140), R(4, 87, 39, 87), R(4, 141, 100, 141),
        T("EXT SIG", 25, 21, 2.2), J("RING X", 17.7, 30.5, "X"), J("RING Y", 32.4, 30.5, "Y"),
        T("RING\nMOD", 25, 59, 3.0), J("RING MOD OUT", 24.3, 80.4, "R.M OUT", lpos="left"),
        T("NOISE\nGEN", 24, 97, 3.0),
        J("WHITE 1", 16.6, 116.4), J("PINK 1", 30.8, 116.7), J("WHITE 2", 16.6, 130.7, "WHITE", lpos="below"),
        J("PINK 2", 30.4, 130.7, "PINK", lpos="below"),
        J("S&H EXT SIG", 48.1, 30.9, "EXT SIG"), J("CLOCK OUT", 69.3, 30.9, "CLOCK\nOUT"), J("S&H OUT", 83.2, 31.3, "S&H\nOUT"),
        W_("S&H SOURCE", 47.5, 59, [2, 1, 0], ["EXT", "LFO", "NOISE"]),
        S("CLOCK RATE", 69.5, 47, 70, "CLOCK\nRATE"), S("LAG TIME", 83, 47, 70, "LAG\nTIME"), L("CLOCK LED", 68, 90),
        T("S&H", 68, 110, 3.0), J("EXT CLOCK IN", 67.4, 130.7, "EXT CLOCK IN", lpos="below"),
        J("FREQ CV IN", 29.7, 201.4, "FREQ CV IN", lpos="below"),
        J("LFO OUT 1", 73.2, 201.4, "1", lpos="below"), J("LFO OUT 2", 87.1, 201.4, "2", lpos="below"), T("LFO OUT", 80, 208, 2.2),
    ] + lfo_140((30, 44.5), 178),
    "165": [R(52, 12, 52, 212)] + [item for ch, dx in (("CH-1 ", 0), ("CH-2 ", 50.8)) for item in [
        T("PORTAMENTO-" + ch[3], 25 + dx, 16, 2.8, pill=True),
        J(ch + "CV IN", 15.9 + dx, 29.8, "CV IN"), J(ch + "CV OUT", 36.3 + dx, 29.8, "CV OUT"),
        W_(ch + "EFFECT", 27 + dx, 63.5, [1, 0], ["ON", "OFF"], orient="h"),
        L(ch + "INITIAL LED", 13.5 + dx, 109.5, (40, 200, 60)), L(ch + "MPX LED", 34.5 + dx, 110.5),
        S(ch + "INITIAL", 13.3 + dx, 128, 161, "INITIAL", scale="long"), S(ch + "MPX", 33.6 + dx, 128, 161, "MPX", scale="long"),
        J(ch + "PORTAMENTO CV IN", 13.9 + dx, 203, "PORTAMENTO CV", lpos="below"), J(ch + "MPX IN", 34.3 + dx, 204, "MPX", lpos="below"),
    ]],
    "172": [
        T("PHASE SHIFTER", 52, 15, 3.0, pill=True), T("AUDIO DELAY", 52, 72, 3.0, pill=True), T("LFO", 52, 133, 3.0, pill=True),
        T("GATE DELAY", 52, 174, 3.0, pill=True), R(4, 67, 100, 67), R(4, 127, 100, 127),
        J("PHASE EXT CV", 22.5, 28.5, "EXT CV"), W_("PHASE EFFECT", 52, 28, [0, 1], ["OFF", "ON"], orient="h", label="EFFECT"),
        J("PHASE SIG IN", 74.5, 28.5, "IN"), J("PHASE SIG OUT", 88.5, 28.5, "OUT"), T("SIG", 81.5, 19, 2.2),
        K("PHASE MOD INTENSITY", 23, 51, 22, "MOD INTENSITY", marks=["0", "5", "10"]),
        K("SHIFT FREQ", 52, 51, 22, "SHIFT FREQ", marks=["0", "5", "10"]),
        K("PHASE RESONANCE", 81, 51, 22, "RESONANCE", marks=["0", "5", "10"]),
        J("DELAY EXT CV", 22.5, 87.5, "EXT CV"), W_("DELAY EFFECT", 52, 87.5, [0, 1], ["OFF", "ON"], orient="h", label="EFFECT"),
        J("DELAY SIG IN", 74.5, 87.5, "IN"), J("DELAY SIG OUT", 88.5, 87.5, "OUT"), T("SIG", 81.5, 78, 2.2),
        K("DELAY MOD INTENSITY", 23, 110, 22, "MOD INTENSITY", marks=["0", "5", "10"]),
        K("DELAY TIME", 52, 110, 22, "DELAY TIME", marks=["0", "5", "10"]),
        K("DELAY RESONANCE", 81, 110, 22, "RESONANCE", marks=["0", "5", "10"]),
        K("LFO FREQ", 20, 152, 22, "FREQUENCY", marks=["0", "5", "10"]), L("LFO LED", 40, 150),
        J("LFO OUT A", 54.5, 146), J("LFO OUT B", 54.5, 160, "LFO OUT", lpos="below"),
        J("GATE IN", 88, 146, "GATE\nIN"), J("GATE OUT", 88, 160, "OUT"), L("GATE LED", 73.5, 150),
        K("THRESHOLD", 22, 197, 22, "THRESHOLD", marks=["0", "5", "10"]),
        K("GATE DELAY TIME", 51.5, 197, 22, "DELAY TIME", marks=["0", "5", "10"]),
        K("GATE TIME", 80.5, 197, 22, "GATE TIME", marks=["0", "5", "10"]),
    ],
    "173": [R(52, 12, 52, 150), R(4, 80, 100, 80), R(4, 150, 100, 150), T("MULTIPLE JACK", 52, 153, 2.8, pill=True)]
        + [item for g, (dx, dy) in enumerate(((0, 0), (58, 0), (0, 65.3), (58, 65.3)), 1) for item in [
            T("SIGNAL GATE %d" % g, 23 + dx, 16 + dy, 2.6, pill=True),
            J("GATE %d SIGNAL IN" % g, 16.6 + dx, 30.1 + dy, "SIGNAL\nIN"), J("GATE %d SIGNAL OUT" % g, 31.1 + dx, 30.1 + dy, "SIGNAL\nOUT"),
            L("GATE %d LED" % g, 23.1 + dx, 45.5 + dy), T("GATE", 23.5 + dx, 50 + dy, 2.2),
            J("GATE %d GATE IN" % g, 15.9 + dx, 64.8 + dy, "_|~|_"), J("GATE %d INV GATE IN" % g, 30.4 + dx, 64.8 + dy, "~|_|~"),
        ]]
        + [J("MULT %d%s" % (c + 1, r), x, y, ("%d" % (c + 1)) if r == "a" else None)
           for c, x in enumerate((15.4, 30.2, 44.7, 59.4, 73.7, 88.2)) for r, y in zip("abcd", (162.4, 176.5, 190.5, 204.4))],
    "174": [
        T("PARAMETRIC EQUALIZER", 52, 16, 2.6, pill=True), T("LEVEL", 52, 27, 2.2), T("BAND WIDTH", 52, 82, 2.2), T("FREQUENCY", 52, 140, 2.2),
        R(4, 180, 100, 180),
    ] + [S("LEVEL %d" % (i + 1), x, 36, 70, str(i + 1), scale="pm12") for i, x in enumerate((17.1, 39.4, 62.6, 86.3))]
      + [S("BAND WIDTH %d" % (i + 1), x, 89, 121) for i, x in enumerate((17.1, 39.4, 62.6, 86.3))]
      + [K("FREQUENCY %d" % (i + 1), x, 157.8, 15, marks=[a, b]) for i, (x, a, b) in
         enumerate(((17.1, "20", "200"), (39.4, "100", "1K"), (62.6, "500", "5K"), (86.3, "2K", "20K")))]
      + [J("IN", 16.2, 201.6, "IN", lpos="below"), W_("EQ", 36.7, 201, [1, 0], ["EQ", "BYPASS"], orient="h"),
         J("OUT 1", 66.9, 201.8), J("OUT 2", 82.9, 201.8), T("OUT", 75, 209, 2.2),
         L("OVER LED", 10.8, 188), L("NORMAL LED", 22.5, 188, (40, 200, 60))],
    # ---- provisional layouts (no sharp photo yet) ----
    "131": [
        T("OUTPUT MIXER", 52, 15, 3.0, pill=True), T("INPUT", 52, 21, 2.2),
    ] + [item for i, x in enumerate((16, 38, 60, 82)) for item in [
            J("INPUT %d" % (i + 1), x, 29, str(i + 1)), S("VOLUME %d" % (i + 1), x, 42, 75, "VOLUME" if i == 0 else None),
            K("PANPOT %d" % (i + 1), x, 96, 15, "PANPOT" if i == 0 else None, marks=["L", "R"])]]
      + [R(4, 112, 100, 112),
         K("MASTER VOLUME", 26, 138, 21, "MASTER VOLUME", marks=["0", "10"]),
         W_("STANDARD OSC", 62, 138, [3, 2, 1, 0], ["880", "440", "220", "OFF"], label="STANDARD OSC"),
         K("MIXING LEVEL", 86, 138, 15, "MIXING\nLEVEL", marks=["0", "10"]),
         R(4, 165, 100, 165),
         J("LEFT OUTPUT", 18, 195, "L", big=True, lpos="below"), J("RIGHT OUTPUT", 40, 195, "R", big=True, lpos="below"),
         J("MONO OUTPUT", 66, 195, "MONO", big=True, lpos="below"), T("PROGRAM OUT", 29, 207, 2.2)],
    "132": [R(70, 12, 70, 212), R(4, 104, 70, 104)]
        + [item for m, dy in (("1", 0), ("2", 100)) for item in [
            T("MIXER-" + m, 36, 15 + dy, 3.0, pill=True), T("SIG IN", 36, 21 + dy, 2.2)]
            + [it for i, x in enumerate((13, 27, 41, 55)) for it in [
                J("MIXER %s SIG IN %d" % (m, i + 1), x, 29 + dy, str(i + 1) if i < 2 else ("+10V" if i == 2 else "-10V")),
                S("MIXER %s LEVEL %d" % (m, i + 1), x, 42 + dy, 70 + dy)]]
            + [J("MIXER %s INV OUT 1" % m, 13, 88 + dy), J("MIXER %s INV OUT 2" % m, 27, 88 + dy, "INV OUT", lpos="below"),
               J("MIXER %s NON INV OUT 1" % m, 41, 88 + dy), J("MIXER %s NON INV OUT 2" % m, 55, 88 + dy, "NON INV OUT", lpos="below")]]
        + [T("VOLTAGE\nPROCESSOR", 87, 17, 2.6), S("+10V", 87, 40, 85, "+10V"), J("+10V", 87, 100, "+10V OUT", lpos="below"),
           S("-10V", 87, 125, 170, "-10V"), J("-10V", 87, 190, "-10V OUT", lpos="below")],
    "182": [T("ANALOG SEQUENCER", 52, 14, 2.8, pill=True), T("CH-1", 17, 21, 2.4), T("CH-2", 45, 21, 2.4), R(60, 12, 60, 212)]
        + [it for i in range(8) for it in [
            K("CH-1 STEP %d" % (i + 1), 17, 31 + i * 22.5, 15), L("STEP %d LED" % (i + 1), 31, 31 + i * 22.5),
            T(str(i + 1), 31, 25.5 + i * 22.5, 2.2), K("CH-2 STEP %d" % (i + 1), 45, 31 + i * 22.5, 15)]]
        + [K("STEP NUMBER", 80, 30, 15, "STEP NUMBER", marks=[str(n) for n in range(1, 9)], steps=8),
           W_("CH-1 RANGE", 68, 55, [1, 0], ["10V", "3V"], label="RANGE 1"), W_("CH-2 RANGE", 92, 55, [1, 0], ["10V", "3V"], label="RANGE 2"),
           W_("MODE", 68, 78, [0, 1, 2], ["SINGLE", "STEP", "REPEAT"]), W_("SERIES", 92, 78, [0, 1], ["PARALLEL", "SERIES"]),
           B("START/STOP", 80, 100, "START/STOP"),
           K("TEMPO", 70, 122, 15, "TEMPO", marks=["0", "10"]), K("GATE TIME", 92, 122, 15, "GATE TIME", marks=["10%", "90%"]),
           K("PORTAMENTO", 70, 146, 15, "PORTA", marks=["0", "10"]),
           J("CH-1 CV OUT", 70, 166, "CV OUT 1"), J("CH-2 CV OUT", 92, 166, "CV OUT 2"),
           J("GATE OUT", 70, 184, "GATE OUT"), J("END PULSE OUT", 92, 184, "END PULSE"),
           J("TRIG IN", 70, 202, "TRIG IN"), J("TEMPO CV IN", 92, 202, "TEMPO CV")],
    # ---- our own modules ----
    "MIDI-CV": [
        T("MIDI-CV", 52, 15, 3.2, pill=True), T("MPC MIDI TO CV", 52, 21.5, 2.0),
        W_("MODE", 20, 48, [0, 1], ["MONO", "POLY"], label="ASSIGN"),
        K("TRANSPOSE", 52, 48, 17, "TRANSPOSE", marks=["-2", "-1", "0", "+1", "+2"], steps=5),
        K("BEND RANGE", 84, 48, 17, "BEND RANGE", marks=["0", "12"], steps=13),
        K("PORTAMENTO", 52, 78, 15, "PORTAMENTO", marks=["0", "10"]), R(4, 92, 100, 92),
        T("CV", 30, 98, 2.4), T("GATE", 74, 98, 2.4),
    ] + [it for i in range(4) for it in [
            J("CV %d" % (i + 1), 30, 108 + i * 16, str(i + 1), lpos="left"), J("GATE %d" % (i + 1), 74, 108 + i * 16, str(i + 1), lpos="right")]]
      + [R(4, 172, 100, 172),
         J("TRIG", 16, 188, "TRIG"), J("VELOCITY", 40, 188, "VEL"), J("MOD", 64, 188, "MOD"), J("BEND", 88, 188, "BEND")],
    "OUTPUT": [
        T("OUTPUT", 52, 15, 3.2, pill=True), K("LEVEL", 52, 60, 22, "LEVEL", marks=["0", "5", "10"]), L("LIMIT LED", 52, 90),
        T("LIMIT", 52, 95, 2.2), R(4, 120, 100, 120),
        J("L", 30, 150, "L"), J("R", 74, 150, "R"), J("MONO", 52, 185, "MONO", big=True),
    ],
}

def check(path):
    eng, cur = {}, None
    for line in open(path):
        k, _, rest = line.rstrip("\n").partition(" ")
        if k == "MODULE":
            cur = rest
            eng[cur] = {"J": [], "C": []}
        elif k in ("J", "C"):
            eng[cur][k].append(rest.split("|")[0])
    bad = 0
    for t, e in eng.items():
        items = PANELS.get(t)
        if items is None:
            print("missing panel:", t); bad += 1; continue
        jacks = [i["name"] for i in items if i["kind"] == "jack"]
        ctrls = [i["name"] for i in items if i["kind"] in ("slider", "knob", "switch", "button")]
        for n in e["J"]:
            if n not in jacks: print(t, "jack not on panel:", n); bad += 1
        for n in jacks:
            if n not in e["J"]: print(t, "panel jack not in engine:", n); bad += 1
        for n in e["C"]:
            if n not in ctrls: print(t, "control not on panel:", n); bad += 1
        for n in ctrls:
            if n not in e["C"]: print(t, "panel control not in engine:", n); bad += 1
        for i in items:
            for k in ("x", "y"):
                if k in i and not (0 <= i[k] <= (W if k == "x" else H)): print(t, "off panel:", i); bad += 1
    print("check:", "OK" if not bad else "%d problems" % bad)
    return bad

if __name__ == "__main__":
    if len(sys.argv) > 2 and sys.argv[1] == "--check":
        sys.exit(1 if check(sys.argv[2]) else 0)
