"""What every pack's cards.py shares: the card's measures, the fixed bottom row, and the check against the engine."""
from items import J, S, T, A, L

PX = 4.6                       # px per mm on the page: one scale for every card and part
UNIT_PX, CARD_H_PX = 320, 562
STRIP_H_PX = 628 - CARD_H_PX   # the bottom row
U = UNIT_PX / PX               # 69.57 mm
H = CARD_H_PX / PX             # 122.2 mm
TOPJ, BOTJ = 27.0, 111.0       # the usual jack rows
F0, F1 = 39.0, 94.0            # the usual fader track

def _p(v):
    return v / PX

STRIP = [T("KEY", _p(46), _p(20), 2.2), T("BOARD", _p(46), _p(33), 2.2), T("BUS", _p(46), _p(46), 2.2)] + [
    it for n, x in (("CV", 96), ("GATE", 172), ("TRIG", 248)) for it in (
        J(n + " IN", _p(x), _p(33)), J(n + " OUT", _p(x + 36), _p(33)), A((_p(x + 17), _p(33)), (_p(x + 19), _p(33)), head=False),
        T(n, _p(x + 18), _p(9), 2.2), T("IN", _p(x - 1), _p(57), 1.7), T("OUT", _p(x + 37), _p(57), 1.7))] + [
    T("OUTPUT", _p(905), _p(33), 2.4),
    dict(S("LEVEL", 0, 0, 0), x0=_p(942), x1=_p(1066), y=_p(33), horizontal=True),
    T("0", _p(955), _p(7), 1.6), T("LEVEL", _p(1004), _p(7), 1.8), T("10", _p(1053), _p(7), 1.6),
    J("L", _p(1098), _p(37), None), J("R", _p(1134), _p(37), None), J("MONO", _p(1171), _p(37), None),
    T("L", _p(1098), _p(11), 2.0), T("R", _p(1134), _p(11), 2.0), T("MONO", _p(1171), _p(11), 2.0),
    L("LIMIT LED", _p(979), _p(56)), T("LIMIT", _p(1004), _p(56), 1.7),
] + [dict(kind="line", x0=_p(x0), y0=_p(y0), x1=_p(x1), y1=_p(y1)) for x0, y0, x1, y1 in      # the 191J's white rules
     ((304, 6, 304, 58), (872, 6, 872, 58), (36, 63, 1244, 63))]

def check(CARDS, path):
    eng, cur = {}, None
    for line in open(path):
        k, _, rest = line.rstrip("\n").partition(" ")
        if k == "MODULE":
            cur = rest; eng[cur] = {"J": [], "C": [], "L": []}
        elif k in ("J", "C", "L"):
            eng[cur][k].append(rest.split("|")[0])
    bad = 0
    for t, e in eng.items():
        if t == "STRIP":
            names = [i["name"] for i in STRIP if i["kind"] in ("jack", "slider")]
            for n in e["J"] + e["C"]:
                if n not in names: print("STRIP missing:", n); bad += 1
            continue
        if t not in CARDS:
            print("missing card:", t); bad += 1; continue
        units, items = CARDS[t]
        w = units * U
        jacks = [i["name"] for i in items if i["kind"] == "jack"]
        ctrls = [i["name"] for i in items if i["kind"] in ("slider", "knob", "switch", "button")]
        for n in e["J"]:
            if n not in jacks: print(t, "jack missing:", n); bad += 1
        for n in jacks:
            if n not in e["J"]: print(t, "jack not in engine:", n); bad += 1
        for n in e["C"]:
            if n not in ctrls: print(t, "control missing:", n); bad += 1
        for n in ctrls:
            if n not in e["C"]: print(t, "control not in engine:", n); bad += 1
        leds = [i["name"] for i in items if i["kind"] == "led"]
        if sorted(leds) != sorted(e["L"]): print(t, "lamps differ:", leds, e["L"]); bad += 1
        for i in items:
            yy = i.get("y", i.get("y1"))
            if "x" in i and not (0 <= i["x"] <= w and 0 <= yy <= H): print(t, "off card:", i.get("name", i.get("text")), i["x"], yy); bad += 1
    print("cards check:", "OK" if not bad else "%d problems" % bad)
    return bad

