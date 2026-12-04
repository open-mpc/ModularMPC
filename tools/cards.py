#!/usr/bin/env python3
"""Centum-M's module cards: each module of the 100M laid out landscape for the MPC's screen, drawn in the original's style (anodised
grey, white legends and pills, the real knobs / caps / switches / jacks at their real sizes). A page is 4 units wide; a card is 1-4
units; all coordinates in mm from the card's top left, at PX px per mm (one scale for every card and part).
    python3 tools/cards.py --check build/modules.txt"""
import sys
from panels import J, S, K, W_, B, L, T, R, A, G, F

PX = 4.6                       # px per mm on the page (the rack's realistic panels were 2.46)
UNIT_PX, CARD_H_PX = 320, 572
U = UNIT_PX / PX               # 69.57 mm
H = CARD_H_PX / PX             # 124.3 mm
TOPJ, BOTJ = 27.0, 111.0       # the usual jack rows
F0, F1 = 39.0, 94.0            # the usual fader track

def sect(title, x0, x1, divider=True, pill_x=None):
    out = [T(title, pill_x if pill_x is not None else (x0 + x1) / 2, 15.5, 3.0, pill=True)]
    if divider and x1 < 4 * U - 1:
        out.append(R(x1, 11, x1, H - 4))
    return out

def down(x, y0=TOPJ + 3.4, y1=F0 - 0.2):          # jack to fader, top row
    return A((x, y0), (x, y1))

def up(x, y0=BOTJ - 3.4, y1=F1 + 0.3):            # jack to fader, bottom row
    return A((x, y0), (x, y1))

def tagged(label, x, tx, y):                      # a hidden source joining the path at x from the tag at tx
    return [G(label, tx, y), A((tx, y - 2.6), (tx, y - 3.2), head=False)] if tx == x else [
        G(label, tx, y), A((tx - (3.6 if tx > x else -3.6), y), (x + (0.4 if tx > x else -0.4), y))]

def over(label, xs, y=19.8, size=2.2):            # a bracket over a row of jacks, its name in the gap
    x0, x1, m, g = xs[0], xs[-1], (xs[0] + xs[-1]) / 2, len(label) * size * 0.30 + 0.8
    out = [T(label, m, y, size)]
    if m - g > x0:
        out += [A((x0, y + 1.5), (x0, y), (m - g, y), head=False), A((m + g, y), (x1, y), (x1, y + 1.5), head=False)]
    return out

def under(label, xs, y=119.0, size=2.2):          # the same, under the bottom row, with the jacks numbered
    x0, x1, m, g = xs[0], xs[-1], (xs[0] + xs[-1]) / 2, len(label) * size * 0.30 + 0.8
    out = [T(label, m, y, size)] + [T(str(n + 1), x, 115.6, 2.0) for n, x in enumerate(xs)]
    if m - g > x0:
        out += [A((x0, y - 1.6), (x0, y), (m - g, y), head=False), A((m + g, y), (x1, y), (x1, y - 1.6), head=False)]
    return out

def lfo(x0, kname="FREQ CV IN"):
    """The LFO of the 140 and 150."""
    return sect("LFO", x0, x0 + U, divider=False) + [
        W_("FREQ RANGE", x0 + 9, 38, [2, 1, 0], ["H", "M", "L"], label="FREQ\nRANGE"),
        K("WAVEFORM", x0 + 38, 42, 19, "WAVEFORM", marks=["@sin", "@zz", "@sq", "@up", "@dn"], steps=5),
        W_("OUTPUT LEVEL", x0 + 60, 38, [1, 0], ["x1", "x1/10"], label="OUTPUT\nLEVEL"),
        W_("KYBD TRIG", x0 + 9, 80, [1, 0], ["ON", "OFF"], label="KYBD\nTRIG"),
        S("FREQ", x0 + 26, 64, 101, "FREQ"), S("DELAY", x0 + 39, 64, 101, "DELAY"),
        J(kname, x0 + 26, 111), up(x0 + 26, 107.6, 101.3), T("FREQ CV IN", x0 + 26, 118.5, 2.0),
        L("LFO LED", x0 + 48, 111), J("LFO OUT 1", x0 + 55, 111), J("LFO OUT 2", x0 + 64.5, 111),
        A((x0 + 49.6, 111), (x0 + 52, 111), head=False), A((x0 + 58, 111), (x0 + 61.5, 111), head=False),
    ] + under("LFO OUT", [x0 + 55, x0 + 64.5], size=1.8)

