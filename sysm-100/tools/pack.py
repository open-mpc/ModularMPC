"""What makes the skin SYSM-100's (core/tools/make_skin.py imports this and cards.py): names, descriptions, Q-Link layouts."""
from cards import CARDS, PX, UNIT_PX

NAME = "SYSM-100"                       # printed on every panel
UNIT = UNIT_PX

SINGLES = ("112", "121", "130", "132", "140", "165")      # modules that also come as one half (type + "S")

def shown_name(t):
    return t[:-1] if t.endswith("S") and t[:-1] in SINGLES else t

DESCR = {"110": "VCO - VCF - VCA", "112": "DUAL VCO", "121": "DUAL VCF", "130": "DUAL VCA", "131": "OUTPUT MIXER", "132": "DUAL MIXER, CV SOURCE",
         "140": "DUAL ENVELOPE, LFO", "150": "RING, NOISE, S&H, LFO", "165": "DUAL PORTAMENTO", "172": "PHASER, DELAYS",
         "173": "SIGNAL GATES, MULTIPLES", "174": "PARAMETRIC EQ", "182": "ANALOG SEQUENCER", "MIDI-CV": "MPC MIDI TO CV", "CV EXP": "VOICES 2 - 4",
         "112S": "SINGLE VCO", "121S": "SINGLE VCF", "130S": "SINGLE VCA", "132S": "SINGLE MIXER", "140S": "ENVELOPE, LFO", "165S": "SINGLE PORTAMENTO"}

SHORT = {"MIDI-CV": "MIDI", "CV EXP": "EXP"}                  # on the rack bar's narrow cells
SHORT.update({s + "S": s for s in SINGLES})

def short_control(n, t):
    """A control's name on a Q-Link of type t."""
    if shown_name(t) != t:      # a single version has no second half to tell apart
        for p in ("A ", "CH-1 ", "MIXER 1 "):
            if n.startswith(p):
                n = n[len(p):]
    return n

def section_spans(t, w):
    """Where a card's Q-Link sections are (mm), if they are not its pill headings; w: the card's width."""
    if t == "182":              # two channels share the steps' heading
        edge = 2.85 * UNIT / PX
        return [(0, edge), (0, edge), (edge, w)]
    return None

