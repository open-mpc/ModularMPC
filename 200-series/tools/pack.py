"""What makes the cards this series' (core/tools/make_skin.py reads it): names and the Q-Link layouts."""
from cards import PX, UNIT_PX

NAME = "200 SERIES"                        # the series name printed on every panel (no trademarks: sdk/docs/CONTRACT.md 6)
UNIT = UNIT_PX
THEME = "studio"                        # the rack's own parts (core/tools/studio.py)
CARD_STYLE = "own"                      # the cards: our own renders (tools/panel_look.py)
PROFILE = dict(places=None, nctl=32, njack=16, nlamp=8, whole_wide=False)
SINGLES = ()
SHORT = {"205 MATRIX MIXER": "205", "207 MIXER": "207", "292 LOPASS GATE": "292", "281 QUAD FUNCTION": "281", "259 COMPLEX OSC": "259", "266 UNCERTAINTY": "266", "284 QUAD ENVELOPE": "284", "291 DUAL FILTER": "291", "258 DUAL OSC": "258"}                              # rack-bar names that are too long

def _look():
    import importlib.util, os, sys
    key = "series200_panel_look"
    if key not in sys.modules:
        spec = importlib.util.spec_from_file_location(key, os.path.join(os.path.dirname(os.path.abspath(__file__)), "panel_look.py"))
        sys.modules[key] = m = importlib.util.module_from_spec(spec)
        spec.loader.exec_module(m)
    return sys.modules[key]

def card_art(t, items, units, px):
    """A card, whole: its Blender render (art/, made by tools/blender/render.sh from tools/cards.py)."""
    import sys
    if "badge_places" in (sys._getframe(1).f_code.co_name, sys._getframe(2).f_code.co_name):   # (2: through the rack's own pack.py)
        # the rack looks for room for its Q-Link numbers and takes what is light for print,
        return _look().print_map(t)                          # which on a pale panel is everything: give it the print as light on dark
    return _look().card(t)

def PICKER_TILE(size, name, descr, units, colour, on):
    return _look().picker_tile(size, name, descr, units, colour, on)

def picker_style(t):
    return PICKER_TILE

def moving_frames(t, i, px):
    return _look().moving(i, px)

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
        one("284 QUAD ENVELOPE", *[["%s %s" % (n, k) for n in "1234"] for k in ("ATTACK", "DURATION", "DECAY", "DELAY")]),
        one("291 DUAL FILTER", ["1 CENTER FREQ", "1 BANDWIDTH", "2 CENTER FREQ", "2 BANDWIDTH"], ["1 CF CV AMT", "1 BW CV AMT", "2 CF CV AMT", "2 BW CV AMT"],
            ["1 FM AMT", "1 Q", "2 FM AMT", "2 Q"]),
        one("258 DUAL OSC", ["1 FREQ", "1 SHAPE", "2 FREQ", "2 SHAPE"], ["1 FINE", "1 FM AMT", "2 FINE", "2 FM AMT"],
            ["1 CV AMT", "1 CV 2 AMT", "2 CV AMT", "2 CV 2 AMT"]),
        one("266 UNCERTAINTY", ["FRV 1 RATE", "FRV 2 RATE", "QUANTIZE", "PROBABILITY"], ["TIME"]),
        one("259 COMPLEX OSC", ["PITCH", "TIMBRE", "ORDER", "SYMMETRY"], ["M FREQ", "MOD INDEX", "TIMBRE CV AMT", "INDEX CV AMT"],
            ["FM AMT", "PITCH CV AMT", "M FM AMT", "M CV AMT"], ["FINE", "M FINE", "WAVE", "M RANGE"]),
        one("281 QUAD FUNCTION", ["A ATTACK", "A DECAY", "B ATTACK", "B DECAY"], ["C ATTACK", "C DECAY", "D ATTACK", "D DECAY"],
            ["A MODE", "B MODE", "C MODE", "D MODE"], ["A-B QUAD", "C-D QUAD", "B LEVEL", "D LEVEL"]),
        one("292 LOPASS GATE", ["1 LEVEL", "2 LEVEL", "3 LEVEL", "4 LEVEL"], ["1 MODE", "2 MODE", "3 MODE", "4 MODE"]),
        one("205 MATRIX MIXER", ["1>A", "2>A", "3>A", "4>A"], ["1>B", "2>B", "3>B", "4>B"], ["1>C", "2>C", "3>C", "4>C"], ["1>D", "2>D", "3>D", "4>D"]),
        one("207 MIXER", ["A LEVEL", "B LEVEL", "C LEVEL", "D LEVEL"], ["E LEVEL", "F LEVEL", "B PAN", "C PAN"],
            ["D PAN", "E PAN", "A PROG", "B PROG"], ["C PROG", "D PROG", "E PROG", "F PROG"]),
    ])
