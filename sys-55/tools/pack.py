"""What makes the skin SYS-55's (core/tools/make_skin.py imports this and cards.py): names, descriptions, Q-Link layouts."""
from cards import PX, UNIT_PX

NAME = "SYS-55"                     # printed on every panel
UNIT = UNIT_PX
THEME = "studio"                        # the rack's own parts (core/tools/studio.py)
CARD_STYLE = "studio"                   # and the cards, in the theme: a type colour each
PROFILE = dict(places=None, nctl=32, njack=32, nlamp=8, whole_wide=False)
SINGLES = ()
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
        one("MIDI-CV", ["TRANSPOSE", "BEND RANGE", "PORTAMENTO"]),
    ])
