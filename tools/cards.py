#!/usr/bin/env python3
"""Centum-M's module cards: each module of the 100M laid out landscape for the MPC's screen, drawn in the original's style (anodised
grey, white legends and pills, the real knobs / caps / switches / jacks at their real sizes). A page is 4 units wide; a card is 1-4
units; all coordinates in mm from the card's top left, at PX px per mm (one scale for every card and part).
    python3 tools/cards.py --check build/modules.txt"""
import sys
from panels import J, S, K, W_, B, L, T, R

PX = 4.6                       # px per mm on the page (the rack's realistic panels were 2.46)
UNIT_PX, CARD_H_PX = 320, 572
U = UNIT_PX / PX               # 69.57 mm
H = CARD_H_PX / PX             # 124.3 mm
TOPJ, BOTJ = 25.0, 111.0       # the usual jack rows
F0, F1 = 36.0, 96.0            # the usual fader track

def sect(title, x0, x1, divider=True):
    out = [T(title, (x0 + x1) / 2, 15.5, 3.0, pill=True)]
    if divider and x1 < 4 * U - 1:
        out.append(R(x1, 11, x1, H - 4))
    return out

def lfo(x0, kname="FREQ CV IN"):
    """The LFO of the 140 and 150."""
    return sect("LFO", x0, x0 + U, divider=False) + [
        W_("FREQ RANGE", x0 + 9, 36, [2, 1, 0], ["H", "M", "L"], label="RANGE"),
        K("WAVEFORM", x0 + 35, 40, 21, "WAVE FORM", marks=["~", "/\\", "_|", "/|", "|\\"], steps=5),
        W_("OUTPUT LEVEL", x0 + 60, 36, [1, 0], ["x1", "x1/10"], label="LEVEL"),
        W_("KYBD TRIG", x0 + 9, 78, [1, 0], ["ON", "OFF"], label="KYBD\nTRIG"),
        S("FREQ", x0 + 26, 66, 104, "FREQ"), S("DELAY", x0 + 39, 66, 104, "DELAY"),
        J(kname, x0 + 9, BOTJ + 2, "FREQ CV", lpos="below"),
        L("LFO LED", x0 + 59, 70), J("LFO OUT 1", x0 + 54, 92, "1", lpos="below"), J("LFO OUT 2", x0 + 64, 92, "2", lpos="below"),
        T("LFO OUT", x0 + 59, 104, 2.4),
    ]

def vco_half(p, dx):
    return sect("VCO", dx, dx + 1.5 * U, divider=(p == "A ")) + [
        J(p + "EXT PW MOD", dx + 9, TOPJ, "EXT PW"), J(p + "VCO OUT 1", dx + 23, TOPJ, "OUT 1"), J(p + "VCO OUT 2", dx + 37, TOPJ, "OUT 2"),
        J(p + "SYNC OUT", dx + 76, TOPJ, "SYNC OUT"), J(p + "SYNC IN", dx + 92, TOPJ, "SYNC IN"),
        S(p + "EXT PW", dx + 9, F0, F1, "PW MOD"), S(p + "MANUAL PW", dx + 21, F0, F1, "MANUAL", scale="min50"),
        S(p + "MOD 1", dx + 33, F0, F1, "MOD 1"), S(p + "MOD 2", dx + 45, F0, F1, "MOD 2"), S(p + "MOD 3", dx + 57, F0, F1, "MOD 3"),
        J(p + "MOD IN 1", dx + 33, BOTJ, "1", lpos="below"), J(p + "MOD IN 2", dx + 45, BOTJ, "2", lpos="below"),
        J(p + "MOD IN 3", dx + 57, BOTJ, "3", lpos="below"), T("MOD IN", dx + 45, 120, 2.4),
        W_(p + "WAVE", dx + 70, 46, [0, 1, 2], ["~", "/|", "_|"], label="WAVE"),
        W_(p + "SYNC", dx + 92, 46, [0, 1], ["WEAK", "STRONG"], label="SYNC"),
        K(p + "RANGE", dx + 80, 76, 21, "RANGE", marks=["32'", "16'", "8'", "4'", "2'"], steps=5),
        K(p + "PITCH", dx + 80, 105, 19, "PITCH", marks=["-", "0", "+"]),
    ]

