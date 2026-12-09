"""What makes the skin SYS-55's (core/tools/make_skin.py imports this and cards.py): names, descriptions, Q-Link layouts."""
from cards import PX, UNIT_PX

NAME = "SYS-55"                     # the self-contained plugin: on its own pages
SERIES = "900 Series"               # its modules' series: on cards, the Modules page and the website
UNIT = UNIT_PX
THEME = "studio"                        # the rack's own parts (core/tools/studio.py)
CARD_STYLE = "moog"                     # the cards: our own drawing after the originals' panels (tools/moog_look.py)
TITLES = {"921": "VOLTAGE CONTROLLED OSCILLATOR", "904A": "VOLTAGE CONTROLLED LOW PASS FILTER",
          "904B": "VOLTAGE CONTROLLED HIGH PASS FILTER", "902": "VOLTAGE CONTROLLED\nAMPLIFIER", "911": "ENVELOPE GENERATOR",
          "CP3A": "MIXER", "903A": "RANDOM SIGNAL\nGENERATOR", "907": "FIXED FILTER BANK", "995": "ATTENUATORS",
          "911A": "DUAL TRIGGER\nDELAY", "912": "ENVELOPE\nFOLLOWER", "960": "SEQUENTIAL CONTROLLER", "961": "INTERFACE",
          "962": "SEQUENTIAL SWITCH", "905": "REVERBERATION\nUNIT", "914": "FIXED FILTER BANK", "MIDI-CV": "MPC MIDI\nTO CV"}

def _look():
    import importlib.util, os, sys
    key = "sys55_moog_look"
    if key not in sys.modules:
        spec = importlib.util.spec_from_file_location(key, os.path.join(os.path.dirname(os.path.abspath(__file__)), "moog_look.py"))
        sys.modules[key] = m = importlib.util.module_from_spec(spec)
        spec.loader.exec_module(m)
    return sys.modules[key]

def card_art(t, items, units, px):
    """A card, drawn whole (core/tools/make_skin.py: no Blender render, no theme colour)."""
    from cardlib import CARD_H_PX
    return _look().card_from_items(items, int(round(units * UNIT_PX)), CARD_H_PX, px, TITLES.get(t, t), t).convert("RGB")

def moving_frames(t, i, px):
    return _look().moving(i, px)

def strip_art(items, w, h, px, geo):
    return _look().strip_art(items, w, h, px, geo)

def blank_art(n, w, h):
    return _look().blank_art(n, w, h)

def PICKER_TILE(size, name, descr, units, colour, on):
    return _look().picker_tile(size, name, descr, units, colour, on)

def picker_style(t):
    return PICKER_TILE if t in TITLES else None         # (the Empty tile: the theme's)

# the rack's own pages (settings, presets, picker, buttons) in the studio theme's layout, in these colours and face
THEME_PALETTE = dict(BG=(8, 8, 8), PANEL=(20, 20, 21), RAISED=(40, 40, 42), LINE=(96, 96, 98), TEXT=(236, 236, 230),
                     MUTED=(150, 150, 146), ACCENT=(236, 96, 40), WELL=(5, 5, 5), FACE="RobotoCondensed-%s.ttf")
PROFILE = dict(places=None, nctl=32, njack=32, nlamp=8, whole_wide=False)
SINGLES = ()
PICK_TILE_H = 96                        # 17 modules and Empty: five rows of tiles on the page
SHORT = {"MIDI-CV": "MIDI"}             # rack-bar names that are too long

def shown_name(t):
    return t

def short_control(n, t):
    """A control's name on a Q-Link."""
    return {"FIXED CONTROL VOLTAGE": "FIXED CV", "REGENERATION": "REGEN", "T1 ATTACK": "ATTACK", "T2 DECAY": "DECAY",
            "T3 RELEASE": "RELEASE", "E SUS": "SUSTAIN", "SWITCH-ON TIME 1": "TIME 1", "SWITCH-ON TIME 2": "TIME 2",
            "REVERBERATION": "REVERB"}.get(n, n)

def section_spans(t, w):
    """Where a card's Q-Link sections are (mm), if not its heading's: the 960's steps, then its clock."""
    if t == "960":
        return [(0, 224.0), (224.0, w)]
    return None

def qlink_layout():
    one = lambda t, *b: (t, [(t, list(b))])
    return dict([
        one("921", ["FREQUENCY", "RANGE", "WIDTH", "WIDTH CV"]),
        one("904A", ["FIXED CONTROL VOLTAGE", "REGENERATION", "RANGE"]),
        one("904B", ["FIXED CONTROL VOLTAGE", "REGENERATION", "RANGE"]),
        one("902", ["FIXED CONTROL VOLTAGE", "RESPONSE"]),
        one("911", ["T1 ATTACK", "T2 DECAY", "E SUS", "T3 RELEASE"]),
        one("CP3A", ["LEVEL 1", "LEVEL 2", "LEVEL 3", "LEVEL 4"], ["MASTER"]),
        one("911A", ["DELAY 1", "DELAY 2", "COUPLING"]),
        one("912", ["THRESHOLD", "RESPONSE"]),
        ("960", [("STEPS", [["A %d" % i for i in (1, 2, 3, 4)], ["A %d" % i for i in (5, 6, 7, 8)], ["B %d" % i for i in (1, 2, 3, 4)], ["B %d" % i for i in (5, 6, 7, 8)]]),
                 ("CLOCK", [["CLOCK", "CLOCK RANGE", "TIMING", "RUN"], ["C %d" % i for i in (1, 2, 3, 4)], ["C %d" % i for i in (5, 6, 7, 8)],
                            ["RANGE A", "RANGE B", "RANGE C"]])]),
        one("961", ["SENSITIVITY", "SWITCH-ON TIME 1", "SWITCH-ON TIME 2"]),
        one("962", ["STAGE 1", "STAGE 2", "STAGE 3"]),
        one("905", ["REVERBERATION"]),
        one("914", ["LOW PASS", "125 HZ", "175 HZ", "250 HZ"], ["350 HZ", "500 HZ", "700 HZ", "1000 HZ"], ["1400 HZ", "2000 HZ", "2800 HZ", "4000 HZ"], ["5600 HZ", "HIGH PASS"]),
        one("903A", ["LEVEL"]),
        one("907", ["LOW PASS", "250 HZ", "350 HZ", "500 HZ"], ["700 HZ", "1000 HZ", "1400 HZ", "2000 HZ"], ["2800 HZ", "HIGH PASS"]),
        one("995", ["LEVEL 1", "LEVEL 2", "LEVEL 3"]),
        one("MIDI-CV", ["TRANSPOSE", "BEND RANGE", "PORTAMENTO"], ["REFERENCE"]),
    ])