def vco_half(p, dx):
    return sect("VCO", dx, dx + 1.5 * U, divider=(p == "A ")) + [
        J(p + "EXT PW MOD", dx + 9, TOPJ, "EXT\nP.W.MOD"), J(p + "VCO OUT 1", dx + 23, TOPJ), J(p + "VCO OUT 2", dx + 37, TOPJ),
        T("1", dx + 23, 22.2, 2.0), T("2", dx + 37, 22.2, 2.0), A((dx + 26, TOPJ), (dx + 34, TOPJ), head=False),
        J(p + "SYNC OUT", dx + 76, TOPJ, "OUT"), J(p + "SYNC IN", dx + 92, TOPJ, "IN"), T("SYNC", dx + 84, 15.5, 2.4),
        S(p + "EXT PW", dx + 9, F0, F1), S(p + "MANUAL PW", dx + 21, F0, F1, "MANUAL", scale="min50"),
        S(p + "MOD 1", dx + 33, F0, F1), S(p + "MOD 2", dx + 45, F0, F1), S(p + "MOD 3", dx + 57, F0, F1),
        down(dx + 9), A((dx + 69, 40.6), (dx + 69, 33), (dx + 37, 33), (dx + 37, TOPJ + 3.4)),
        J(p + "MOD IN 1", dx + 33, BOTJ), J(p + "MOD IN 2", dx + 45, BOTJ), J(p + "MOD IN 3", dx + 57, BOTJ),
        up(dx + 33), up(dx + 45), up(dx + 57)] + tagged("KYBD", dx + 33, dx + 39, 101.5) + under("MOD IN", [dx + 33, dx + 45, dx + 57]) + [
        W_(p + "WAVE", dx + 69, 49, [0, 1, 2], ["@tri", "@saw", "@pls"]),
        dict(W_(p + "SYNC", dx + 92, 49, [0, 1], ["WEAK", "STRONG"]), ud=True), A((dx + 92, TOPJ + 3.4), (dx + 92, 39.8)),
        K(p + "RANGE", dx + 80, 76, 19, "RANGE", marks=["32'", "16'", "8'", "4'", "2'"], steps=5),
        K(p + "PITCH", dx + 80, 105, 19, "PITCH", marks=["-", "0", "+"]),
    ]

