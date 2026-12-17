#!/usr/bin/env python3
"""BASICS' cards: our own layouts (mm from a card's top left; core/tools/items.py), not the panels of the modules' makers.
    python3 tools/cards.py --check build/modules.txt"""
import sys
from items import J, S, K, W_, B, L, T, R
from cardlib import PX, UNIT_PX, CARD_H_PX, STRIP_H_PX, U, H, TOPJ, BOTJ, F0, F1, STRIP, check

def head(title, units):
    return [dict(T(title, units * U / 2, 15.5, 3.0, pill=True), span=(0, units * U))]

def jacks(y, *pairs, out=False):
    """(engine name, x[, label]) along a row; out: drawn on the card's output plate."""
    return [dict(J(p[0], p[1], y, p[2] if len(p) > 2 else p[0]), out=out) for p in pairs]

def amount(name, x, y, d=11, label=None):          # a -1..+1 amount: lit from its middle
    return K(name, x, y, d, label, marks=["", "", ""] if label is None else ["-", "0", "+"])

# Layouts: half units are 34.8 mm wide, units 69.6. Jacks keep 15 mm or more between centres, faders and small knobs 10 mm of
# their own, and nothing sits between 11 and 20 mm from the top (the tap area that gives a card the Q-Links).
W1 = (10.0, 26.4, 43.0, 59.6)                      # four columns of a one-unit card
W05 = (9.4, 25.4)                                  # two of a half-unit one

