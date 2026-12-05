#!/usr/bin/env python3
"""BASICS' cards: our own layouts (mm from a card's top left; core/tools/items.py), not the panels of the modules' makers.
    python3 tools/cards.py --check build/modules.txt"""
import sys
from items import J, S, K, W_, B, T, R
from cardlib import PX, UNIT_PX, CARD_H_PX, STRIP_H_PX, U, H, TOPJ, BOTJ, F0, F1, STRIP, check

def head(title, units):
    return [dict(T(title, units * U / 2, 15.5, 3.0, pill=True), span=(0, units * U))]

def jacks(y, *pairs, big=()):
    return [J(n, x, y, n.replace(" IN", "\nIN") if " IN" in n else n, big=n in big) for n, x in pairs]

CARDS = {
    "KEYS": (1, head("KEYS", 1) + [
        dict(K("VOICES", U / 2, 45, 18, "VOICES", steps=16), first=1), K("BEND RANGE", U / 2, 76, 14, "BEND"),
        T("MIDI", U / 2, 94, 2.2)] + jacks(BOTJ, ("CV", 10), ("GATE", 26), ("VELOCITY", 44), ("MOD", 60))),
    "VCO": (2, head("VCO", 2) + jacks(TOPJ, ("SIN", 92), ("TRI", 105), ("SAW", 118), ("SQR", 131)) + [
        K("FREQ", 30, 55, 24, "FREQ", marks=["-", "0", "+"]), K("PW", 105, 55, 16, "PULSE WIDTH"),
        W_("FM MODE", 58, 62, [1, 0], ["LIN", "V/OCT"], label="FM"), W_("SYNC MODE", 76, 84, [1, 0], ["HARD", "SOFT"], label="SYNC"),
        K("FM", 24, 88, 14, "FM AMT", marks=["-", "0", "+"]), K("PW CV", 116, 88, 14, "PWM AMT", marks=["-", "0", "+"])]
        + jacks(BOTJ, ("FM IN", 24), ("V/OCT", 48), ("SYNC IN", 80), ("PW IN", 116))),
    "VCF": (2, head("LADDER VCF", 2) + jacks(TOPJ, ("LPF", 104), ("HPF", 122)) + [
        K("CUTOFF", 30, 55, 24, "CUTOFF"), K("RES", 74, 55, 17, "RESONANCE"), K("DRIVE", 112, 55, 17, "DRIVE", marks=["-", "0", "+"]),
        K("FREQ CV", 30, 88, 14, "CUTOFF AMT", marks=["-", "0", "+"]), K("RES CV", 74, 88, 14, "RES AMT", marks=["-", "0", "+"]),
        K("DRIVE CV", 112, 88, 14, "DRIVE AMT", marks=["-", "0", "+"])]
        + jacks(BOTJ, ("IN", 10), ("FREQ IN", 30), ("RES IN", 74), ("DRIVE IN", 112))),
    "ADSR": (2, head("ADSR", 2) + jacks(TOPJ, ("RETRIG", 108), ("ENV", 126), big=("ENV",)) + [
        S("ATTACK", 13, F0, F1, "A"), S("DECAY", 28, F0, F1, "D"), S("SUSTAIN", 43, F0, F1, "S"), S("RELEASE", 58, F0, F1, "R"),
        K("ATT CV", 90, 49, 11, "A AMT"), K("DEC CV", 118, 49, 11, "D AMT"), K("SUS CV", 90, 75, 11, "S AMT"), K("REL CV", 118, 75, 11, "R AMT"),
        B("PUSH", 86, TOPJ, "GATE")]
        + jacks(BOTJ, ("A IN", 13), ("D IN", 28), ("S IN", 43), ("R IN", 58), ("GATE", 106))),
    "VCA": (1, head("VCA", 1) + jacks(TOPJ, ("OUT", 52), big=("OUT",)) + [
        S("LEVEL", 20, F0, F1, "LEVEL"), W_("RESPONSE", 47, 70, [1, 0], ["LIN", "EXP"], label="CV")]
        + jacks(BOTJ, ("CV", 20), ("IN", 50))),
}

if __name__ == "__main__":
    if len(sys.argv) > 2 and sys.argv[1] == "--check":
        sys.exit(1 if check(CARDS, sys.argv[2]) else 0)
