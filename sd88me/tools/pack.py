"""What makes the cards this series' (core/tools/make_skin.py reads it): names, the look, and the Q-Link layouts."""
from cards import PX, UNIT_PX

NAME = "SD88ME"                            # the series name (the SD88ME brand: its own look, tools/panel_look.py)
UNIT = UNIT_PX
THEME = "studio"                           # the rack's own parts (core/tools/studio.py)
CARD_STYLE = "own"                         # the cards: drawn by tools/panel_look.py
PROFILE = dict(places=None, nctl=48, njack=24, nlamp=16, whole_wide=False)
SINGLES = ()
SHORT = {}

def _look():
    import importlib.util, os, sys
    key = "sd88me_panel_look"
    if key not in sys.modules:
        spec = importlib.util.spec_from_file_location(key, os.path.join(os.path.dirname(os.path.abspath(__file__)), "panel_look.py"))
        sys.modules[key] = m = importlib.util.module_from_spec(spec)
        spec.loader.exec_module(m)
    return sys.modules[key]

def card_art(t, items, units, px):
    """A card, whole (tools/panel_look.py)."""
    import sys
    if "badge_places" in (sys._getframe(1).f_code.co_name, sys._getframe(2).f_code.co_name):   # (2: through the rack's own pack.py)
        return _look().print_map(t)            # the rack looks for room for its Q-Link numbers: what is printed, as light on dark
    return _look().card(t, items, units)

def PICKER_TILE(size, name, descr, units, colour, on):
    return _look().picker_tile(size, name, descr, units, colour, on)

def picker_style(t):
    return PICKER_TILE

def moving_frames(t, i, px):
    return _look().moving(i, px)

def lamp_strip(t, i):
    """A lamp that draws itself (art="ring"): (key, two frames), else None for the plugin's own."""
    return _look().lamp_ring() if i.get("art") == "ring" else None

def shown_name(t):
    return t

def short_control(n, t):
    return n

def section_spans(t, w):
    return None

def qlink_layout():
    """Per module: [(section title, [rows of up to 4 control names])]. The controls you use most come first; a control missing here can only
    be turned on the touchscreen (the gate pads are pads: tap them)."""
    return {"CARTESIAN": [
        ("STEPS", [["PITCH %d" % (4 * r + c + 1) for c in range(4)] for r in range(4)]),
        ("SETUP", [["ROOT", "SCALE", "RANGE", "OCTAVE"], ["PATH", "GATE LEN", "X DIR", "Y DIR"], ["X LOCK", "Y LOCK"]]),
    ]}
