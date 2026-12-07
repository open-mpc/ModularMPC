"""What makes the cards this family's (core/tools/make_skin.py reads it): names and the Q-Link layouts."""
from cards import PX, UNIT_PX

NAME = "EXAMPLE"                        # the family name printed on every panel (no trademarks: sdk/docs/CONTRACT.md 6)
UNIT = UNIT_PX
THEME = "studio"                        # the rack's own parts (core/tools/studio.py)
CARD_STYLE = "studio"                   # and the cards: drawn in the theme, a type colour each
PROFILE = dict(places=None, nctl=12, njack=12, nlamp=8, whole_wide=False)
SINGLES = ()
SHORT = {}                              # rack-bar names that are too long

def shown_name(t):
    return t

def short_control(n, t):
    return n

def section_spans(t, w):
    return None

def qlink_layout():
    """Per module: [(section title, [rows of up to 4 control names])]. A row is four Q-Links; a card of one section has the title of its type.
    The controls you use most come first. A control missing here can only be turned on the touchscreen."""
    one = lambda t, *b: (t, [(t, list(b))])
    return dict([
        one("ATTEN", ["GAIN", "OFFSET"]),
        one("LFO", ["RATE", "SHAPE", "DEPTH"]),
    ])
