"""What makes the skin BASICS' (core/tools/make_skin.py imports this and cards.py): names and Q-Link layouts."""
from cards import PX, UNIT_PX

NAME = "BASICS"                         # printed on every panel
UNIT = UNIT_PX
THEME = "studio"                        # the rack's own parts (core/tools/studio.py)
CARD_STYLE = "studio"                   # and the cards: drawn in the theme, a type colour each
PROFILE = dict(places=None, nctl=12, njack=12, nlamp=16, whole_wide=False)
SINGLES = ()
SHORT = {}                              # rack-bar names that are too long

def shown_name(t):
    return t

def short_control(n, t):
    return n

def section_spans(t, w):
    return None

def qlink_layout():
    one = lambda t, *b: (t, [(t, list(b))])
    return dict([
        one("KEYS", ["VOICES", "BEND RANGE"], ["REFERENCE"]),
        one("VCO", ["FREQ", "PW", "FM", "PW CV"], ["FM MODE", "SYNC MODE"]),
        one("VCF", ["CUTOFF", "RES", "DRIVE", "FREQ CV"], ["RES CV", "DRIVE CV"]),
        one("ADSR", ["ATTACK", "DECAY", "SUSTAIN", "RELEASE"], ["ATT CV", "DEC CV", "SUS CV", "REL CV"]),
        one("VCA", ["LEVEL", "RESPONSE"]),
        one("MIDI-CV", ["PORTAMENTO", "TRANSPOSE", "BEND RANGE", "REFERENCE"]),
        one("TUNER", ["A4"]),
        one("QUANTIZER", ["SCALE", "ROOT"]),
        one("CLOCK", ["RATE", "SWING", "SYNC"]),
        one("CV-NOTE", ["CHANNEL", "OCTAVE"]),
        one("CV-CC", ["CC 1", "CC 2", "CC 3", "CC 4"], ["CH 1", "CH 2", "CH 3", "CH 4"], ["RANGE"]),
        one("CV OUT", ["PORT %d" % n for n in (1, 2, 3, 4)], ["MODE %d" % n for n in (1, 2, 3, 4)]),
    ])