CARDS = {
    "KEYS": (0.5, head("KEYS", 0.5) + [
        dict(K("VOICES", U / 4, 40, 17, "VOICES", steps=16), first=1), K("BEND RANGE", U / 4 - 8, 65, 13, "BEND"),
        W_("REFERENCE", U / 4 + 10, 65, [0, 1], ["C2", "C4"], label="0 V")]
        + jacks(89, ("CV", W05[0]), ("GATE", W05[1]), out=True) + jacks(109, ("VELOCITY", W05[0], "VEL"), ("MOD", W05[1]), out=True)),
    "VCO": (1, head("VCO", 1) + jacks(TOPJ + 2, ("SIN", W1[0]), ("TRI", W1[1]), ("SAW", W1[2]), ("SQR", W1[3]), out=True) + [
        K("FREQ", 20, 55, 20, "FREQ", marks=["-", "0", "+"]), K("PW", 51, 54, 15, "PULSE WIDTH"),
        W_("FM MODE", 22, 74, [1, 0], ["LIN", "V/OCT"], label="FM"), W_("SYNC MODE", 46, 74, [1, 0], ["HARD", "SOFT"], label="SYNC"),
        amount("FM", 12, 93, 11, "FM"), amount("PW CV", 57.6, 93, 11, "PWM")]
        + jacks(BOTJ, ("FM IN", W1[0], "FM"), ("V/OCT", W1[1]), ("SYNC IN", W1[2], "SYNC"), ("PW IN", W1[3], "PW"))),
    "VCF": (1, head("VCF", 1) + jacks(TOPJ + 2, ("LPF", W1[2]), ("HPF", W1[3]), out=True) + [
        K("CUTOFF", 21, 55, 23, "CUTOFF"), K("RES", 53, 52, 14, "RESONANCE"), amount("DRIVE", 53, 74, 13, "DRIVE"),
        amount("FREQ CV", W1[0] + 3, 92, 11), amount("RES CV", W1[2], 92, 11), amount("DRIVE CV", W1[3], 92, 11),
        T("CUTOFF CV", W1[0] + 3, 82.5, 2.2), T("RES CV", W1[2], 82.5, 2.2), T("DRV CV", W1[3], 82.5, 2.2)]
        + jacks(BOTJ, ("IN", W1[0]), ("FREQ IN", W1[1], "FREQ"), ("RES IN", W1[2], "RES"), ("DRIVE IN", W1[3], "DRIVE"))),
    "ADSR": (1, head("ADSR", 1) + [B("PUSH", W1[0], TOPJ + 2, "PUSH")] + jacks(TOPJ + 2, ("GATE", W1[1]), ("RETRIG", W1[2]))
        + jacks(TOPJ + 2, ("ENV", W1[3]), out=True) + [
        S("ATTACK", W1[0], 43, 80, "A"), S("DECAY", W1[1], 43, 80, "D"), S("SUSTAIN", W1[2], 43, 80, "S"), S("RELEASE", W1[3], 43, 80, "R"),
        amount("ATT CV", W1[0], 91), amount("DEC CV", W1[1], 91), amount("SUS CV", W1[2], 91), amount("REL CV", W1[3], 91)]
        + jacks(BOTJ, ("A IN", W1[0], "A CV"), ("D IN", W1[1], "D CV"), ("S IN", W1[2], "S CV"), ("R IN", W1[3], "R CV"))),
    "CV OUT": (1, head("CV OUT", 1) + [T("MPC CV / GATE", U / 2, 20, 2.4)]
        + [W_("PORT %d" % (n + 1), x - 2.4, 49, list(range(9)), ["OFF", "1", "2", "3", "4", "5", "6", "7", "8"], label="PORT") for n, x in enumerate(W1)]
        + [W_("MODE %d" % (n + 1), x - 2.4, 87, [0, 1, 2], ["CV", "GATE", "BIP"], label="MODE") for n, x in enumerate(W1)]
        + jacks(BOTJ, *[("IN %d" % (n + 1), x, "IN %d" % (n + 1)) for n, x in enumerate(W1)])),
    "VCA": (0.5, head("VCA", 0.5) + jacks(TOPJ + 2, ("OUT", U / 4), out=True) + [
        S("LEVEL", 10, 45, 92, "LEVEL"), W_("RESPONSE", 22.5, 68, [1, 0], ["LIN", "EXP"], label="CV")]
        + jacks(BOTJ, ("CV", W05[0]), ("IN", W05[1]))),
    # the keyboard with one voice; its left column of jacks is also what is on the case's keyboard bus
    "MIDI-CV": (0.5, head("MIDI-CV", 0.5) + [
        K("TRANSPOSE", W05[0], 33, 13, "TRANSPOSE", marks=["-2", "0", "+2"], steps=5), K("BEND RANGE", W05[1], 33, 13, "BEND", steps=13),
        K("PORTAMENTO", W05[0], 55, 13, "PORTA"), W_("REFERENCE", W05[1], 55, [0, 1], ["C2", "C4"], label="0 V"), T("FEEDS KYBD BUS", U / 4, 68, 2.0)]
        + jacks(81, ("CV", W05[0]), ("VELOCITY", W05[1], "VEL"), out=True) + jacks(96.5, ("GATE", W05[0]), ("MOD", W05[1]), out=True)
        + jacks(112, ("TRIG", W05[0]), ("BEND", W05[1]), out=True)),
    # the scales as a grid of lamps, a three-letter code under each (CHR chromatic, MAJ major, MIN minor, HRM harmonic minor, MEL melodic minor,
    # DOR, PHR, LYD, MIX, LOC the modes, PMJ and PMN the pentatonics, BLU blues, WHL whole tone, DIM diminished, R+5 root and fifth): half a unit wide
    "QUANTIZER": (0.5, head("QUANTIZER", 0.5)
        + [L(n, 6.0 + 7.6 * (i % 4), 22.0 + 7.4 * (i // 4), (60, 200, 90)) for i, n in enumerate(['CHROMATIC', 'MAJOR', 'MINOR', 'HARM MINOR', 'MEL MINOR', 'DORIAN', 'PHRYGIAN', 'LYDIAN', 'MIXOLYDIAN', 'LOCRIAN', 'MAJOR PENT', 'MINOR PENT', 'BLUES', 'WHOLE TONE', 'DIMINISHED', 'ROOT FIFTH'])]
        + [T(c, 6.0 + 7.6 * (i % 4), 25.6 + 7.4 * (i // 4), 1.7) for i, c in enumerate(['CHR', 'MAJ', 'MIN', 'HRM', 'MEL', 'DOR', 'PHR', 'LYD', 'MIX', 'LOC', 'PMJ', 'PMN', 'BLU', 'WHL', 'DIM', 'R+5'])]
        + [K("SCALE", W05[0], 68, 14, "SCALE", steps=16), K("ROOT", W05[1], 68, 14, "ROOT", marks=["C", "F#", "B"], steps=12)]
        + jacks(96.5, ("PITCH IN", W05[0], "PITCH"), ("TRIG IN", W05[1], "TRIG"))
        + jacks(112, ("PITCH OUT", W05[0], "PITCH"), ("CHANGE", W05[1]), out=True)),
    # pitch, gate and velocity to MIDI notes, through the rack's MIDI port: the channel, an octave shift, a lamp for the gate and one that flashes when a message goes out
    "CV-NOTE": (0.5, head("CV-NOTE", 0.5)
        + [L("GATE", W05[0], 22.5, (60, 200, 90)), T("GATE", W05[0], 26.1, 2.0), L("SENT", W05[1], 22.5, (255, 160, 30)), T("SENT", W05[1], 26.1, 2.0)]
        + [K("CHANNEL", W05[0], 49, 13, "CHANNEL", steps=16), K("OCTAVE", W05[1], 49, 13, "OCTAVE", marks=["-3", "0", "+3"], steps=7)]
        + [T("MIDI OUT", U / 4, 70, 2.2)]
        + jacks(81, ("PITCH", W05[0]), ("GATE", W05[1]))
        + jacks(96.5, ("VELOCITY", W05[0], "VEL")) + [T("DEFAULT 100", W05[1], 97.5, 1.8)]),
    # four voltages to MIDI controllers: a controller number and a channel for each, one lamp per input flashing when a value goes out, RANGE for 0..10 V or +-5 V
    "CV-CC": (1, head("CV-CC", 1)
        + [L("SENT %d" % (i + 1), W1[i], 22.5, (255, 160, 30)) for i in range(4)]
        + [K("CC %d" % (i + 1), W1[i], 45, 13, "CC %d" % (i + 1), steps=128) for i in range(4)]
        + [K("CH %d" % (i + 1), W1[i], 71, 11, "CH %d" % (i + 1), marks=["1", "", "16"], steps=16) for i in range(4)]
        + [W_("RANGE", U / 2, 89, [0, 1], ["0-10 V", "+-5 V"], label="RANGE")]
        + jacks(108, ("IN 1", W1[0], "IN 1"), ("IN 2", W1[1], "IN 2"), ("IN 3", W1[2], "IN 3"), ("IN 4", W1[3], "IN 4"))),
    # the host's clock: the four beats of the bar, PLAY and a flash on each pulse, a big RATE (slowest to fastest), SWING and the SYNC switch (host or free)
    "CLOCK": (0.5, head("CLOCK", 0.5)
        + [L("BEAT %d" % (i + 1), 6.5 + 7.4 * i, 22.0, (60, 200, 90)) for i in range(4)] + [T(str(i + 1), 6.5 + 7.4 * i, 25.6, 2.0) for i in range(4)]
        + [L("PLAY", W05[0], 31.5, (60, 200, 90)), T("PLAY", W05[0], 35.1, 2.0), L("CLOCK", W05[1], 31.5, (255, 160, 30)), T("PULSE", W05[1], 35.1, 2.0)]
        + [K("RATE", U / 4, 55, 17, "RATE", marks=["1/1", "1/8T", "24"], steps=11)]
        + [K("SWING", W05[1], 80, 12, "SWING"), W_("SYNC", 8.0, 78, [0, 1], ["HOST", "FREE"], label="SYNC")]
        + jacks(96.5, ("CLOCK", W05[0]), ("RESET", W05[1]), out=True) + jacks(112, ("RUN", W05[0]), ("BAR", W05[1]), out=True)),
    # two columns of lamps: the note (B at the top, as a keyboard rises, and its sharp), and a meter from flat up to sharp
    "TUNER": (0.5, head("TUNER", 0.5)
        + [L(n, 14.0, 26.0 + 7.2 * i, (60, 200, 90)) for i, n in enumerate("BAGFEDC")] + [T(n, 8.0, 26.0 + 7.2 * i, 3.4) for i, n in enumerate("BAGFEDC")]
        + [L("SHARP", 14.0, 77.5, (255, 160, 30)), T("SHARP", 23.0, 77.5, 2.6)]
        + [L(n, 23.0, 26.0 + 7.2 * (6 - i), (60, 200, 90) if i == 3 else (220, 30, 30))
           for i, n in enumerate(("FLAT 3", "FLAT 2", "FLAT 1", "IN TUNE", "SHARP 1", "SHARP 2", "SHARP 3"))]
        + [T(t, 29.5, 26.0 + 7.2 * (6 - i), 2.4) for i, t in ((0, "-25"), (1, "-10"), (2, "-3"), (3, "0"), (4, "+3"), (5, "+10"), (6, "+25"))]
        + [K("A4", U / 4, 95, 11, "A4 Hz", marks=["430", "440", "450"], steps=21)]
        + jacks(112, ("IN", W05[0])) + jacks(112, ("THRU", W05[1]), out=True)),
}

if __name__ == "__main__":
    if len(sys.argv) > 2 and sys.argv[1] == "--check":
        sys.exit(1 if check(CARDS, sys.argv[2]) else 0)