def vcf_half(p, dx):
    return sect("VCF", dx, dx + 1.5 * U, divider=(p == "A ")) + [
        J(p + "SIG IN 1", dx + 8, TOPJ, "1"), J(p + "SIG IN 2", dx + 19, TOPJ, "2"), J(p + "SIG IN 3", dx + 30, TOPJ, "3"), T("SIG IN", dx + 19, 19, 2.4),
        S(p + "SIG 1", dx + 8, F0, F1), S(p + "SIG 2", dx + 19, F0, F1), S(p + "SIG 3", dx + 30, F0, F1),
        J(p + "VCF OUT 1", dx + 43, TOPJ, "OUT 1"), J(p + "VCF OUT 2", dx + 55, TOPJ, "OUT 2"),
        S(p + "CUTOFF", dx + 43, F0, 108, "CUTOFF"), S(p + "RES", dx + 55, F0, 108, "RES"),
        W_(p + "HPF", dx + 67, 50, [3, 2, 1, 0], ["3", "2", "1", "OFF"], label="HPF"),
        L(p + "LED G", dx + 64, TOPJ - 3, (40, 200, 60)), L(p + "LED R", dx + 70, TOPJ - 3),
        S(p + "MOD 1", dx + 78, F0, F1, "MOD 1"), S(p + "MOD 2", dx + 89, F0, F1, "MOD 2"), S(p + "MOD 3", dx + 100, F0, F1, "MOD 3"),
        J(p + "MOD IN 1", dx + 78, BOTJ, "1", lpos="below"), J(p + "MOD IN 2", dx + 89, BOTJ, "2", lpos="below"),
        J(p + "MOD IN 3", dx + 100, BOTJ, "3", lpos="below"), T("MOD IN", dx + 89, 120, 2.4),
    ]

def vca_half(p, dx):
    return sect("VCA", dx, dx + 1.5 * U, divider=(p == "A ")) + [
        J(p + "SIG IN 1", dx + 8, TOPJ, "1"), J(p + "SIG IN 2", dx + 19, TOPJ, "2"), J(p + "SIG IN 3", dx + 30, TOPJ, "3"), T("SIG IN", dx + 19, 19, 2.4),
        S(p + "SIG 1", dx + 8, F0, F1), S(p + "SIG 2", dx + 19, F0, F1), S(p + "SIG 3", dx + 30, F0, F1),
        K(p + "INITIAL GAIN", dx + 52, 44, 21, "INITIAL GAIN", marks=["0", "5", "10"]),
        W_(p + "CURVE", dx + 47, 84, [0, 1], ["LIN", "EXP"]),
        J(p + "VCA OUT HIGH", dx + 46, BOTJ, "HIGH", lpos="below", big=True), J(p + "VCA OUT LOW", dx + 60, BOTJ, "LOW", lpos="below"),
        L(p + "LED G", dx + 60, 80, (40, 200, 60)), L(p + "LED R", dx + 60, 88),
        S(p + "MOD 1", dx + 78, F0, F1, "MOD 1"), S(p + "MOD 2", dx + 89, F0, F1, "MOD 2"), S(p + "MOD 3", dx + 100, F0, F1, "MOD 3"),
        J(p + "MOD IN 1", dx + 78, BOTJ, "1", lpos="below"), J(p + "MOD IN 2", dx + 89, BOTJ, "2", lpos="below"),
        J(p + "MOD IN 3", dx + 100, BOTJ, "3", lpos="below"), T("MOD IN", dx + 89, 120, 2.4),
    ]

def env(n, dx):
    e = "ENV-%d " % n
    return sect("ENV-%d" % n, dx, dx + U) + [
        J("EXT GATE %d" % n, dx + 8, TOPJ, "EXT GATE"), B(e + "MANUAL", dx + 8, 50, "MANUAL"),
        W_(e + "GATE", dx + 8, 86, [2, 0, 1], ["EXT", "G+T", "GATE"]),
        J(e + "OUT 1", dx + 34, TOPJ, "1"), J(e + "OUT 2", dx + 46, TOPJ, "2"), J(e + "OUT INV", dx + 58, TOPJ, "INV"), T("OUT", dx + 46, 19, 2.4),
        S(e + "ATTACK", dx + 22, 44, 112, "A"), S(e + "DECAY", dx + 34, 44, 112, "D"),
        S(e + "SUSTAIN", dx + 46, 44, 112, "S"), S(e + "RELEASE", dx + 58, 44, 112, "R"),
    ]