def vcf_half(p, dx):
    return sect("VCF", dx, dx + 1.5 * U, divider=(p == "A "), pill_x=dx + 88) + over("SIG IN", [dx + 8, dx + 19, dx + 30]) + [
        J(p + "SIG IN 1", dx + 8, TOPJ), J(p + "SIG IN 2", dx + 19, TOPJ), J(p + "SIG IN 3", dx + 30, TOPJ),
        T("1", dx + 8, 22.3, 1.8), T("2", dx + 19, 22.3, 1.8), T("3", dx + 30, 22.3, 1.8),
        S(p + "SIG 1", dx + 8, F0, F1), S(p + "SIG 2", dx + 19, F0, F1), S(p + "SIG 3", dx + 30, F0, F1),
        down(dx + 8), down(dx + 19), down(dx + 30),
        J(p + "VCF OUT 1", dx + 43, TOPJ), J(p + "VCF OUT 2", dx + 55, TOPJ), A((dx + 46, TOPJ), (dx + 52, TOPJ), head=False),
        T("1", dx + 43, 22.3, 1.8), T("VCF OUT", dx + 49, 18.5, 2.0), T("2", dx + 55, 22.3, 1.8),
        S(p + "CUTOFF", dx + 43, 42, 108, "CUTOFF\nFREQ"), S(p + "RES", dx + 53.8, 42, 108, "RES"), F(dx + 37.2, 32.5, dx + 60.8, 112),
        W_(p + "HPF", dx + 65.7, 54, [3, 2, 1, 0], ["3", "2", "1", "OFF"], label="FIXED\nHPF"),
        L(p + "LED G", dx + 64, TOPJ), L(p + "LED R", dx + 70, TOPJ), A((dx + 58, TOPJ), (dx + 62.4, TOPJ), head=False),
        S(p + "MOD 1", dx + 77.8, F0, F1), S(p + "MOD 2", dx + 87.8, F0, F1), S(p + "MOD 3", dx + 97.8, F0, F1),
        J(p + "MOD IN 1", dx + 77.8, BOTJ), J(p + "MOD IN 2", dx + 87.8, BOTJ), J(p + "MOD IN 3", dx + 97.8, BOTJ),
        up(dx + 77.8), up(dx + 87.8), up(dx + 97.8)] + tagged("KYBD", dx + 77.8, dx + 83, 101.5) + under("MOD IN", [dx + 77.8, dx + 87.8, dx + 97.8])

def vca_half(p, dx):
    return sect("VCA", dx, dx + 1.5 * U, divider=(p == "A ")) + over("SIG IN", [dx + 8, dx + 19, dx + 30]) + [
        J(p + "SIG IN 1", dx + 8, TOPJ), J(p + "SIG IN 2", dx + 19, TOPJ), J(p + "SIG IN 3", dx + 30, TOPJ),
        T("1", dx + 8, 22.3, 1.8), T("2", dx + 19, 22.3, 1.8), T("3", dx + 30, 22.3, 1.8),
        S(p + "SIG 1", dx + 8, F0, F1), S(p + "SIG 2", dx + 19, F0, F1), S(p + "SIG 3", dx + 30, F0, F1),
        down(dx + 8), down(dx + 19), down(dx + 30),
        K(p + "INITIAL GAIN", dx + 52, 44, 21, "INITIAL GAIN", marks=["0", "5", "10"]),
        dict(W_(p + "CURVE", dx + 52, 78, [0, 1], ["LINEAR", "EXPONENTIAL"]), ud=True),
        J(p + "VCA OUT HIGH", dx + 46, BOTJ, big=True), J(p + "VCA OUT LOW", dx + 60, BOTJ), A((dx + 50, BOTJ), (dx + 57, BOTJ), head=False),
        T("HIGH", dx + 46, 117.2, 2.0), T("LOW", dx + 60, 117.2, 2.0), T("VCA OUT", dx + 53, 101.5, 2.2),
        L(p + "LED G", dx + 65, 74, (40, 200, 60)), L(p + "LED R", dx + 65, 82),
        S(p + "MOD 1", dx + 76.5, F0, F1), S(p + "MOD 2", dx + 87, F0, F1), S(p + "MOD 3", dx + 97.5, F0, F1),
        J(p + "MOD IN 1", dx + 76.5, BOTJ), J(p + "MOD IN 2", dx + 87, BOTJ), J(p + "MOD IN 3", dx + 97.5, BOTJ),
        up(dx + 76.5), up(dx + 87), up(dx + 97.5)] + under("MOD IN", [dx + 76.5, dx + 87, dx + 97.5])

