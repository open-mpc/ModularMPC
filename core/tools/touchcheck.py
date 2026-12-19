#!/usr/bin/env python3
"""Where a finger lands: the touch box of every control on a card, and what lies under it.
    PACK=<pack folder> python3 core/tools/touchcheck.py            (sdk/tools/modcheck.py runs this)
A control's touch box is its picture's frame (the pack's own frames, else the plugin's studio parts). The controls' layer lies above the
jacks', so a frame that reaches a jack takes the touch meant for it. Prints one FAIL or WARN line per finding:
  FAIL  a control's touch box covers a jack's centre; a knob, button or tap-key with a side under 7 mm (a finger is wider)
  WARN  a slide switch or fader narrower than 7 mm; a box that reaches the edge of a jack's socket; two controls' boxes overlapping (the one drawn last wins); a two-position drag switch
        (a drag is easy to miss with a finger and cannot be sent by the remote tool: tap=True makes it a tap-key)"""
import math, os, sys
sys.path[:0] = [os.path.dirname(os.path.abspath(__file__)), os.path.join(os.path.abspath(os.environ.get("PACK", os.getcwd())), "tools")]
import draw, make_skin as M            # noqa: E402 (they read PACK)

MIN_SIDE = 7.0
CONTROLS = ("knob", "switch", "slider", "button")

def touch_box(t, i):
    """((x0, y0, x1, y1), exact) in mm of the frame a control is touched in, or None. exact: the pack's own frames (else an estimate from the studio parts)."""
    got = M.own_moving(t, i)
    exact = bool(got)
    if got:
        w, h = (v / M.PX for v in got[1][0].size)
    elif i["kind"] == "knob":
        w = h = i["d"] + 4.0
    elif i["kind"] == "switch":
        w, h = (v / M.PX for v in M.switch_size(len(i["values"]), i["orient"]))
    elif i["kind"] == "slider":
        return (i["x"] - 4.45, i["y0"], i["x"] + 4.45, i["y1"]), False
    elif i["kind"] == "button":
        w = h = 9.0
    else:
        return None
    return (i["x"] - w / 2, i["y"] - h / 2, i["x"] + w / 2, i["y"] + h / 2), exact

def touch_boxes(t, items):
    return [(i, got[0], got[1]) for i in items if i["kind"] in CONTROLS for got in [touch_box(t, i)] if got]

def _hit(b, x, y, r=0.0):
    """Does the circle (x, y, r) reach the box? 0 = no, 1 = reaches it, 2 = its centre is inside."""
    if b[0] <= x <= b[2] and b[1] <= y <= b[3]:
        return 2
    nx, ny = min(max(x, b[0]), b[2]), min(max(y, b[1]), b[3])
    return 1 if math.hypot(x - nx, y - ny) < r else 0

def findings(t, items):
    out = []
    boxes = touch_boxes(t, items)
    jacks = [i for i in items if i["kind"] == "jack"]
    drag = []
    for i, b, exact in boxes:
        name = "%s %s" % (i["kind"], i["name"])
        if min(b[2] - b[0], b[3] - b[1]) < MIN_SIDE - 1e-6 and not i.get("within"):
            out.append(("FAIL" if i["kind"] in ("knob", "button") or i.get("tap") else "WARN",       # (a slide switch is a narrow part by nature: a warning)
                        "%s: %s's touch box is %.1f x %.1f mm (7 mm or more each way: a finger)" % (t, name, b[2] - b[0], b[3] - b[1])))
        for j in jacks:
            h = _hit(b, j["x"], j["y"], 3.4)
            if h == 2:
                out.append(("FAIL", "%s: %s's touch box covers jack %s: a touch on the jack turns the control" % (t, name, j["name"])))
            elif h == 1:
                out.append(("WARN", "%s: %s's touch box reaches the socket of jack %s" % (t, name, j["name"])))
        if i["kind"] == "switch" and len(i["values"]) == 2 and not i.get("tap") and not i.get("within"):
            drag.append(i["name"])
    if drag:
        out.append(("WARN", "%s: %s %s two-position drag switch%s: set tap=True to make %s a tap-key (a finger and the remote tool both miss a drag)"
                    % (t, ", ".join(drag), "is a" if len(drag) == 1 else "are", "" if len(drag) == 1 else "es", "it" if len(drag) == 1 else "each")))
    for a in range(len(boxes)):
        for c in range(a + 1, len(boxes)):
            (ia, A, ea), (ic, C, ec) = boxes[a], boxes[c]
            if not (ea and ec):
                continue                      # (an estimate: only a pack's own frames are exact enough to blame)
            if ia.get("within") == ic["name"] or ic.get("within") == ia["name"]:
                continue
            ox, oy = min(A[2], C[2]) - max(A[0], C[0]), min(A[3], C[3]) - max(A[1], C[1])
            if ox > 0 and oy > 0 and ox * oy > 2.0:
                out.append(("WARN", "%s: the touch boxes of %s and %s overlap (%.0f mm2): the one drawn last takes the touch" % (t, ia["name"], ic["name"], ox * oy)))
    return out

BADGE_CLASH = 150      # px (at 9.2 px/mm) of print or parts under a Q-Link number before it is worth a warning

def badge_findings(t):
    """Q-Link numbers that have no clear place on the card (the plugin puts each beside its control, where nothing is printed; if there is
    no such place it sits on print). The section corners the plugin draws are placed at run time and are not checked here."""
    out = []
    for name, (x, y, n) in M.badge_places(t).items():
        if n > BADGE_CLASH:
            out.append(("WARN", "%s: the Q-Link number of %s has no clear place (it lands on %d px of print or parts, at %.0f,%.0f mm): leave room beside the control" % (t, name, n, x, y)))
    return out

if __name__ == "__main__":
    from cards import CARDS
    for t, (units, items) in CARDS.items():
        for level, msg in findings(t, items) + badge_findings(t):
            print(level, msg)