def p165(ch, dx):
    c = "CH-%d " % ch
    return sect("PORTAMENTO-%d" % ch, dx, dx + U) + [
        J(c + "CV IN", dx + 10, TOPJ, "CV IN"), J(c + "CV OUT", dx + 26, TOPJ, "CV OUT"),
        W_(c + "EFFECT", dx + 52, TOPJ, [1, 0], ["ON", "OFF"], orient="h"),
        S(c + "INITIAL", dx + 14, 42, 112, "INITIAL", scale="long"), S(c + "MPX", dx + 30, 42, 112, "MPX", scale="long"),
        L(c + "INITIAL LED", dx + 47, 46, (40, 200, 60)), L(c + "MPX LED", dx + 59, 46),
        J(c + "PORTAMENTO CV IN", dx + 53, 76, "PORTA CV", lpos="below"), J(c + "MPX IN", dx + 53, 102, "MPX IN", lpos="below"),
    ]

def fx172(p, dx, title, knob2):
    return sect(title, dx, dx + U) + [
        J(p + " EXT CV", dx + 10, TOPJ, "EXT CV"), W_(p + " EFFECT", dx + 34, TOPJ, [0, 1], ["OFF", "ON"], orient="h"),
        J(p + " SIG IN", dx + 52, TOPJ, "IN"), J(p + " SIG OUT", dx + 63, TOPJ, "OUT"),
        K(p + " MOD INTENSITY", dx + 17, 60, 21, "MOD INTENSITY", marks=["0", "5", "10"]),
        K(knob2, dx + 52, 60, 21, knob2.replace("PHASE ", "").replace("DELAY TIME", "DELAY TIME"), marks=["0", "5", "10"]),
        K(p + " RESONANCE", dx + 35, 100, 21, "RESONANCE", marks=["0", "5", "10"]),
    ]

def hdr(units):
    return []

