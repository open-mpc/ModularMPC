"""BASICS EXTRA: names and Q-Link layouts (core/tools/make_skin.py, through modular/tools/packs.py)."""
from cardlib import UNIT_PX

NAME = "BASICS"                         # its series: the open-source modules
UNIT = UNIT_PX
THEME = "studio"
CARD_STYLE = "studio"
SINGLES = ()
SHORT = {}

def shown_name(t):
    return t

def short_control(n, t):
    return n

def section_spans(t, w):
    return None

def qlink_layout():
    one = lambda t, *b: (t, [(t, list(b))])
    return dict([
        one("POLY LFO", ["FREQ", "PW", "FM", "PW CV"], ["RANGE", "INVERT"]),
        one("MIXER", ["LEVEL 1", "LEVEL 2", "LEVEL 3", "LEVEL 4"], ["MIX"]),
    ])