def env(n, dx):
    e = "ENV-%d " % n
    return sect("ENV-%d" % n, dx, dx + U) + [
        B(e + "MANUAL", dx + 8, 37, "MANUAL\nGATE"), J("EXT GATE %d" % n, dx + 8, 61, "EXT GATE"), A((dx + 8, 64.4), (dx + 8, 76)),
        W_(e + "GATE", dx + 7, 86, [2, 0, 1], ["EXT", "#GATE\n+TRIG", "#GATE"]),
        J(e + "OUT 1", dx + 34, TOPJ, "1"), J(e + "OUT 2", dx + 46, TOPJ, "2"), J(e + "OUT INV", dx + 58, TOPJ, "OUT"),
        A((dx + 37, TOPJ), (dx + 43, TOPJ), head=False), T("@env", dx + 40, 33, 2.2), T("@inv", dx + 58, 33, 2.2),
        S(e + "ATTACK", dx + 25, 44, 112, "ATTACK\nTIME"), S(e + "DECAY", dx + 36, 44, 112, "DECAY\nTIME"),
        S(e + "SUSTAIN", dx + 47.5, 44, 112, "SUSTAIN\nLEVEL"), S(e + "RELEASE", dx + 59, 44, 112, "RELEASE\nTIME"),
    ]

def p165(ch, dx):
    c = "CH-%d " % ch
    return sect("PORTAMENTO-%d" % ch, dx, dx + U) + [
        J(c + "CV IN", dx + 10, TOPJ, "CV IN"), G("KEYBOARD CV", dx + 14, 34.2), A((dx + 10, 32.6), (dx + 10, 30.4)), J(c + "CV OUT", dx + 26, TOPJ, "CV OUT"),
        W_(c + "EFFECT", dx + 52, TOPJ, [1, 0], ["ON", "OFF"], orient="h"),
        S(c + "INITIAL", dx + 14, 42, 112, "INITIAL", scale="long"), S(c + "MPX", dx + 30, 42, 112, "MPX", scale="long"),
        L(c + "INITIAL LED", dx + 47, 46, (40, 200, 60)), L(c + "MPX LED", dx + 59, 46),
        J(c + "PORTAMENTO CV IN", dx + 53, 76, "PORTA CV", lpos="below"), J(c + "MPX IN", dx + 53, 102, "MPX IN", lpos="below"),
    ]

def fx172(p, dx, title, knob2):
    return sect(title, dx, dx + U) + over("SIG", [dx + 52, dx + 63], 19.6) + [
        J(p + " EXT CV", dx + 10, TOPJ, "EXT CV"), G("LFO", dx + 16, 35.5), A((dx + 13.2, 35.5), (dx + 10, 35.5), (dx + 10, 30.4)),
        W_(p + " EFFECT", dx + 33, TOPJ, [0, 1], ["OFF", "ON"], orient="h", label="EFFECT"),
        J(p + " SIG IN", dx + 52, TOPJ), J(p + " SIG OUT", dx + 63, TOPJ), T("IN", dx + 52, 22.3, 1.8), T("OUT", dx + 63, 22.3, 1.8),
        K(p + " MOD INTENSITY", dx + 17, 61, 21, "MOD INTENSITY", marks=["0", "5", "10"]),
        K(knob2, dx + 52, 61, 21, knob2.replace("PHASE ", ""), marks=["0", "5", "10"]),
        K(p + " RESONANCE", dx + 35, 100, 21, "RESONANCE", marks=["0", "5", "10"]),
    ]

def hdr(units):
    return []

