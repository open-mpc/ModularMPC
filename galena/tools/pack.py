"""What makes the skin GALENA-900's (core/tools/make_skin.py imports this and cards.py): names, descriptions, Q-Link layouts."""
from cards import PX, UNIT_PX

NAME = "GALENA-900"                     # printed on every panel
UNIT = UNIT_PX
THEME = "studio"                        # the rack's own parts (core/tools/studio.py)
CARD_STYLE = "studio"                   # and the cards, in the theme: a type colour each
PROFILE = dict(places=None, nctl=12, njack=12, nlamp=8, whole_wide=False)
SINGLES = ()
SHORT = {"MIDI-CV": "MIDI"}             # rack-bar names that are too long

def shown_name(t):
    return t

def short_control(n, t):
    """A control's name on a Q-Link."""
    return {"FIXED CONTROL VOLTAGE": "FIXED CV", "REGENERATION": "REGEN", "T1 ATTACK": "ATTACK", "T2 DECAY": "DECAY",
            "T3 RELEASE": "RELEASE", "E SUS": "SUSTAIN"}.get(n, n)

def section_spans(t, w):
    return None

def qlink_layout():
    one = lambda t, *b: (t, [(t, list(b))])
    return dict([
        one("921", ["FREQUENCY", "RANGE", "WIDTH", "WIDTH CV"]),
        one("904A", ["FIXED CONTROL VOLTAGE", "REGENERATION", "RANGE"]),
        one("904B", ["FIXED CONTROL VOLTAGE", "REGENERATION", "RANGE"]),
        one("902", ["FIXED CONTROL VOLTAGE", "RESPONSE"]),
        one("911", ["T1 ATTACK", "T2 DECAY", "E SUS", "T3 RELEASE"]),
        one("984", ["LEVEL 1", "LEVEL 2", "LEVEL 3", "LEVEL 4"], ["MASTER"]),
        one("903A", ["LEVEL"]),
        one("907", ["LOW PASS", "250 HZ", "350 HZ", "500 HZ"], ["700 HZ", "1000 HZ", "1400 HZ", "2000 HZ"], ["2800 HZ", "HIGH PASS"]),
        one("995", ["LEVEL 1", "LEVEL 2", "LEVEL 3"]),
        one("MIDI-CV", ["TRANSPOSE", "BEND RANGE", "PORTAMENTO"]),
    ])