def qlink_layout():
    """{type: [(section title, [up to four banks of up to four control names])]}. Bank A is what a hand goes to first (pitch, cutoff,
    resonance, the envelope's A D S R), bank B that section's modulation, C and D the neighbouring sections."""
    both = lambda p, ns: [p + n for n in ns]
    Q = {}
    vco = ["PITCH", "RANGE", "WAVE", "PW"]; vcom = ["VCO MOD 1", "VCO MOD 2"]
    vcf = ["CUTOFF", "RES", "VCF SIG 1", "VCF SIG 2"]; vcfm = ["VCF MOD 1", "VCF MOD 2"]
    vca = ["INITIAL GAIN", "VCA SIG 1", "VCA SIG 2"]; vcam = ["VCA MOD 1", "VCA MOD 2"]
    Q["110"] = [("VCO", [vco, vcom, vcf, vcfm]), ("VCF", [vcf, vcfm, vco, ["INITIAL GAIN", "VCA MOD 1", "VCA SIG 1", "VCA MOD 2"]]),
                ("VCA", [vca, vcam, vcf, vco])]
    tone = ["PITCH", "RANGE", "WAVE", "MANUAL PW"]; mod = ["MOD 1", "MOD 2", "MOD 3", "EXT PW"]
    Q["112"] = [("VCO", [both(a, tone), both(a, mod), both(b, tone), [b + "MOD 1", b + "MOD 2", a + "SYNC", b + "SYNC"]])
                for a, b in (("A ", "B "), ("B ", "A "))]
    tone = ["CUTOFF", "RES", "HPF", "SIG 1"]; mod = ["MOD 1", "MOD 2", "MOD 3", "SIG 2"]
    Q["121"] = [("VCF", [both(a, tone), both(a, mod), both(b, tone), both(b, mod)]) for a, b in (("A ", "B "), ("B ", "A "))]
    e = lambda n: both("ENV-%d " % n, ["ATTACK", "DECAY", "SUSTAIN", "RELEASE"])
    lfo = ["FREQ", "WAVEFORM", "DELAY", "FREQ RANGE"]; sw = ["ENV-1 GATE", "ENV-2 GATE", "OUTPUT LEVEL", "KYBD TRIG"]
    Q["140"] = [("ENV-1", [e(1), e(2), lfo, sw]), ("ENV-2", [e(2), e(1), lfo, sw]), ("LFO", [lfo, ["OUTPUT LEVEL", "KYBD TRIG"], e(1), e(2)])]
    st = lambda ch, a: ["CH-%d STEP %d" % (ch, i) for i in range(a, a + 4)]
    run = ["TEMPO", "GATE TIME", "PORTAMENTO", "STEP NUMBER"]
    Q["182"] = [("CH-1", [st(1, 1), st(1, 5), run, ["CH-1 RANGE", "MODE", "SERIES"]]),
                ("CH-2", [st(2, 1), st(2, 5), run, ["CH-2 RANGE", "MODE", "SERIES"]]),
                ("CONTROL", [run, ["MODE", "SERIES", "CH-1 RANGE", "CH-2 RANGE"], st(1, 1), st(1, 5)])]
    one = lambda t, *b: Q.__setitem__(t, [(t, list(b))])
    one("130", ["A INITIAL GAIN", "A SIG 1", "B INITIAL GAIN", "B SIG 1"], ["A MOD 1", "A MOD 2", "B MOD 1", "B MOD 2"],
        ["A SIG 2", "A SIG 3", "B SIG 2", "B SIG 3"], ["A MOD 3", "B MOD 3", "A CURVE", "B CURVE"])
    one("131", ["VOLUME %d" % i for i in (1, 2, 3, 4)], ["PANPOT %d" % i for i in (1, 2, 3, 4)], ["MASTER VOLUME", "MIXING LEVEL", "STANDARD OSC"])
    one("132", ["MIXER 1 LEVEL %d" % i for i in (1, 2, 3, 4)], ["MIXER 2 LEVEL %d" % i for i in (1, 2, 3, 4)], ["+10V", "-10V"])
    one("150", ["FREQ", "WAVEFORM", "CLOCK RATE", "LAG TIME"], ["DELAY", "FREQ RANGE", "OUTPUT LEVEL", "S&H SOURCE"], ["KYBD TRIG"])
    one("165", ["CH-1 INITIAL", "CH-2 INITIAL", "CH-1 MPX", "CH-2 MPX"], ["CH-1 EFFECT", "CH-2 EFFECT"])
    one("172", ["SHIFT FREQ", "PHASE RESONANCE", "DELAY TIME", "DELAY RESONANCE"], ["PHASE MOD INTENSITY", "DELAY MOD INTENSITY", "LFO FREQ", "THRESHOLD"],
        ["GATE DELAY TIME", "GATE TIME", "PHASE EFFECT", "DELAY EFFECT"])
    one("174", ["LEVEL %d" % i for i in (1, 2, 3, 4)], ["FREQUENCY %d" % i for i in (1, 2, 3, 4)], ["BAND WIDTH %d" % i for i in (1, 2, 3, 4)], ["EQ"])
    one("MIDI-CV", ["PORTAMENTO", "TRANSPOSE", "BEND RANGE"])
    one("CV EXP", ["MODE"])
    tone = ["PITCH", "RANGE", "WAVE", "MANUAL PW"]
    one("112S", both("A ", tone), both("A ", ["MOD 1", "MOD 2", "MOD 3", "EXT PW"]), ["A SYNC"])
    one("121S", both("A ", ["CUTOFF", "RES", "HPF", "SIG 1"]), both("A ", ["MOD 1", "MOD 2", "MOD 3", "SIG 2"]), ["A SIG 3"])
    one("130S", both("A ", ["INITIAL GAIN", "SIG 1", "SIG 2", "SIG 3"]), both("A ", ["MOD 1", "MOD 2", "MOD 3", "CURVE"]))
    one("132S", ["MIXER 1 LEVEL %d" % i for i in (1, 2, 3, 4)])
    one("165S", ["CH-1 INITIAL", "CH-1 MPX", "CH-1 EFFECT"])
    Q["140S"] = [("ENV", [e(1), lfo, ["ENV-1 GATE", "OUTPUT LEVEL", "KYBD TRIG"]]), ("LFO", [lfo, ["OUTPUT LEVEL", "KYBD TRIG", "ENV-1 GATE"], e(1)])]
    return Q