CARDS = {
    "110": (3, sect("VCO", 0, U) + sect("VCF", U, 2 * U) + sect("VCA", 2 * U, 3 * U) + [
        J("EXT PW MOD", 8, TOPJ, "EXT\nP.W.MOD"), J("VCO OUT", 21, TOPJ, "VCO\nOUT", big=True),
        S("PW", 8, F0, 108, scale="min50"), S("VCO MOD 1", 21, F0, F1), S("VCO MOD 2", 33, F0, F1),
        down(8), G("MANUAL", 15, 34.8), A((10.4, 34.8), (8.4, 34.8)),
        A((54, 35.8), (54, 33), (21, 33), (21, 31.4)), A((21, 33), (U + 7, 33), (U + 7, F0 - 0.2)),
        J("VCO MOD IN 1", 21, BOTJ), J("VCO MOD IN 2", 33, BOTJ), up(21), up(33)] + tagged("KYBD", 21, 27, 101.5) + under("MOD IN", [21, 33]) + [
        W_("WAVE", 54, 44, [0, 1, 2], ["@tri", "@saw", "@pls"]),
        K("RANGE", 54, 70, 19, "RANGE", marks=["32'", "16'", "8'", "4'", "2'"], steps=5),
        K("PITCH", 54, 103, 19, "PITCH", marks=["-", "0", "+"])] + over("SIG IN", [U + 7, U + 18]) + [
        J("VCF SIG IN 1", U + 7, TOPJ), J("VCF SIG IN 2", U + 18, TOPJ), T("1", U + 7, 22.3, 1.8), T("2", U + 18, 22.3, 1.8),
        S("VCF SIG 1", U + 7, F0, F1), S("VCF SIG 2", U + 18, F0, F1), down(U + 7), down(U + 18),
        S("CUTOFF", U + 29, 38, 108, "CUTOFF\nFREQ"), S("RES", U + 40.5, 38, 108, "RES"), F(U + 23.5, 28.5, U + 47.6, 112),
        S("VCF MOD 1", U + 52, F0, F1), S("VCF MOD 2", U + 62.5, F0, F1),
        J("VCF MOD IN 1", U + 52, BOTJ), J("VCF MOD IN 2", U + 62.5, BOTJ), up(U + 52), up(U + 62.5)] + tagged("KYBD", U + 52, U + 57.3, 101.5) +
        under("MOD IN", [U + 52, U + 62.5]) + over("SIG IN", [2 * U + 7, 2 * U + 18]) + [
        J("VCA SIG IN 1", 2 * U + 7, TOPJ), J("VCA SIG IN 2", 2 * U + 18, TOPJ), T("1", 2 * U + 7, 22.3, 1.8), T("2", 2 * U + 18, 22.3, 1.8),
        S("VCA SIG 1", 2 * U + 7, F0, F1), S("VCA SIG 2", 2 * U + 18, F0, F1), down(2 * U + 7), down(2 * U + 18),
        G("VCF", 2 * U + 12.6, 34.8), A((2 * U + 10, 34.8), (2 * U + 7.4, 34.8)),
        S("VCA MOD 1", 2 * U + 29, F0, F1), S("VCA MOD 2", 2 * U + 40.5, F0, F1),
        J("VCA MOD IN 1", 2 * U + 29, BOTJ), J("VCA MOD IN 2", 2 * U + 40.5, BOTJ), up(2 * U + 29), up(2 * U + 40.5),
        A((U + 62.5, 104.5), (2 * U + 29, 104.5))] + under("MOD IN", [2 * U + 29, 2 * U + 40.5]) + [
        K("INITIAL GAIN", 2 * U + 58, 44, 19, "INITIAL\nGAIN", marks=["0", "5", "10"]),
        J("VCA OUT LOW", 2 * U + 58, 82, "LOW", lpos="left"), J("VCA OUT HIGH", 2 * U + 58, 101, "HIGH", lpos="left", big=True),
        A((2 * U + 58, 85.2), (2 * U + 58, 97), head=False), T("VCA OUT", 2 * U + 58, 73.5, 2.2),
    ]),
    "112": (3, vco_half("A ", 0) + vco_half("B ", 1.5 * U)),
    "121": (3, vcf_half("A ", 0) + vcf_half("B ", 1.5 * U)),
    "130": (3, vca_half("A ", 0) + vca_half("B ", 1.5 * U)),
    "140": (3, env(1, 0) + env(2, U) + lfo(2 * U)),
    "150": (3, sect("RING MOD", 0, 0.75 * U) + sect("S&H", 0.75 * U, 2 * U) + over("EXT SIG", [12, 36], 19.6) + [
        J("RING X", 12, TOPJ), J("RING Y", 36, TOPJ), T("X", 12, 22.3, 1.8), T("Y", 36, 22.3, 1.8),
        A((12, 30.4), (12, 44.6)), A((36, 30.4), (36, 44.6))] + tagged("NOISE", 12, 21.5, 36.5) + tagged("LFO", 36, 44.5, 36.5) + [
        F(6, 45, 44, 54), T("RING MOD", 25, 49.5, 2.6), A((25, 54), (25, 57.6)), J("RING MOD OUT", 25, 60.8), T("R.M OUT", 36, 60.8, 2.0),
        R(2, 66.5, 0.75 * U, 66.5),
        F(6, 70, 44, 79), T("NOISE GEN", 25, 74.5, 2.6), A((12, 79), (12, 84.6)), A((36, 79), (36, 84.6)),
        J("WHITE 1", 12, 88), J("PINK 1", 36, 88), J("WHITE 2", 12, 105), J("PINK 2", 36, 105),
        A((12, 91.2), (12, 101.8), head=False), A((36, 91.2), (36, 101.8), head=False),
        T("1", 24, 88, 2.0), T("2", 24, 105, 2.0), T("WHITE", 12, 111.6, 2.2), T("PINK", 36, 111.6, 2.2),
        J("S&H EXT SIG", 0.75 * U + 10, TOPJ, "EXT SIG"), A((0.75 * U + 10, 30.4), (0.75 * U + 10, 47)),
        W_("S&H SOURCE", 0.75 * U + 10, 56, [2, 1, 0], ["EXT", "#LFO", "#NOISE"]),
        J("CLOCK OUT", 0.75 * U + 31, TOPJ, "CLOCK OUT"), J("S&H OUT", 0.75 * U + 51, TOPJ, "S&H OUT"),
        S("CLOCK RATE", 0.75 * U + 31, 44, 82, "CLOCK RATE"), S("LAG TIME", 0.75 * U + 51, 44, 82, "LAG TIME"),
        A((0.75 * U + 31, 37.4), (0.75 * U + 31, 30.4)), A((0.75 * U + 51, 37.4), (0.75 * U + 51, 30.4)),
        L("CLOCK LED", 0.75 * U + 31, 87.5), A((0.75 * U + 31, 82.5), (0.75 * U + 31, 85.6), head=False), A((0.75 * U + 31, 89.4), (0.75 * U + 31, 93), head=False),
        F(0.75 * U + 24, 93, 0.75 * U + 58, 102), T("S&H", 0.75 * U + 41, 97.5, 2.8),
        A((0.75 * U + 10, 65), (0.75 * U + 10, 97.5), (0.75 * U + 24, 97.5)), A((0.75 * U + 51, 93), (0.75 * U + 51, 82.6)),
        J("EXT CLOCK IN", 0.75 * U + 41, 111), A((0.75 * U + 41, 107.6), (0.75 * U + 41, 102.3)), T("EXT CLOCK IN", 0.75 * U + 56, 111, 2.0),
    ] + lfo(2 * U)),
    "165": (2, p165(1, 0) + p165(2, U)),
    "172": (4, fx172("PHASE", 0, "PHASE SHIFTER", "SHIFT FREQ") + fx172("DELAY", U, "AUDIO DELAY", "DELAY TIME") + sect("LFO", 2 * U, 3 * U) + [
        K("LFO FREQ", 2 * U + 22, 60, 21, "FREQUENCY", marks=["0", "5", "10"]), L("LFO LED", 2 * U + 40, 74),
        J("LFO OUT A", 2 * U + 52, 62), J("LFO OUT B", 2 * U + 52, 86), T("@lfoa", 2 * U + 52, 54.5, 2.4), T("@lfob", 2 * U + 52, 78.5, 2.4),
        A((2 * U + 49, 62), (2 * U + 40, 62), (2 * U + 40, 86), (2 * U + 49, 86), head=False), T("LFO OUT", 2 * U + 52, 94, 2.2),
    ] + sect("GATE DELAY", 3 * U, 4 * U) + [
        J("GATE IN", 3 * U + 12, TOPJ, "GATE IN"), J("GATE OUT", 3 * U + 30, TOPJ, "GATE OUT"), L("GATE LED", 3 * U + 44, TOPJ), A((3 * U + 33, TOPJ), (3 * U + 42.4, TOPJ), head=False),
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
        J("IN", 2 * U + 9, 112, "IN", lpos="below"), W_("EQ", 2 * U + 27, 112, [1, 0], ["EQ", "BYP"], orient="h"),
        J("OUT 1", 2 * U + 46, 112, "OUT 1", lpos="below"), J("OUT 2", 2 * U + 57, 112, "OUT 2", lpos="below"),
        L("OVER LED", 2 * U + 46, 98), L("NORMAL LED", 2 * U + 57, 98, (40, 200, 60))]),
    "131": (2, sect("INPUT", 0, U) + sect("MASTER", U, 2 * U) + [
        it for i in range(4) for it in (
            J("INPUT %d" % (i + 1), 10 + i * 16.5, TOPJ, str(i + 1)), S("VOLUME %d" % (i + 1), 10 + i * 16.5, F0, 88, "VOLUME" if i == 0 else None),
            K("PANPOT %d" % (i + 1), 10 + i * 16.5, 108, 11, None))] + [
        T("PAN  L - R", 35, 96, 2.4),
        K("MASTER VOLUME", U + 20, 44, 21, "MASTER VOLUME", marks=["0", "5", "10"]),
        W_("STANDARD OSC", U + 54, 44, [3, 2, 1, 0], ["880", "440", "220", "OFF"], label="TUNE OSC"),
        K("MIXING LEVEL", U + 54, 86, 15, "OSC LEVEL", marks=["0", "10"]),
        J("LEFT OUTPUT", U + 10, 100, "L", lpos="below", big=True), J("RIGHT OUTPUT", U + 26, 100, "R", lpos="below", big=True),
        J("MONO OUTPUT", U + 18, 84, "MONO", big=True)]),
    "132": (2, sect("MIXER-1", 0, 0.8 * U) + sect("MIXER-2", 0.8 * U, 1.6 * U) + sect("VOLTAGE", 1.6 * U, 2 * U) + [
        it for m, dx in (("1", 0), ("2", 0.8 * U)) for it in [
            J("MIXER %s SIG IN %d" % (m, i + 1), dx + 8 + i * 12.5, TOPJ, ("1", "2", "#+10V", "#-10V")[i]) for i in range(4)] + [
            down(dx + 8 + i * 12.5) for i in range(4)] + [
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
        J("CH-1 CV OUT", 2.85 * U + 6, 110, "CV 1", lpos="below"), J("CH-2 CV OUT", 2.85 * U + 18, 110, "CV 2", lpos="below"),
        J("GATE OUT", 2.85 * U + 30, 110, "GATE", lpos="below"), J("END PULSE OUT", 2.85 * U + 42, 110, "END", lpos="below"),
        J("TRIG IN", 2.85 * U + 54, 110, "TRIG", lpos="below"), J("TEMPO CV IN", 2.85 * U + 66, 110, "TEMPO", lpos="below")]),
    "MIDI-CV": (1, sect("MIDI-CV", 0, U, divider=False) + [
        W_("MODE", 10, 34, [0, 1], ["MONO", "POLY"]),
        K("TRANSPOSE", 34, 36, 15, "TRANSPOSE", marks=["-2", "0", "+2"], steps=5), K("BEND RANGE", 58, 36, 15, "BEND", marks=["0", "12"], steps=13),
        K("PORTAMENTO", 34, 63, 15, "PORTAMENTO", marks=["0", "10"])] + [
        J(("CV %d" if c % 2 == 0 else "GATE %d") % (r * 2 + c // 2 + 1), 12 + c * 15.2, 85 + r * 13) for r in range(2) for c in range(4)] + [
        ] + [T(n, 12 + c * 15.2, 78, 2.2) for c, n in enumerate(("CV", "GATE", "CV", "GATE"))] + [
        J(n, 12 + c * 15.2, 111, n.replace("VELOCITY", "VEL"), lpos="below") for c, n in enumerate(("TRIG", "VELOCITY", "MOD", "BEND"))]),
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