CARDS = {
    "110": (3, sect("VCO", 0, U) + sect("VCF", U, 2 * U) + sect("VCA", 2 * U, 3 * U) + [
        J("EXT PW MOD", 8, TOPJ, "EXT PW"), J("VCO OUT", 21, TOPJ, "VCO OUT", big=True),
        S("PW", 8, F0, F1 + 12, "MANUAL", scale="min50"), S("VCO MOD 1", 21, F0, F1, "MOD 1"), S("VCO MOD 2", 33, F0, F1, "MOD 2"),
        J("VCO MOD IN 1", 21, BOTJ, "1", lpos="below"), J("VCO MOD IN 2", 33, BOTJ, "2", lpos="below"), T("MOD IN", 27, 120, 2.4),
        W_("WAVE", 52, 28, [0, 1, 2], ["~", "/|", "_|"]),
        K("RANGE", 52, 66, 19, "RANGE", marks=["32'", "16'", "8'", "4'", "2'"], steps=5),
        K("PITCH", 52, 103, 19, "PITCH", marks=["-", "0", "+"]),
        J("VCF SIG IN 1", U + 8, TOPJ, "1"), J("VCF SIG IN 2", U + 19.5, TOPJ, "2"), T("SIG IN", U + 14, 19, 2.4),
        S("VCF SIG 1", U + 8, F0, F1), S("VCF SIG 2", U + 19.5, F0, F1),
        S("CUTOFF", U + 31, F0 - 6, 108, "CUTOFF"), S("RES", U + 42.5, F0 - 6, 108, "RES"),
        S("VCF MOD 1", U + 54, F0, F1, "MOD 1"), S("VCF MOD 2", U + 65, F0, F1, "MOD 2"),
        J("VCF MOD IN 1", U + 54, BOTJ, "1", lpos="below"), J("VCF MOD IN 2", U + 65, BOTJ, "2", lpos="below"), T("MOD IN", U + 59.5, 120, 2.4),
        J("VCA SIG IN 1", 2 * U + 8, TOPJ, "1"), J("VCA SIG IN 2", 2 * U + 19.5, TOPJ, "2"), T("SIG IN", 2 * U + 14, 19, 2.4),
        S("VCA SIG 1", 2 * U + 8, F0, F1), S("VCA SIG 2", 2 * U + 19.5, F0, F1),
        S("VCA MOD 1", 2 * U + 31, F0, F1, "MOD 1"), S("VCA MOD 2", 2 * U + 42.5, F0, F1, "MOD 2"),
        J("VCA MOD IN 1", 2 * U + 31, BOTJ, "1", lpos="below"), J("VCA MOD IN 2", 2 * U + 42.5, BOTJ, "2", lpos="below"), T("MOD IN", 2 * U + 37, 120, 2.4),
        K("INITIAL GAIN", 2 * U + 58, 44, 19, "INITIAL\nGAIN", marks=["0", "5", "10"]),
        J("VCA OUT LOW", 2 * U + 58, 80, "LOW", lpos="below"), J("VCA OUT HIGH", 2 * U + 58, 102, "HIGH", lpos="below", big=True),
    ]),
    "112": (3, vco_half("A ", 0) + vco_half("B ", 1.5 * U)),
    "121": (3, vcf_half("A ", 0) + vcf_half("B ", 1.5 * U)),
    "130": (3, vca_half("A ", 0) + vca_half("B ", 1.5 * U)),
    "140": (3, env(1, 0) + env(2, U) + lfo(2 * U)),
    "150": (3, sect("RING MOD", 0, 0.75 * U) + sect("S&H", 0.75 * U, 2 * U) + [
        J("RING X", 9, TOPJ, "X"), J("RING Y", 24, TOPJ, "Y"), J("RING MOD OUT", 42, TOPJ, "R.M OUT"),
        T("NOISE", 26, 58, 3.0, pill=True),
        J("WHITE 1", 12, 74, "WHITE"), J("PINK 1", 36, 74, "PINK"), J("WHITE 2", 12, 94), J("PINK 2", 36, 94),
        J("S&H EXT SIG", 0.75 * U + 10, TOPJ, "EXT SIG"), W_("S&H SOURCE", 0.75 * U + 10, 56, [2, 1, 0], ["EXT", "LFO", "NOISE"]),
        S("CLOCK RATE", 0.75 * U + 30, F0, 108, "CLOCK RATE"), S("LAG TIME", 0.75 * U + 50, F0, 108, "LAG TIME"),
        J("CLOCK OUT", 0.75 * U + 70, TOPJ, "CLOCK OUT"), J("S&H OUT", 0.75 * U + 70, 52, "S&H OUT"),
        L("CLOCK LED", 0.75 * U + 70, 74), J("EXT CLOCK IN", 0.75 * U + 70, 100, "EXT CLOCK", lpos="below"),
    ] + lfo(2 * U)),
    "165": (2, p165(1, 0) + p165(2, U)),
    "172": (4, fx172("PHASE", 0, "PHASE SHIFTER", "SHIFT FREQ") + fx172("DELAY", U, "AUDIO DELAY", "DELAY TIME") + sect("LFO", 2 * U, 3 * U) + [
        K("LFO FREQ", 2 * U + 22, 60, 21, "FREQUENCY", marks=["0", "5", "10"]), L("LFO LED", 2 * U + 52, 40),
        J("LFO OUT A", 2 * U + 52, 62, "A"), J("LFO OUT B", 2 * U + 52, 86, "B (INV)", lpos="below"),
    ] + sect("GATE DELAY", 3 * U, 4 * U) + [
        J("GATE IN", 3 * U + 12, TOPJ, "GATE IN"), J("GATE OUT", 3 * U + 30, TOPJ, "GATE OUT"), L("GATE LED", 3 * U + 44, TOPJ),
        K("THRESHOLD", 3 * U + 18, 62, 21, "THRESHOLD", marks=["0", "5", "10"]),
        K("GATE DELAY TIME", 3 * U + 52, 62, 21, "DELAY TIME", marks=["0", "5", "10"]),
        K("GATE TIME", 3 * U + 35, 102, 21, "GATE TIME", marks=["0", "5", "10"]),
    ]),
    "173": (2, sect("SIGNAL GATES", 0, U) + sect("MULTIPLE JACK", U, 2 * U) + [
        T("IN", 9, 21, 2.4), T("OUT", 22, 21, 2.4), T("GATE", 37, 21, 2.4), T("INV", 50, 21, 2.4)] + [
        it for g in range(4) for it in (
            T(str(g + 1), 61, 32 + g * 24, 3.0), J("GATE %d SIGNAL IN" % (g + 1), 9, 32 + g * 24), J("GATE %d SIGNAL OUT" % (g + 1), 22, 32 + g * 24),
            J("GATE %d GATE IN" % (g + 1), 37, 32 + g * 24), J("GATE %d INV GATE IN" % (g + 1), 50, 32 + g * 24), L("GATE %d LED" % (g + 1), 61, 40 + g * 24))] + [
        it for c in range(6) for it in [T(str(c + 1), U + 10 + c * 10.5, 22, 2.6)] + [
            J("MULT %d%s" % (c + 1, r), U + 10 + c * 10.5, 34 + n * 23) for n, r in enumerate("abcd")]]),
    "174": (3, sect("LEVEL", 0, U) + sect("BAND WIDTH", U, 2 * U) + sect("FREQUENCY", 2 * U, 3 * U) + [
        S("LEVEL %d" % (i + 1), 10 + i * 16, 30, 112, str(i + 1), scale="pm12") for i in range(4)] + [
        S("BAND WIDTH %d" % (i + 1), U + 10 + i * 16, 30, 112, str(i + 1)) for i in range(4)] + [
        K("FREQUENCY %d" % (i + 1), 2 * U + 18 + (i % 2) * 33, 38 + (i // 2) * 36, 17, str(i + 1), marks=[a, b]) for i, (a, b) in
        enumerate((("20", "200"), ("100", "1K"), ("500", "5K"), ("2K", "20K")))] + [
        J("IN", 2 * U + 9, 112, "IN", lpos="below"), W_("EQ", 2 * U + 30, 112, [1, 0], ["EQ", "BYP"], orient="h"),
        J("OUT 1", 2 * U + 51, 112, "OUT 1", lpos="below"), J("OUT 2", 2 * U + 63, 112, "OUT 2", lpos="below"),
        L("OVER LED", 2 * U + 51, 98), L("NORMAL LED", 2 * U + 63, 98, (40, 200, 60))]),
    "131": (2, sect("INPUT", 0, U) + sect("MASTER", U, 2 * U) + [
        it for i in range(4) for it in (
            J("INPUT %d" % (i + 1), 10 + i * 16.5, TOPJ, str(i + 1)), S("VOLUME %d" % (i + 1), 10 + i * 16.5, F0, 88, "VOLUME" if i == 0 else None),
            K("PANPOT %d" % (i + 1), 10 + i * 16.5, 108, 13, None, marks=["L", "R"]))] + [
        T("PAN", 35, 96, 2.4),
        K("MASTER VOLUME", U + 20, 44, 21, "MASTER VOLUME", marks=["0", "5", "10"]),
        W_("STANDARD OSC", U + 54, 44, [3, 2, 1, 0], ["880", "440", "220", "OFF"], label="TUNE OSC"),
        K("MIXING LEVEL", U + 54, 86, 15, "OSC LEVEL", marks=["0", "10"]),
        J("LEFT OUTPUT", U + 10, 100, "L", lpos="below", big=True), J("RIGHT OUTPUT", U + 26, 100, "R", lpos="below", big=True),
        J("MONO OUTPUT", U + 18, 84, "MONO", big=True)]),
    "132": (2, sect("MIXER-1", 0, 0.8 * U) + sect("MIXER-2", 0.8 * U, 1.6 * U) + sect("VOLTAGE", 1.6 * U, 2 * U) + [
        it for m, dx in (("1", 0), ("2", 0.8 * U)) for it in [
            J("MIXER %s SIG IN %d" % (m, i + 1), dx + 8 + i * 12.5, TOPJ, ("1", "2", "+10V", "-10V")[i]) for i in range(4)] + [
            S("MIXER %s LEVEL %d" % (m, i + 1), dx + 8 + i * 12.5, F0, 90) for i in range(4)] + [
            J("MIXER %s INV OUT 1" % m, dx + 8, 108), J("MIXER %s INV OUT 2" % m, dx + 20.5, 108, "INV", lpos="below"),
            J("MIXER %s NON INV OUT 1" % m, dx + 33, 108), J("MIXER %s NON INV OUT 2" % m, dx + 45.5, 108, "NON INV", lpos="below")]] + [
        S("+10V", 1.6 * U + 8, F0, 90, "+10V"), S("-10V", 1.6 * U + 20, F0, 90, "-10V"),
        J("+10V", 1.6 * U + 8, 108, "+", lpos="below"), J("-10V", 1.6 * U + 20, 108, "-", lpos="below")]),
    "182": (4, sect("ANALOG SEQUENCER", 0, 2.85 * U) + [
        W_("CH-1 RANGE", 8, 40, [1, 0], ["10V", "3V"], label="RANGE"), W_("CH-2 RANGE", 8, 92, [1, 0], ["10V", "3V"], label="RANGE"),
        T("CH-1", 8, 25, 2.6), T("CH-2", 8, 77, 2.6)] + [
        it for i in range(8) for it in (
            K("CH-1 STEP %d" % (i + 1), 32 + i * 22, 40, 17, None), L("STEP %d LED" % (i + 1), 32 + i * 22, 64), T(str(i + 1), 32 + i * 22, 71, 2.6),
            K("CH-2 STEP %d" % (i + 1), 32 + i * 22, 94, 17, None))] + sect("CONTROL", 2.85 * U, 4 * U, divider=False) + [
        K("STEP NUMBER", 2.85 * U + 12, 36, 15, "STEPS", marks=[str(n) for n in range(1, 9)], steps=8),
        K("TEMPO", 2.85 * U + 40, 36, 15, "TEMPO", marks=["0", "10"]), K("GATE TIME", 2.85 * U + 66, 36, 15, "GATE TIME", marks=["10%", "90%"]),
        K("PORTAMENTO", 2.85 * U + 12, 72, 15, "PORTA", marks=["0", "10"]),
        W_("MODE", 2.85 * U + 34, 72, [0, 1, 2], ["SINGLE", "STEP", "REPEAT"]), W_("SERIES", 2.85 * U + 56, 72, [0, 1], ["PAR", "SER"]),
        B("START/STOP", 2.85 * U + 72, 92, "START"),
        J("CH-1 CV OUT", 2.85 * U + 6, 110, "CV 1", lpos="below"), J("CH-2 CV OUT", 2.85 * U + 19, 110, "CV 2", lpos="below"),
        J("GATE OUT", 2.85 * U + 32, 110, "GATE", lpos="below"), J("END PULSE OUT", 2.85 * U + 45, 110, "END", lpos="below"),
        J("TRIG IN", 2.85 * U + 58, 110, "TRIG", lpos="below"), J("TEMPO CV IN", 2.85 * U + 71, 110, "TEMPO", lpos="below")]),
    "MIDI-CV": (1, sect("MIDI-CV", 0, U, divider=False) + [
        W_("MODE", 10, 34, [0, 1], ["MONO", "POLY"]),
        K("TRANSPOSE", 34, 36, 15, "TRANSPOSE", marks=["-2", "0", "+2"], steps=5), K("BEND RANGE", 58, 36, 15, "BEND", marks=["0", "12"], steps=13),
        K("PORTAMENTO", 34, 66, 15, "PORTAMENTO", marks=["0", "10"])] + [
        J(("CV %d" if c % 2 == 0 else "GATE %d") % (r * 2 + c // 2 + 1), 9 + c * 17, 84 + r * 14) for r in range(2) for c in range(4)] + [
        T("CV  GATE  CV  GATE", 34.8, 76, 2.2)] + [
        J(n, 9 + c * 17, 112, n.replace("VELOCITY", "VEL"), lpos="below") for c, n in enumerate(("TRIG", "VELOCITY", "MOD", "BEND"))]),
    "OUTPUT": (1, sect("OUTPUT", 0, U, divider=False) + [
        K("LEVEL", 34.8, 44, 21, "LEVEL", marks=["0", "5", "10"]), L("LIMIT LED", 34.8, 66), T("LIMIT", 34.8, 71.5, 2.2),
        J("L", 18, 88, "L"), J("R", 51.6, 88, "R"), J("MONO", 34.8, 106, "MONO", big=True, lpos="below")]),
}

def check(path):
    eng, cur = {}, None
    for line in open(path):
        k, _, rest = line.rstrip("\n").partition(" ")
        if k == "MODULE":
            cur = rest; eng[cur] = {"J": [], "C": []}
        elif k in ("J", "C"):
            eng[cur][k].append(rest.split("|")[0])
    bad = 0
    for t, e in eng.items():
        if t not in CARDS:
            print("missing card:", t); bad += 1; continue
        units, items = CARDS[t]
        w = units * U
        jacks = [i["name"] for i in items if i["kind"] == "jack"]
        ctrls = [i["name"] for i in items if i["kind"] in ("slider", "knob", "switch", "button")]
        for n in e["J"]:
            if n not in jacks: print(t, "jack missing:", n); bad += 1
        for n in jacks:
            if n not in e["J"]: print(t, "jack not in engine:", n); bad += 1
        for n in e["C"]:
            if n not in ctrls: print(t, "control missing:", n); bad += 1
        for n in ctrls:
            if n not in e["C"]: print(t, "control not in engine:", n); bad += 1
        for i in items:
            yy = i.get("y", i.get("y1"))
            if "x" in i and not (0 <= i["x"] <= w and 0 <= yy <= H): print(t, "off card:", i.get("name", i.get("text")), i["x"], yy); bad += 1
    print("cards check:", "OK" if not bad else "%d problems" % bad)
    return bad

if __name__ == "__main__":
    if len(sys.argv) > 2 and sys.argv[1] == "--check":
        sys.exit(1 if check(sys.argv[2]) else 0)
