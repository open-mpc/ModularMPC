#!/usr/bin/env python3
"""SYSM-100 skin: panel art for every module, film strips, TUI.json / Q-Links.json, and src/layout.h + src/params.h for the plugin.
    python3 tools/make_skin.py            (needs build/modules.txt: g++ -I src tools/dump_modules.cpp ... > build/modules.txt)

The RACK tab shows a window of the rack: 8 half-unit columns above a fixed bottom row (after the 191J's). The rack is a row of
24 slots, each as wide as its module (tools/cards.py: half a unit to four units); `scroll` is the slot at the left edge. A card
starts at a column and covers the ones after it (and may run off the right edge). Every card's art, jacks and controls exist at
every column, shown by IndexedEnabling on the column's view parameter (v<k>_module: Empty, the types, Covered). The plugin keeps
the view parameters in step with the per-slot parameters. Q-Links: 16 parameters (q01..q16) that the plugin points at the
module section last tapped; numbered badges (XYPad pucks, placed by the plugin) show which control each one turns."""
import json, math, os, sys
from PIL import Image, ImageChops, ImageDraw, ImageFilter

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import draw
from cards import CARDS, STRIP, PX as CARD_PX, UNIT_PX, CARD_H_PX, STRIP_H_PX

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
OUT = os.path.join(ROOT, "skins")
PAGE_W, PAGE_H = 1280, 628
PX = CARD_PX                            # px per mm (4.6)
UNIT, CARD_H = UNIT_PX, CARD_H_PX       # 320 x 562
STRIP_Y, STRIP_H = CARD_H, STRIP_H_PX   # the bottom row: 66 px
COLW = UNIT // 2                        # a column: half a unit
COLS, SLOTS = PAGE_W // COLW, 24
NBANK, NQ = 4, 16                       # Q-Link banks per module, Q-Links
BAR_X, BAR_W, BAR_Y, BAR_H = 358, 19, STRIP_Y + 4, 36       # the rack bar: one cell per slot
CELL_PNG = 64                           # the Live III draws no Image narrower than 64 px
NCTL, NJACK, NLAMP = 25, 40, 8
PR_ROWS = 8
PR_BUTTONS = ("pr_prev", "pr_next", "pr_load", "pr_del", "pr_save")
KB_CHARS = "1234567890QWERTYUIOPASDFGHJKLZXCVBNM"     # as PresetUi::kChars; then SPACE DEL SHIFT CANCEL SAVE
COLOURS = [(214, 40, 40), (240, 200, 30), (40, 110, 220), (40, 170, 70)]
NC, NDIR = len(COLOURS), 32
POOL, HELD = 128, 24
BOX = 96                                # jack film strip frame (143 frames: 13728 px)
FR_SINGLE = 1
FR_PLAIN = FR_SINGLE + NC * NDIR
FR_STACK = FR_PLAIN + NC
FR_STACKP = FR_STACK + NC
FR_HOVER = FR_STACKP + NC
FR_SEL = FR_HOVER + 1
NFR = FR_SEL + 1
HIT_R = 22.0

def halves(t):
    return int(round(CARDS[t][0] * 2))

def read_modules(path):
    mods, cur = [], None
    for line in open(path):
        k, _, rest = line.rstrip("\n").partition(" ")
        if k == "MODULE":
            cur = {"type": rest, "jacks": [], "controls": [], "lamps": []}
            mods.append(cur)
        elif k == "J":
            n, o = rest.split("|")
            cur["jacks"].append((n, int(o)))
        elif k == "L":
            cur["lamps"].append(rest)
        elif k == "C":
            n, steps, v = rest.split("|")
            cur["controls"].append((n, int(steps), float(v)))
    return mods

# ---- parameters ------------------------------------------------------------------------------------------------------------
def param_table():
    P = []   # (id, kind, extra)
    def add(i, kind, extra=None):
        P.append((i, kind, extra))
    add("status", "int", (0, 1023, 0)); add("patching", "choice", ["Both", "Drag", "Tap"]); add("cables", "choice", ["Tails", "Full"])
    add("map", "bool", 0); add("scroll", "choice", ["Slot %d" % (c + 1) for c in range(SLOTS)]); add("prev", "bool", 0); add("next", "bool", 0)
    add("tcx", "float", 0); add("tcy", "float", 0); add("drag_x", "float", 0); add("drag_y", "float", 0)
    add("drag_col", "choice", ["Off", "Red", "Yellow", "Blue", "Green"]); add("clear", "bool", 0); add("quality", "choice", ["Eco", "HQ"])
    for c in range(NC): add("pv%d" % c, "bool", 0)
    for c in range(NC): add("hv%d" % c, "bool", 0)
    add("out_level", "float", 0); add("limit", "bool", 0)
    add("focus_req", "int", (0, COLS * NBANK, 0))
    for i in range(NQ): add("bv%02d" % i, "bool", 0)
    add("cnv", "bool", 0)
    for i in range(NQ): add("bg%02dx" % i, "puck", 0); add("bg%02dy" % i, "puck", 0)
    for i in range(4): add("cn%dx" % i, "puck", 0); add("cn%dy" % i, "puck", 0)
    for i in range(NQ): add("q%02d" % (i + 1), "float", 0)
    return P

def preset_params():   # the SETTINGS tab's presets and naming keyboard (src/preset_ui.h)
    P = [("kb_open", "bool", 0), ("kb_name", "int", (0, 1023, 0)), ("pr_sel", "int", (0, PR_ROWS, 0)), ("pr_info", "int", (0, 1023, 0))]
    P += [("pr_row%d" % r, "int", (0, 1023, 0)) for r in range(PR_ROWS)]
    P += [(n, "bool", 0) for n in PR_BUTTONS]
    P += [("kb_k%02d" % k, "bool", 0) for k in range(len(KB_CHARS) + 5)]
    return P

def full_params(types):
    P = param_table()
    menu = ["Empty"] + types
    for s in range(SLOTS):
        P.append(("w%02d" % s, "frame", (len(types) + 1) * 2))
    for s in range(SLOTS):
        P.append(("s%02d_module" % s, "choice", menu))
        for c in range(NCTL):
            P.append(("s%02d_c%02d" % (s, c + 1), "float", 0))
    for k in range(COLS):
        P.append(("v%d_module" % k, "choice", menu + ["Covered"]))
        for c in range(NCTL):
            P.append(("v%d_c%02d" % (k, c + 1), "float", 0))
        for j in range(NJACK):
            P.append(("v%d_j%02d" % (k, j + 1), "frame", NFR))
        for n in range(NLAMP):
            P.append(("v%d_l%d" % (k, n + 1), "frame", 2))
    for j in range(sum(1 for i in STRIP if i["kind"] == "jack")):
        P.append(("x_j%02d" % (j + 1), "frame", NFR))
    for c in range(NC):
        for i in range(POOL):
            P.append(("p%d_%03dx" % (c, i), "puck", 0)); P.append(("p%d_%03dy" % (c, i), "puck", 0))
    for c in range(NC):
        for i in range(HELD):
            P.append(("h%d_%02dx" % (c, i), "puck", 0)); P.append(("h%d_%02dy" % (c, i), "puck", 0))
    P.append(("ui_open", "int", (0, COLS, 0)))   # the module picker: 0 closed, k + 1 open for column k (MPC's MenuOverlay is empty for VST2)
    P.append(("pview", "bool", 0))   # set by the plugin: cables drawn in full (CABLES, MAP, or one in the hand), over the controls
    return P + preset_params()

# ---- art ----------------------------------------------------------------------------------------------------------------------
def mm(v):
    return v * PX * draw.SS

def screws(units):
    w, h = units * UNIT / PX, CARD_H / PX
    return [(4.2 if units < 1 else 5.0, 5.2), (w - (4.2 if units < 1 else 5.0), 5.2), (3.4, h - 3.3), (w - 3.4, h - 3.3)]

def crowded(i, near):
    """A fader whose scale numbers would run under the cap of the fader to its right: the group shares the right-hand one's."""
    return i["scale"] == "10" and any(j["kind"] == "slider" and 0 < j["x"] - i["x"] < 11.2 and j["y0"] < i["y1"] and j["y1"] > i["y0"] for j in near)

def panel_art(t, items, ink=False, units=1, near=None):
    """The card as flat art; ink=True: only what is printed on it (transparent elsewhere, at 2x), as Blender's texture."""
    S = draw.SS
    strip = t == "STRIP"
    W, H = int(units * UNIT), STRIP_H if strip else CARD_H
    near = items if near is None else near
    im = Image.new("RGBA", (W * S, H * S), (0, 0, 0, 0) if ink else (draw.CASE if strip else draw.PANEL) + (255,))
    d = ImageDraw.Draw(im)
    if not ink:
        d.rectangle((0, 0, im.width - 1, im.height - 1), outline=draw.PANEL_EDGE + (255,), width=S * 2)
        for x, y in (screws(units) if t != "" and not strip else []):
            draw.screw(im, mm(x), mm(y), mm(2.6 if y < 20 else 2.1))
    wmm = W / PX
    if strip:
        pass
    elif t and units < 1:      # a half-width card: its name alone
        draw.text(im, t, mm(wmm / 2), mm(6.0), mm(4.0), squeeze=0.86)
    elif t:
        draw.text(im, "SYSM-100", mm(11), mm(6.2), mm(3.0), align="l", squeeze=0.80)
        draw.text(im, t, mm(36), mm(5.8), mm(5.0), align="l", squeeze=0.86)
        if units > 1:      # what the module is, after its number (a one-unit card's name already says it)
            draw.text(im, DESCR[t], mm(36) + draw.width(t, mm(5.0), 0.86) + mm(5), mm(6.2), mm(3.0), align="l")
    if t != "" and not strip:
        draw.line(im, mm(4), mm(10.6), mm(wmm - 4), mm(10.6), mm(0.55))
    for i in items:
        k = i["kind"]
        if k == "line" and i["x0"] < wmm - 1:
            draw.line(im, mm(i["x0"]), mm(i["y0"]), mm(i["x1"]), mm(i["y1"]), mm(0.45))
        elif k == "route":
            draw.route(im, [(mm(x), mm(y)) for x, y in i["pts"]], mm(0.34), i["head"])
        elif k == "frame":
            draw.frame(im, mm(i["x0"]), mm(i["y0"]), mm(i["x1"]), mm(i["y1"]), mm(0.34), mm(1.4))
        elif k == "tag":
            draw.tag(im, i["text"], mm(i["x"]), mm(i["y"]), mm(i["size"]))
        elif k == "text":
            (draw.pill if i["pill"] else draw.text)(im, i["text"], mm(i["x"]), mm(i["y"]), mm(i["size"]))
    for i in items:
        k = i["kind"]
        x, y = i.get("x"), i.get("y")
        lab = i.get("label")
        if k == "jack":
            if not ink:
                draw.jack_socket(im, mm(x), mm(y), mm(2.9), i["big"])
            if lab:
                dx, dy = {"above": (0, -6.2), "below": (0, 6.4), "left": (-7.5, 0), "right": (6.5, 0)}[i["lpos"]]
                n = lab.count("\n")
                draw.text(im, lab, mm(x + dx), mm(y + dy - (n * 1.2 if i["lpos"] == "above" else 0)), mm(2.2))
        elif k == "slider" and i.get("horizontal"):
            if not ink:
                d.rounded_rectangle((mm(i["x0"]), mm(i["y"] - 0.7), mm(i["x1"]), mm(i["y"] + 0.7)), radius=mm(0.7), fill=(14, 14, 15, 255))
            for n in range(11):
                xx = i["x0"] + 3.0 + (i["x1"] - i["x0"] - 6.0) * n / 10
                draw.line(im, mm(xx), mm(i["y"] - 4.1), mm(xx), mm(i["y"] - (2.8 if n % 5 == 0 else 3.3)), mm(0.3))
        elif k == "slider":
            draw.slot(im, mm(x), mm(i["y0"]), mm(i["y1"]), mm(3.0), scale="" if crowded(i, near) else i["scale"], tick_w=mm(1.4), ink_size=mm(1.7), slot=not ink)
            if lab:
                draw.text(im, lab, mm(x), mm(i["y0"] - 3.4 - lab.count("\n") * 1.2), mm(2.2))
        elif k == "knob":
            draw.knob_scale(im, mm(x), mm(y), mm(i["d"] / 2), i["marks"], mm(1.9))
            if lab:
                top = i["marks"] and (len(i["marks"]) % 2 == 1 or len(i["marks"]) > 5)         # a mark at the top: the label goes above it
                draw.text(im, lab, mm(x), mm(y - i["d"] / 2 - (1.9 * 1.75 + 3.3 if top else 3.6) - lab.count("\n") * 1.2), mm(2.2))
        elif k == "switch":
            n = len(i["values"])
            if i.get("ud"):          # the two positions named above and below
                h = 4.6 * n + 2
                draw.text(im, i["labels"][0], mm(x), mm(y - h / 2 - 2.0), mm(1.9))
                draw.text(im, i["labels"][-1], mm(x), mm(y + h / 2 + 2.0), mm(1.9))
            elif i["orient"] == "v":
                h = 4.6 * n + 2
                for p, s in enumerate(i["labels"]):
                    yy = y - h / 2 + 1 + (h - 2) * (p + 0.5) / n
                    draw.text(im, s, mm(x + 4.4), mm(yy), mm(1.9), align="l")
                    ImageDraw.Draw(im).ellipse((mm(x - 4.2) - S * 2, mm(yy) - S * 2, mm(x - 4.2) + S * 2, mm(yy) + S * 2), fill=draw.INK + (255,))
                if i.get("label"):
                    draw.text(im, i["label"], mm(x), mm(y - h / 2 - 3.5 - i["label"].count("\n") * 1.2), mm(2.2))
            else:
                w = 5.2 * n + 3
                for p, s in enumerate(i["labels"]):
                    off = w / 2 + 1.6 + len(s) * 0.75
                    xx = x - off if p == 0 else x + off
                    draw.text(im, s, mm(xx), mm(y), mm(2.0))
                if i.get("label"):
                    draw.text(im, i["label"], mm(x), mm(y - 5.5), mm(2.2))
        elif k == "button":
            if lab:
                draw.text(im, lab, mm(x), mm(y - 6.5), mm(2.2))
        elif k == "led":
            if not ink:
                draw.led(im, mm(x), mm(y), mm(1.4), i["colour"])
    if t == "":   # an empty position: a blank plate
        d.rounded_rectangle((mm(wmm / 2 - 19), mm(1.9), mm(wmm / 2 + 19), mm(7.3)), radius=mm(0.8), fill=(24, 24, 26, 255))
        draw.text(im, "+ ADD A MODULE", mm(wmm / 2), mm(4.6), mm(2.4), colour=(215, 215, 210))
    if ink:
        return im.resize((W * 2, H * 2), Image.LANCZOS)
    return im.resize((W, H), Image.LANCZOS).convert("RGB")

def edged(im):
    """A card's art with its edge picked out: a black seam round the plate (two cards side by side leave a 4 px gap), then a lit
    chamfer on the top and left and a shaded one on the bottom and right."""
    im = im.convert("RGBA")
    o = Image.new("RGBA", im.size, (0, 0, 0, 0))
    d = ImageDraw.Draw(o)
    w, h = im.size
    for n in (2, 3):
        a = 120 if n == 2 else 55
        d.line((n, n, w - 1 - n, n), fill=(255, 255, 255, a))
        d.line((n, n, n, h - 1 - n), fill=(255, 255, 255, a))
        d.line((n, h - 1 - n, w - 1 - n, h - 1 - n), fill=(0, 0, 0, a))
        d.line((w - 1 - n, n, w - 1 - n, h - 1 - n), fill=(0, 0, 0, a))
    d.rectangle((0, 0, w - 1, h - 1), outline=(6, 6, 7, 255), width=2)
    im.alpha_composite(o)
    return im.convert("RGB")

# ---- Blender: the printed layer and the geometry for tools/blender/centum.py (2x the skin's size) ----------------------------
RENDER = os.path.join(ROOT, "build", "skin", "render")

def switch_size(n, orient):
    return (5.0 * PX, (4.6 * n + 2) * PX) if orient == "v" else ((5.2 * n + 3) * PX, 5.0 * PX)

def blender_job(mods):
    d = os.path.join(ROOT, "build", "skin")
    os.makedirs(d, exist_ok=True)
    job = {"px_mm": PX * 2, "panels": [], "cap": [int(9.0 * PX * 2), int(5.6 * PX * 2)],
           "knob_px": int(round(22 * PX * 2 / 0.92)), "knob_angles": [-135 + 270 * f / 63 for f in range(64)],
           "lever": [int(4.0 * PX * 2), int(5.0 * PX * 2)], "button_px": int(7 * PX * 2)}
    for t in [m["type"] for m in mods] + ["blank", "blank1", "blank2"]:   # three wirings for the empty case, so neighbours differ
        empty = t.startswith("blank")
        units, items = (1, []) if empty else CARDS[t]
        w2 = int(units * UNIT * 2)
        ink = panel_art("" if empty else t, items, ink=True, units=units)
        name = "ink_%s.png" % t.lower().replace("-", "").replace(" ", "")
        ink.save(os.path.join(d, name))
        p = {"type": t, "ink": name, "w": w2, "h": CARD_H * 2, "jacks": [], "slots": [], "switches": [], "leds": [], "wells": [],
             "screws": [[x * PX * 2, y * PX * 2] for x, y in ([] if empty else screws(units))]}
        for i in items:
            k = i["kind"]
            if k == "jack":
                p["jacks"].append([i["x"] * PX * 2, i["y"] * PX * 2, 1 if i["big"] else 0])
            elif k == "slider":
                p["slots"].append([i["x"] * PX * 2, i["y0"] * PX * 2, i["y1"] * PX * 2, 3.0 * PX * 2])
            elif k == "switch":
                w, h = switch_size(len(i["values"]), i["orient"])
                p["switches"].append([i["x"] * PX * 2, i["y"] * PX * 2, w * 2, h * 2])
            elif k == "led":
                p["leds"].append([i["x"] * PX * 2, i["y"] * PX * 2] + list(i["colour"]))
            elif k == "button":
                p["wells"].append([i["x"] * PX * 2, i["y"] * PX * 2, 7.8 * PX * 2])
        job["panels"].append(p)
    # the bottom row
    panel_art("STRIP", STRIP, ink=True, units=PAGE_W / UNIT).save(os.path.join(d, "ink_strip.png"))
    p = {"type": "strip", "ink": "ink_strip.png", "w": PAGE_W * 2, "h": STRIP_H * 2, "jacks": [], "slots": [], "switches": [], "leds": [], "wells": [], "screws": []}
    for i in STRIP:
        if i["kind"] == "jack":
            p["jacks"].append([i["x"] * PX * 2, i["y"] * PX * 2, 0])
        elif i["kind"] == "slider":
            p["switches"].append([(i["x0"] + i["x1"]) * PX, i["y"] * PX * 2, (i["x1"] - i["x0"]) * PX * 2, 1.6 * PX * 2])
        elif i["kind"] == "led":
            p["leds"].append([i["x"] * PX * 2, i["y"] * PX * 2] + list(i["colour"]))
    job["panels"].append(p)
    json.dump(job, open(os.path.join(d, "layout.json"), "w"), indent=1)
    print("blender job written:", len(job["panels"]), "panels")

def rendered(name):
    f = os.path.join(RENDER, name)
    return Image.open(f).convert("RGBA") if os.path.exists(f) else None

def unhaze(im, floor=16, feather=5):
    """A part rendered over the shadow catcher: the faint veil the catcher leaves over the whole frame (it showed as a square round
    the knobs) is taken off the alpha, and what is left fades out before the frame's edge."""
    r, g, b, a = im.convert("RGBA").split()
    a = a.point(lambda v: 0 if v <= floor else int((v - floor) * 255 / (255 - floor)))
    w, h = im.size
    ramp = Image.new("L", (w, h), 0)
    d = ImageDraw.Draw(ramp)
    for n in range(feather + 1):
        d.rectangle((n, n, w - 1 - n, h - 1 - n), fill=int(255 * n / feather))
    soft = ImageChops.multiply(a, ramp)
    a = Image.composite(a, soft, a.point(lambda v: 255 if v > 170 else 0))      # (the part itself is left alone)
    return Image.merge("RGBA", (r, g, b, a))

def lamp_strip(colour):
    """A lit lamp over the rendered dark lens: two frames, nothing and lit (the dome, its hot spot and the glow on the panel)."""
    S, ss = CELL_PNG, 4
    glow = Image.new("L", (S * ss, S * ss), 0)
    m = S * ss / 2
    ImageDraw.Draw(glow).ellipse((m - 9 * ss, m - 9 * ss, m + 9 * ss, m + 9 * ss), fill=150)
    glow = glow.filter(ImageFilter.GaussianBlur(6 * ss))
    hot = tuple(min(255, int(c * 1.15) + 25) for c in colour)
    lit = Image.new("RGBA", (S * ss, S * ss), hot + (0,))
    lit.putalpha(glow)
    d = ImageDraw.Draw(lit)
    r = 1.45 * PX * ss
    for n in range(int(r), 0, -1):
        t = 1 - n / r
        d.ellipse((m - n, m - n, m + n, m + n), fill=tuple(min(255, int(c * (0.9 + 0.35 * t) + 150 * t ** 2)) for c in colour) + (255,))
    d.ellipse((m - r * 0.55, m - r * 0.6, m - r * 0.05, m - r * 0.15), fill=(255, 255, 255, 210))
    strip = Image.new("RGBA", (S, S * 2), (0, 0, 0, 0))
    strip.alpha_composite(lit.resize((S, S), Image.LANCZOS), (0, S))
    return strip

# ---- jack film strip (plug with tail per colour and direction, plain, stacked, hover, selected) ------------------------------
def plug(d, cx, cy, dia, colour, ss=4):
    r = dia / 2
    for i in range(int(r * ss), 0, -1):
        t = i / (r * ss)
        k = 0.55 + 0.45 * (1 - t) ** 0.6
        d.ellipse((cx - i, cy - i, cx + i, cy + i), fill=tuple(min(255, int(v * k + 18 * (1 - t))) for v in colour) + (255,))
    d.ellipse((cx - r * ss, cy - r * ss, cx + r * ss, cy + r * ss), outline=(0, 0, 0, 200), width=ss)
    ri = r * 0.45 * ss
    d.ellipse((cx - ri, cy - ri, cx + ri, cy + ri), outline=tuple(int(v * 0.45) for v in colour) + (255,), width=ss)

def tail(d, m, angle, dia, colour, ss=4):
    reach = BOX / 2 - 5
    ux, uy = math.cos(angle), math.sin(angle)
    droop = 4.0 * (1 - max(0.0, -uy) * 0.5)
    c = (m + ux * reach * 0.62 * ss, m + uy * reach * 0.62 * ss)
    e = (m + ux * reach * ss, min(m + (BOX / 2 - 3) * ss, m + (uy * reach + droop) * ss))
    pts = [((1 - t) ** 2 * m + 2 * t * (1 - t) * c[0] + t * t * e[0], (1 - t) ** 2 * m + 2 * t * (1 - t) * c[1] + t * t * e[1])
           for t in (i / 24 for i in range(25))]
    w = dia * 0.30
    for col, k in ((tuple(int(v * 0.45) for v in colour), 1.0), (colour, 0.6), (tuple(min(255, v + 60) for v in colour), 0.18)):
        rr = w * k * ss / 2
        d.line(pts, fill=col + (255,), width=max(1, int(2 * rr)), joint="curve")
        d.ellipse((e[0] - rr, e[1] - rr, e[0] + rr, e[1] + rr), fill=col + (255,))

def plug_render(name):
    im = rendered(name + ".png")
    if im is None:
        return None
    im = unhaze(im.resize((BOX, BOX), Image.LANCZOS), 18, 3)
    fade = Image.new("L", (BOX * 2, BOX * 2), 0)       # the lead fades out towards the frame's edge
    d = ImageDraw.Draw(fade)
    for n in range(BOX - 1, 0, -1):
        d.ellipse((BOX - n, BOX - n, BOX + n, BOX + n), fill=int(255 * min(1.0, max(0.0, (BOX - 1 - n) / 16))))
    im.putalpha(ImageChops.multiply(im.split()[-1], fade.resize((BOX, BOX), Image.LANCZOS)))
    return im

def jack_strip(dia):
    ss = 4
    strip = Image.new("RGBA", (BOX, BOX * NFR), (0, 0, 0, 0))
    def put(index, fn):
        im = Image.new("RGBA", (BOX * ss, BOX * ss), (0, 0, 0, 0))
        fn(ImageDraw.Draw(im), BOX * ss / 2)
        strip.alpha_composite(im.resize((BOX, BOX), Image.LANCZOS), (0, BOX * index))
    def real(name, index):          # the Blender render of this frame, where there is one
        im = plug_render(name)
        if im is not None:
            strip.paste(im, (0, BOX * index))
    for c, col in enumerate(COLOURS):
        for k in range(NDIR):
            put(FR_SINGLE + c * NDIR + k, lambda d, m, a=2 * math.pi * k / NDIR, col=col: (tail(d, m, a, dia, col), plug(d, m, m, dia, col)))
            real("plug%d_%02d" % (c, k), FR_SINGLE + c * NDIR + k)
        put(FR_PLAIN + c, lambda d, m, col=col: plug(d, m, m, dia, col))
        real("plug%d_plain" % c, FR_PLAIN + c)
        def stack(d, m, col=col, with_tail=True):
            if with_tail:
                tail(d, m, math.pi / 2, dia, col)
            plug(d, m + dia * 0.12 * ss, m + dia * 0.12 * ss, dia, (60, 60, 64))
            plug(d, m - dia * 0.05 * ss, m - dia * 0.05 * ss, dia * 0.9, col)
        put(FR_STACK + c, stack)
        put(FR_STACKP + c, lambda d, m, col=col: stack(d, m, col, False))
        real("plug%d_stack" % c, FR_STACK + c)
        real("plug%d_stackp" % c, FR_STACKP + c)
    def ring(colour):
        def fn(d, m):
            r = dia * 0.66 * ss
            d.ellipse((m - r, m - r, m + r, m + r), outline=colour, width=3 * ss)
        return fn
    put(FR_HOVER, ring((255, 220, 40, 255)))
    put(FR_SEL, ring((60, 230, 255, 255)))
    return strip

def dot(dia, colour):
    ss = 4
    im = Image.new("RGBA", (int(dia * ss) + 4, int(dia * ss) + 4), (0, 0, 0, 0))
    d = ImageDraw.Draw(im)
    m = im.width / 2
    for i in range(int(dia * ss / 2), 0, -1):
        t = i / (dia * ss / 2)
        d.ellipse((m - i, m - i, m + i, m + i), fill=tuple(int(v * (0.5 + 0.5 * (1 - t) ** 0.5)) for v in colour) + (255,))
    return im.resize((int(dia) + 1, int(dia) + 1), Image.LANCZOS)

def button_img(text, w, h, on):
    from PIL import ImageFont
    im = Image.new("RGBA", (w, h), (0, 0, 0, 0))
    d = ImageDraw.Draw(im)
    d.rounded_rectangle((1, 1, w - 2, h - 2), 6, fill=(230, 120, 30, 255) if on else (58, 58, 62, 255), outline=(200, 200, 200, 255))
    size = int(h * 0.42)
    while size > 8 and d.textlength(text, font=draw.font(size)) > w - 10:
        size -= 1
    f = draw.font(size)
    tw = d.textlength(text, font=f)
    d.text(((w - tw) / 2, (h - size * 1.2) / 2), text, font=f, fill=(0, 0, 0, 255) if on else (230, 230, 230, 255))
    return im

# ---- TUI.json helpers (as spike/tools/make_spike.py; key order matters) --------------------------------------------------------
def B_(x, y, w, h):
    return "%d %d %d %d" % (round(x), round(y), round(w), round(h))
def entry(name, typ, data, b, ind=None, focus="No"):
    bd = {"version": 2 if ind else 1, "acceptsHWFocus": focus, "showWhenDataModelInvalid": "Show", "whenVisible": "Always",
          "boundsType": "Absolute", "bounds": b}
    if ind:
        bd["additionalInvalidatingHandles"] = ind
    return {"version": 2, "componentData": {"version": 1, "name": name, "type": typ, "data": data},
            "handle remapping": {"version": 1, "map": []}, "bounds": bd}
def bg(colour="0"):
    return {"version": 1, "focussed": {"version": 1, "colour": colour, "image": ""}, "unfocussed": {"version": 1, "colour": colour, "image": ""}}
def component(children, actions=None, background=None):
    return {"version": 2, "actions": actions or [], "backgroundData": background or bg(), "ignoreMousePresses": False,
            "disableCoarseDataWheel": False, "componentsData": children}
def act(on, handler, handle="Data", extra=""):
    return {"version": 1, "onAction": on, "handler": handler, "handleName": handle, "additionalData": extra}
def image(name, file, b, handle=None, frames=None, ind=None):
    data = ({"version": 2, "imageType": "FilmStrip", "colour": "0", "image": file, "numFrames": frames, "handleName": handle} if handle
            else {"version": 2, "imageType": "Regular", "colour": "0", "image": file})
    return entry(name, "Image", data, b, ind)
def xypad(name, hx, hy, puck, b, ind=None):
    return entry(name, "XYPad", {"version": 1, "xPositionHandle": hx, "yPositionHandle": hy, "image": puck}, b, ind)
def button(name, on, off, handle, b, bid=1, n=1, gesture="Instant", ind=None):
    return entry(name, "Button", {"version": 2, "onImage": on, "offImage": off, "buttonId": bid, "numButtonsInGroup": n,
                                  "handleName": handle, "gestureBehaviour": gesture}, b, ind)
def label(handle, b, h=13.0, colour="ffffd84a", ind=None):
    style = {"version": 1, "font": {"version": 1, "name": "Titillium Web", "style": "SemiBold", "height": h}, "colour": colour,
             "justification": "horizontallyLeft verticallyCentred", "case": "Original"}
    return entry("status", "Label", {"version": 1, "textStyle": style, "type": "Value", "handleName": handle}, b, ind)

DEFS = {}
def strip_def(strip, w, h, frames, orient="Vertical"):
    key = "ctl_" + os.path.splitext(strip)[0]
    if key not in DEFS:
        DEFS[key] = component([entry("strip", "Knob", {"version": 3, "knobType": "FilmStrip", "filmStrip": strip, "numFrames": frames,
                                                         "invert": False, "dragOrientation": orient, "handleName": "Data"}, B_(0, 0, w, h))],
                              actions=[act("Mouse Down", "Q-Link"), act("Double Click", "Show Overlay", extra="knob overlay")])
    return key
def control(key_def, handle, b, ind):
    e = entry(handle, key_def, {"version": 1, "handleName": "Data"}, b, ind, focus="Yes")
    e["handle remapping"]["map"] = [{"key": "Data", "value": handle}]
    return e

def save(im, name):
    im.save(os.path.join(OUT, name), optimize=True)
    return name

# ---- the module picker (drawn: MPC's MenuOverlay shows no items for a VST2 parameter, NOTES 2026-09-24) ----------------------------
DESCR = {"110": "VCO - VCF - VCA", "112": "DUAL VCO", "121": "DUAL VCF", "130": "DUAL VCA", "131": "OUTPUT MIXER", "132": "DUAL MIXER, CV SOURCE",
         "140": "DUAL ENVELOPE, LFO", "150": "RING, NOISE, S&H, LFO", "165": "DUAL PORTAMENTO", "172": "PHASER, DELAYS",
         "173": "SIGNAL GATES, MULTIPLES", "174": "PARAMETRIC EQ", "182": "ANALOG SEQUENCER", "MIDI-CV": "MPC MIDI TO CV", "CV EXP": "VOICES 2 - 4"}

def picker_layer(types, P, units):
    opts = ["Empty"] + types
    cols, tw, th, gap = 4, 280, 96, 12
    rows = (len(opts) + cols - 1) // cols
    pw, ph = cols * tw + (cols + 1) * gap, rows * th + (rows + 1) * gap + 56
    px0, py0 = (PAGE_W - pw) // 2, (CARD_H - ph) // 2
    panel = Image.new("RGBA", (pw, ph), (0, 0, 0, 0))
    d = ImageDraw.Draw(panel)
    d.rounded_rectangle((0, 0, pw - 1, ph - 1), 14, fill=(28, 28, 30, 245), outline=(150, 150, 150, 255), width=2)
    f = draw.font(26)
    d.text((gap + 6, 12), "CHOOSE A MODULE", font=f, fill=(235, 235, 230, 255))
    pfile = save(panel, "picker.png")
    def tile(name, on):
        im = Image.new("RGBA", (tw, th), (0, 0, 0, 0))
        dd = ImageDraw.Draw(im)
        dd.rounded_rectangle((1, 1, tw - 2, th - 2), 10, fill=(230, 120, 30, 255) if on else (70, 72, 78, 255), outline=(200, 200, 200, 255), width=2)
        ink = (10, 10, 10, 255) if on else (240, 240, 236, 255)
        big = draw.font(34 if name != "Empty" else 30)
        dd.text((16, 10), name.upper(), font=big, fill=ink)
        dd.text((16, 58), DESCR.get(name, "NOTHING IN THIS SLOT"), font=draw.font(17), fill=ink)
        if name in units:
            u = "HALF UNIT" if units[name] < 1 else "%d UNIT%s" % (units[name], "S" if units[name] > 1 else "")
            dd.text((tw - 16 - dd.textlength(u, font=draw.font(16)), 18), u, font=draw.font(16), fill=ink)
        return im
    files = [(save(tile(o, True), "pick_%d_on.png" % n), save(tile(o, False), "pick_%d_off.png" % n)) for n, o in enumerate(opts)]
    xon = save(button_img("X", 56, 40, True), "pick_x_on.png"); xoff = save(button_img("X", 56, 40, False), "pick_x_off.png")
    out = []
    for k in range(COLS):
        ind = ["IndexedEnabling/%d/%d/%s" % (k + 1, COLS + 1, P["ui_open"])]
        out.append(image("picker %d" % k, pfile, B_(px0, py0, pw, ph), ind=ind))
        for n, (on, off) in enumerate(files):
            x = px0 + gap + (n % cols) * (tw + gap)
            y = py0 + 56 + gap + (n // cols) * (th + gap)
            out.append(button("pick %d %d" % (k, n), on, off, P["v%d_module" % k], B_(x, y, tw, th), n, len(opts) + 1, ind=ind))
        out.append(button("pick close %d" % k, xon, xoff, P["ui_open"], B_(px0 + pw - 70, py0 + 10, 56, 40), 0, COLS + 1, ind=ind))
    return out

# ---- Q-Link banks: a card's sections (its pills), or the whole card if everything fits on the 16 Q-Links ------------------------
GLYPH_NAMES = {"tri": "TRI", "saw": "SAW", "pls": "PULSE", "sin": "SINE", "zz": "TRI", "sq": "SQUARE", "up": "RAMP UP", "dn": "RAMP DN"}

def ctl_x(i):
    return i["x"]

def banks(t, names):
    """[(title, x0, x1 (mm), [control indices, left to right then top down])]"""
    units, items = CARDS[t]
    w = units * UNIT / PX
    by = {i["name"]: i for i in items if i["kind"] in ("slider", "knob", "switch", "button")}
    def order(ids):
        return sorted(ids, key=lambda n: (round(ctl_x(by[names[n]]) / 4), by[names[n]].get("y", by[names[n]].get("y0"))))
    if not names:
        return []
    if t == "182":
        a = [n for n, m in enumerate(names) if m.startswith("CH-1")]
        b = [n for n, m in enumerate(names) if m.startswith("CH-2")]
        c = [n for n in range(len(names)) if n not in a + b]
        edge = 2.85 * UNIT / PX
        return [("CH-1", 0, edge, order(a)), ("CH-2", 0, edge, order(b)), ("CONTROL", edge, w, order(c))]
    if len(names) <= NQ:
        return [(t, 0, w, order(range(len(names))))]
    pills = sorted((i for i in items if i["kind"] == "text" and i.get("span")), key=lambda i: i["span"][0])
    out = []
    for p in pills:
        x0, x1 = p["span"]
        ids = [n for n, m in enumerate(names) if x0 <= ctl_x(by[m]) < x1]
        if ids:
            out.append((p["text"], x0, x1, order(ids)))
    assert sorted(n for o in out for n in o[3]) == list(range(len(names))), (t, "controls outside the sections")
    assert len(out) <= NBANK and all(len(o[3]) <= NQ for o in out), (t, "too many controls for a section")
    return out

BADGE_W, BADGE_H = 4.8, 3.9             # mm (22 x 18 px)

def footprint(i):
    """The room a physical part takes, mm: ("circle", x, y, r) or ("rect", x0, y0, x1, y1)."""
    k = i["kind"]
    if k == "jack": return ("circle", i["x"], i["y"], 4.2 if i["big"] else 3.4)
    if k == "knob": return ("circle", i["x"], i["y"], i["d"] / 2)
    if k == "slider": return ("rect", i["x"] - 4.45, i["y0"] + 0.3, i["x"] + 4.45, i["y1"] - 0.3)
    if k == "switch":
        w, h = (v / PX for v in switch_size(len(i["values"]), i["orient"]))
        return ("rect", i["x"] - w / 2, i["y"] - h / 2, i["x"] + w / 2, i["y"] + h / 2)
    if k == "led": return ("circle", i["x"], i["y"], 1.9)
    if k == "button": return ("circle", i["x"], i["y"], 3.9)
    return None

def candidates(i):
    x = i["x"]
    if i["kind"] == "slider":
        y0, y1 = i["y0"], i["y1"]
        return [(x - 3.4, y1 + 1.8), (x + 3.4, y1 + 1.8), (x, y1 + 2.2), (x - 3.4, y0 - 2.0), (x + 3.4, y0 - 2.0)]
    y = i["y"]
    if i["kind"] == "knob":
        r = i["d"] / 2
        q = 0.74 * (r + 4.0)
        return [(x, y + r + 2.2), (x + q, y + q), (x - q, y + q), (x + r + 3.0, y), (x - r - 3.0, y), (x - q, y - q), (x + q, y - q)]
    if i["kind"] == "button":
        return [(x - 6.5, y), (x + 6.5, y), (x, y + 6.2), (x, y - 6.2)]
    w, h = (v / PX for v in switch_size(len(i["values"]), i["orient"]))
    if i["orient"] == "h":
        return [(x, y + h / 2 + 2.3), (x, y - h / 2 - 2.3)]
    return [(x - w / 2 - 4.8, y), (x - w / 2 - 4.8, y + h / 2 - 2), (x, y + h / 2 + 2.3), (x, y - h / 2 - 2.3), (x + w / 2 + 3.2, y + h / 2 - 1),
            (x - w / 2 - 4.8, y - h / 2 + 2)]

def badge_places(t):
    """{control name: where its Q-Link number goes (mm)}: the first place round the control that is clear of print, parts and the
    other numbers (else the least crowded)."""
    units, items = CARDS[t]
    K = PX * 2
    taken = panel_art(t, items, ink=True, units=units).split()[-1].point(lambda v: 255 if v > 90 else 0)
    d = ImageDraw.Draw(taken)
    for i in items:
        f = footprint(i)
        if f and f[0] == "circle": d.ellipse(((f[1] - f[3]) * K, (f[2] - f[3]) * K, (f[1] + f[3]) * K, (f[2] + f[3]) * K), fill=255)
        elif f: d.rectangle(tuple(v * K for v in f[1:]), fill=255)
    for sx, sy in screws(units):
        d.ellipse(((sx - 2.9) * K, (sy - 2.9) * K, (sx + 2.9) * K, (sy + 2.9) * K), fill=255)
    out, wmm, hmm = {}, units * UNIT / PX, CARD_H / PX
    for i in items:
        if i["kind"] not in ("slider", "knob", "switch", "button"):
            continue
        best = None
        for x, y in candidates(i):
            if not (BADGE_W / 2 < x < wmm - BADGE_W / 2 and 11.0 < y < hmm - BADGE_H / 2):
                continue
            box = [int((x - BADGE_W / 2) * K), int((y - BADGE_H / 2) * K), int((x + BADGE_W / 2) * K), int((y + BADGE_H / 2) * K)]
            n = taken.crop(box).histogram()[255]
            if best is None or n < best[0]:
                best = (n, x, y, box)
            if n == 0:
                break
        out[i["name"]] = (best[1], best[2], best[0])
        d.rectangle(best[3], fill=255)
    return out

def step_labels(i, steps):
    if steps <= 1:
        return ""
    if i["kind"] == "switch":
        out = []
        for v in range(steps):
            s = i["labels"][i["values"].index(v)]
            out.append(GLYPH_NAMES.get(s[1:], s) if s.startswith("@") else s.lstrip("#").replace("\n", " "))
        return "|".join(out)
    if i.get("marks") and len(i["marks"]) == steps:
        return "|".join(GLYPH_NAMES.get(m[1:], m) if m.startswith("@") else m for m in i["marks"])
    first = -(steps // 2) if i["name"] == "TRANSPOSE" else 0
    return "|".join(("+%d" % v if v > 0 and first < 0 else str(v)) for v in range(first, first + steps))

def qlink(i):
    """The Q-Link for the plugin's i-th (badge i + 1). The 4 x 4 grid is numbered from the bottom row up, and its banks with
    RowTopDown are the rows from the top (A = Q-Links 13-16): so badges 1-4 are bank A / the top row, 5-8 bank B, and so on."""
    return 13 - 4 * (i // 4) + i % 4

def qname(n):
    for a, b in (("INTENSITY", "INT"), ("BAND WIDTH", "WIDTH"), ("GATE DELAY", "G.DLY"), ("FREQUENCY", "FREQ"), ("OUTPUT", "OUT"), ("STANDARD", "STD")):
        if len(n) > 15:
            n = n.replace(a, b)
    return n[:15]

def badge_img(n, colour):
    im = Image.new("RGBA", (22 * 4, 18 * 4), (0, 0, 0, 0))
    d = ImageDraw.Draw(im)
    d.rounded_rectangle((2, 2, 22 * 4 - 3, 18 * 4 - 3), 18, fill=colour + (255,), outline=(10, 10, 10, 255), width=5)
    f = draw.font(52)
    s = str(n)
    d.text(((22 * 4 - d.textlength(s, font=f)) / 2, 6), s, font=f, fill=(10, 10, 10, 255))
    return im.resize((22, 18), Image.LANCZOS)

# ---- the SETTINGS tab: the settings on the left, the presets on the right, the naming keyboard over both ------------------------
SET_ROWS = (("CABLES", "Every cable in full, over the controls (off: use them)"),
            ("MAP", "The panels dimmed behind the cables"),
            ("PATCHING", "Drag a plug jack to jack, tap two jacks, or both"),
            ("CLEAR", "Pull every cable out"))
PR_X, PR_W, PR_Y, PR_H = 660, 590, 96, 46

def keyboard_keys():
    """[(key number, caption, x, y, w, h)]"""
    n, kw, kh, gap, y0 = len(KB_CHARS), 100, 84, 10, 150
    rows = (("1234567890", ("DEL", n + 1)), ("QWERTYUIOP", None), ("ASDFGHJKL", None), ("ZXCVBNM", ("SPACE", n)))
    out = []
    for r, (chars, extra) in enumerate(rows):
        y = y0 + r * (kh + gap)
        x = (PAGE_W - 11 * (kw + gap) + gap) // 2 + r * 24
        for c in chars:
            out.append((KB_CHARS.index(c), c, x, y, kw, kh))
            x += kw + gap
        if extra:
            out.append((extra[1], extra[0], x, y, min(PAGE_W - 40 - x, 330), kh))
    y = y0 + 4 * (kh + gap)
    out += [(n + 2, "SHIFT", 40, y, 220, kh), (n + 3, "CANCEL", 480, y, 320, kh), (n + 4, "SAVE", PAGE_W - 360, y, 320, kh)]
    return out

def settings_tab(P, btn):
    back = Image.new("RGBA", (PAGE_W, PAGE_H), (24, 25, 28, 255))
    d = ImageDraw.Draw(back)
    d.text((30, 22), "SETTINGS", font=draw.font(32), fill=(236, 236, 230, 255))
    d.text((PR_X, 22), "PRESETS", font=draw.font(32), fill=(236, 236, 230, 255))
    d.line((628, 24, 628, PAGE_H - 24), fill=(80, 82, 90, 255), width=2)
    for n, (name, what) in enumerate(SET_ROWS):
        y = 80 + n * 128
        d.line((30, y - 8, 600, y - 8), fill=(80, 82, 90, 255))
        d.text((30, y), name, font=draw.font(25), fill=(236, 236, 230, 255))
        d.text((30, y + 32), what, font=draw.font(17), fill=(170, 172, 180, 255))
    for r in range(PR_ROWS):
        y = PR_Y + r * PR_H
        d.rounded_rectangle((PR_X, y, PR_X + PR_W, y + PR_H - 4), 6, fill=(38, 40, 46, 255), outline=(72, 74, 82, 255))
    # the two states: settings usable, or the keyboard over everything
    hide = ["IndexedEnabling/0/2/" + P["kb_open"]]
    show = ["IndexedEnabling/1/2/" + P["kb_open"]]
    out = [image("settings", save(back.convert("RGB"), "settings.png"), B_(0, 0, PAGE_W, PAGE_H))]
    for text, key, bid, n, row, x, w in (("CABLES", "cables", 1, 1, 0, 30, 220), ("MAP", "map", 1, 1, 1, 30, 220), ("BOTH", "patching", 0, 3, 2, 30, 150),
                                         ("DRAG", "patching", 1, 3, 2, 192, 150), ("TAP", "patching", 2, 3, 2, 354, 150), ("CLEAR", "clear", 1, 1, 3, 30, 220)):
        on, off = btn(text, w, 52)
        hold = key == "clear"
        out.append(button("set %s %d" % (key, bid), on, off, ("ResetOnGestureEnd/" + P[key]) if hold else P[key], B_(x, 140 + row * 128, w, 52),
                          bid, n, "Hold" if hold else "Instant", ind=hide))
    out.append(label(P["pr_info"], B_(PR_X, 62, PR_W, 26), 17.0, ind=hide))
    clear = save(Image.new("RGBA", (PR_W, PR_H - 4), (255, 255, 255, 3)), "pr_row_off.png")
    lit = save(Image.new("RGBA", (PR_W, PR_H - 4), (240, 140, 30, 90)), "pr_row_on.png")
    for r in range(PR_ROWS):
        y = PR_Y + r * PR_H
        out.append(label(P["pr_row%d" % r], B_(PR_X + 16, y + 4, PR_W - 32, PR_H - 12), 20.0, "ffecece6", ind=hide))
        out.append(button("pr row %d" % r, lit, clear, P["pr_sel"], B_(PR_X, y, PR_W, PR_H - 4), r + 1, PR_ROWS + 1, ind=hide))
    y = PR_Y + PR_ROWS * PR_H + 8
    for text, key, x, yy, w in (("< PAGE", "pr_prev", PR_X, y, 140), ("PAGE >", "pr_next", PR_X + 150, y, 140),
                                ("LOAD", "pr_load", PR_X, y + 62, 190), ("SAVE", "pr_save", PR_X + 200, y + 62, 190), ("DELETE", "pr_del", PR_X + 400, y + 62, 190)):
        on, off = btn(text, w, 52)
        out.append(button(key, on, off, "ResetOnGestureEnd/" + P[key], B_(x, yy, w, 52), 1, 1, "Hold", ind=hide))
    out.append(label(P["status"], B_(30, 598, 570, 24), ind=hide))
    # the keyboard
    kb = Image.new("RGBA", (PAGE_W, PAGE_H), (20, 21, 24, 255))
    dk = ImageDraw.Draw(kb)
    dk.text((40, 20), "NAME THE PRESET", font=draw.font(30), fill=(236, 236, 230, 255))
    dk.rounded_rectangle((40, 68, PAGE_W - 40, 130), 8, fill=(10, 11, 13, 255), outline=(150, 150, 150, 255), width=2)
    out.append(image("keyboard", save(kb.convert("RGB"), "keyboard.png"), B_(0, 0, PAGE_W, PAGE_H), ind=show))
    out.append(label(P["kb_name"], B_(60, 78, PAGE_W - 120, 44), 30.0, ind=show))
    for k, cap, x, yy, w, h in keyboard_keys():
        on, off = btn(cap if len(cap) > 1 else " %s " % cap, w, h)
        out.append(button("key %d" % k, on, off, "ResetOnGestureEnd/" + P["kb_k%02d" % k], B_(x, yy, w, h), 1, 1, "Hold", ind=show))
    return out

# ---- build ----------------------------------------------------------------------------------------------------------------------
def main():
    mods = read_modules(os.path.join(ROOT, "build", "modules.txt"))
    strip_mod = mods.pop()
    assert strip_mod["type"] == "STRIP"
    if len(sys.argv) > 1 and sys.argv[1] == "blender":
        blender_job(mods)
        return
    types = [m["type"] for m in mods]
    os.makedirs(OUT, exist_ok=True)
    for f in os.listdir(OUT):
        os.remove(os.path.join(OUT, f))
    params = full_params(types)
    pid = {p[0]: n for n, p in enumerate(params)}
    P = {k: "Parameter %d" % v for k, v in pid.items()}
    print(len(params), "parameters")

    # art
    arts = {}
    def art(t, units, flat):
        r = rendered("bg_%s.png" % t.lower().replace("-", "").replace(" ", ""))   # the Blender render (tools/blender/centum.py), else flat art
        return r.resize((int(units * UNIT), CARD_H), Image.LANCZOS).convert("RGB") if r is not None else flat()
    for m in mods:
        t = m["type"]
        arts[t] = save(edged(art(t, CARDS[t][0], lambda t=t: panel_art(t, CARDS[t][1], units=CARDS[t][0]))), "card_%s.png" % t.lower().replace("-", "").replace(" ", ""))
    blanks = [save(art(n, 1, lambda: panel_art("", [], units=1)), "card_%s.png" % n) for n in ("blank", "blank1", "blank2")]
    r = rendered("bg_strip.png")
    strip_art = save(r.resize((PAGE_W, STRIP_H), Image.LANCZOS).convert("RGB") if r is not None else panel_art("STRIP", STRIP, units=PAGE_W / UNIT), "strip.png")
    print("panels:", "rendered" if rendered("bg_110.png") is not None else "flat")
    jstrip = save(jack_strip(6.6 * PX), "jack.png")

    strips = {}
    def slider_strip(track_px):
        key = ("s", track_px)
        if key not in strips:
            r = rendered("cap.png")
            if r is not None:   # rendered at 2x with a margin for its shadow
                cap = unhaze(r.resize((r.width // 2, r.height // 2), Image.LANCZOS))
                cw, ch = cap.size
            else:
                cw, ch = int(5.6 * PX), int(4.0 * PX)
                cap = draw.slider_cap(cw, ch)
            fh = track_px + ch
            im = Image.new("RGBA", (cw, fh * 64), (0, 0, 0, 0))
            for f in range(64):
                im.alpha_composite(cap, (0, f * fh + int(track_px * (1 - f / 63))))
            strips[key] = (save(im, "slider_%d.png" % track_px), cw, fh, 64)
        return strips[key]
    def knob_strip(dmm, span=270):
        key = ("k", dmm, span)
        if key not in strips:
            dpx = int(round(dmm * PX * 0.92))
            frames = [rendered("knob_%02d.png" % f) for f in range(64)]
            if all(fr is not None for fr in frames):   # rendered for a 20 mm knob at 2x: scale to this one
                dpx = int(round(frames[0].width / 2 * dmm / 22.0))   # (the frame includes a margin for the shadow: same scale)
                frames = [unhaze(fr.resize((dpx, dpx), Image.LANCZOS)) for fr in frames]
                frames = [frames[int(round((135 - span / 2 + span * f / 63) / 270 * 63))] for f in range(64)]
            else:
                frames = [draw.knob_frame(dpx, -span / 2 + span * f / 63) for f in range(64)]
            im = Image.new("RGBA", (dpx, dpx * 64), (0, 0, 0, 0))
            for f in range(64):
                im.alpha_composite(frames[f], (0, f * dpx))
            strips[key] = (save(im, "knob_%d_%d.png" % (dpx, span)), dpx, dpx, 64)
        return strips[key]
    def switch_strip(values, orient):
        n = len(values)
        key = ("w", tuple(values), orient)
        if key not in strips:
            w, h = (int(v) for v in switch_size(n, orient))
            im = Image.new("RGBA", (w, h * n), (0, 0, 0, 0))
            lev = rendered("lever.png")
            if lev is not None:
                lev = unhaze(lev.resize((lev.width // 2, lev.height // 2), Image.LANCZOS))
                if orient == "h":
                    lev = lev.rotate(90, expand=True)
            for f in range(n):              # frame f = engine value f: the lever at the position that value sits at
                pos = values.index(f)
                if lev is None:
                    im.alpha_composite(draw.switch_frame(w, h, pos, n, orient), (0, f * h))
                    continue
                fr = Image.new("RGBA", (w, h), (0, 0, 0, 0))
                if orient == "v":
                    cy = (h - h / max(2, n) * 1.15) * pos / max(1, n - 1) + h / max(2, n) * 0.575
                    fr.alpha_composite(lev, (int(w / 2 - lev.width / 2), int(cy - lev.height / 2)))
                else:
                    cx = (w - w / max(2, n) * 1.15) * pos / max(1, n - 1) + w / max(2, n) * 0.575
                    fr.alpha_composite(lev, (int(cx - lev.width / 2), int(h / 2 - lev.height / 2)))
                im.alpha_composite(fr, (0, f * h))
            strips[key] = (save(im, "switch_%s_%s.png" % (orient, "".join(map(str, values)))), w, h, n)
        return strips[key]
    btn_imgs = {}
    def momentary(colour):
        key = tuple(colour)
        if key not in btn_imgs:
            dpx = int(7 * PX)
            on, off = rendered("button_on.png"), rendered("button_off.png")
            if on is not None and off is not None:
                dpx = on.width // 2
                on, off = unhaze(on.resize((dpx, dpx), Image.LANCZOS)), unhaze(off.resize((dpx, dpx), Image.LANCZOS))
            else:
                on, off = draw.button_frame(dpx, colour, True), draw.button_frame(dpx, colour, False)
            btn_imgs[key] = (save(on, "btn_%02x%02x%02x_on.png" % key), save(off, "btn_%02x%02x%02x_off.png" % key), dpx)
        return btn_imgs[key]

    # widgets
    menu_ind = lambda k, t: ["IndexedEnabling/%d/%d/%s" % (t, len(types) + 2, P["v%d_module" % k])]
    clear_img = save(Image.new("RGBA", (8, 8), (255, 255, 255, 3)), "clear.png")
    art_layer, jack_layer, ctl_layer, plates, focus_layer, lamp_layer = [], [], [], [], [], []
    lamps = {}
    def lamp(colour):
        key = tuple(colour)
        if key not in lamps:
            lamps[key] = save(lamp_strip(colour), "lamp_%02x%02x%02x.png" % key)
        return lamps[key]
    layout, places = {}, {}
    for k in range(COLS):
        x0 = k * COLW
        art_layer.append(image("blank %d" % k, blanks[(0, 1, 2, 1)[(k // 2) % 4]], B_(x0, 0, UNIT, CARD_H), ind=menu_ind(k, 0)))
        for ti, m in enumerate(mods):
            t = m["type"]
            units = CARDS[t][0]
            ind = menu_ind(k, ti + 1)
            art_layer.append(image("card %d %s" % (k, t), arts[t], B_(x0, 0, units * UNIT, CARD_H), ind=ind))
            items = {i["name"]: i for i in CARDS[t][1] if i["kind"] == "jack"}       # a jack and a control may share a name (132)
            knobs = {i["name"]: i for i in CARDS[t][1] if i["kind"] in ("slider", "knob", "switch", "button")}
            jl = []
            for jn, (name, out) in enumerate(m["jacks"]):
                i = items[name]
                px, py = i["x"] * PX, i["y"] * PX
                jl.append((round(px, 1), round(py, 1)))
                if x0 + px - HIT_R < PAGE_W:         # (past the right edge a card is cut off: no widgets there)
                    jack_layer.append(image("jack %d %s %d" % (k, t, jn), jstrip, B_(x0 + px - BOX / 2, py - BOX / 2, BOX, BOX),
                                            P["v%d_j%02d" % (k, jn + 1)], NFR, ind=ind))
            leds = {i["name"]: i for i in CARDS[t][1] if i["kind"] == "led"}
            for ln, name in enumerate(m["lamps"]):
                i = leds[name]
                if x0 + i["x"] * PX < PAGE_W:
                    lamp_layer.append(image("lamp %d %s %d" % (k, t, ln), lamp(i["colour"]),
                                            B_(x0 + i["x"] * PX - CELL_PNG / 2, i["y"] * PX - CELL_PNG / 2, CELL_PNG, CELL_PNG),
                                            P["v%d_l%d" % (k, ln + 1)], 2, ind=ind))
            cl = []
            for cn, (name, steps, default) in enumerate(m["controls"]):
                i = knobs[name]
                h = P["v%d_c%02d" % (k, cn + 1)]
                if name not in places.get(t, {}):
                    places[t] = badge_places(t)
                cl.append((i["kind"], steps, places[t][name][:2], step_labels(i, steps), qname(name)))
                if x0 + i["x"] * PX >= PAGE_W:
                    continue
                if i["kind"] == "slider":
                    tp = int(round((i["y1"] - i["y0"] - 6.0) * PX))      # the cap runs from the "0" tick to the "10" tick
                    f, w, fh, n = slider_strip(tp)
                    ctl_layer.append(control(strip_def(f, w, fh, n), h, B_(x0 + i["x"] * PX - w / 2, (i["y0"] + 3.0) * PX - (fh - tp) / 2, w, fh), ind))
                elif i["kind"] == "knob":
                    f, w, fh, n = knob_strip(i["d"], 120 if i["marks"] and len(i["marks"]) == 5 else 270)
                    ctl_layer.append(control(strip_def(f, w, fh, n), h, B_(x0 + i["x"] * PX - w / 2, i["y"] * PX - fh / 2, w, fh), ind))
                elif i["kind"] == "switch":
                    f, w, fh, n = switch_strip(i["values"], i["orient"])
                    o = "Vertical" if i["orient"] == "v" else "Horizontal"
                    ctl_layer.append(control(strip_def(f, w, fh, n, o), h, B_(x0 + i["x"] * PX - w / 2, i["y"] * PX - fh / 2, w, fh), ind))
                elif i["kind"] == "button":
                    on, off, dpx = momentary(i["colour"])
                    ctl_layer.append(button("btn %d %s %d" % (k, t, cn), on, off, "ResetOnGestureEnd/" + h,
                                            B_(x0 + i["x"] * PX - dpx / 2, i["y"] * PX - dpx / 2, dpx, dpx), 1, 1, "Hold", ind=ind))
            bk = banks(t, [c[0] for c in m["controls"]])
            for b, (title, bx0, bx1, ids) in enumerate(bk):          # tap a section's heading: the Q-Links take it
                xa, xb = x0 + bx0 * PX, x0 + bx1 * PX
                if len([o for o in bk if o[1] == bx0]) > 1:          # banks sharing a heading (the 182's two channels): a row each
                    ya, yb = (46, 70) if title == "CH-1" else (70, 94)
                else:
                    ya, yb = 46, 94
                if xa < PAGE_W:
                    focus_layer.append(button("focus %d %s %d" % (k, t, b), clear_img, clear_img, P["focus_req"],
                                              B_(xa + 6, ya, min(xb, PAGE_W) - xa - 12, yb - ya), k * NBANK + b + 1, COLS * NBANK + 1, ind=ind))
            layout[t] = {"jacks": jl, "controls": cl, "halves": halves(t), "banks": bk}
        # the number plate: a clear button that opens the module picker for this column
        plates.append(button("plate %d" % k, clear_img, clear_img, P["ui_open"], B_(x0 + 4, 1, COLW - 8, 9.5 * PX), k + 1, COLS + 1))

    # Q-Link badges and the corners of the section they are on: XYPad pucks the plugin places (under the touch pad)
    badge_layer = []
    for i in range(NQ):
        col = ((255, 196, 40), (120, 220, 90), (90, 200, 255), (255, 140, 200))[i // 4]
        badge_layer.append(xypad("badge %d" % i, P["bg%02dx" % i], P["bg%02dy" % i], save(badge_img(i + 1, col), "badge_%d.png" % (i + 1)),
                                 B_(0, 0, PAGE_W, PAGE_H), ind=["IndexedEnabling/1/2/" + P["bv%02d" % i]]))
    for n in range(4):
        c = Image.new("RGBA", (26, 26), (0, 0, 0, 0))
        dc = ImageDraw.Draw(c)
        xx, yy = (2, 2) if n == 0 else (23, 2) if n == 1 else (2, 23) if n == 2 else (23, 23)
        dc.line((xx, 13, xx, yy, 13, yy), fill=(255, 160, 30, 255), width=4)
        badge_layer.append(xypad("corner %d" % n, P["cn%dx" % n], P["cn%dy" % n], save(c, "corner_%d.png" % n), B_(0, 0, PAGE_W, PAGE_H),
                                 ind=["IndexedEnabling/1/2/" + P["cnv"]]))

    # the bottom row: art, jacks (under the touch pad), then its fader, buttons and rack bar (always on top)
    bottom_art = [image("bottom row", strip_art, B_(0, STRIP_Y, PAGE_W, STRIP_H))]
    sitems = {i["name"]: i for i in STRIP if "name" in i}
    strip_layout = []
    for jn, (name, out) in enumerate(strip_mod["jacks"]):
        i = sitems[name]
        px, py = i["x"] * PX, i["y"] * PX
        strip_layout.append((round(px, 1), round(py, 1)))
        jack_layer.append(image("strip jack %d" % jn, jstrip, B_(px - BOX / 2, STRIP_Y + py - BOX / 2, BOX, BOX), P["x_j%02d" % (jn + 1)], NFR))
    bottom = []
    lv = sitems["LEVEL"]
    r = rendered("cap.png")
    cap = unhaze(r.resize((r.width // 2, r.height // 2), Image.LANCZOS)) if r is not None else draw.slider_cap(int(9 * PX), int(5.6 * PX))
    cap = cap.rotate(90, expand=True)
    track = int(round((lv["x1"] - lv["x0"] - 6.0) * PX))
    fw, fh = track + cap.width, cap.height
    hs = Image.new("RGBA", (fw, fh * 64), (0, 0, 0, 0))
    for f in range(64):
        hs.alpha_composite(cap, (int(track * f / 63), f * fh))
    save(hs, "fader_out.png")
    bottom.append(control(strip_def("fader_out.png", fw, fh, 64, "Horizontal"), P["out_level"],
                          B_((lv["x0"] + 3.0) * PX - cap.width / 2, STRIP_Y + lv["y"] * PX - fh / 2, fw, fh), []))
    led = sitems["LIMIT LED"]
    lit = Image.new("RGBA", (CELL_PNG, 16), (0, 0, 0, 0))
    draw.led(lit, CELL_PNG / 2, 8, 6.0, (255, 40, 30), on=True)
    bottom.append(image("limit", save(lit, "limit.png"), B_(led["x"] * PX - CELL_PNG / 2, STRIP_Y + led["y"] * PX - 8, CELL_PNG, 16),
                        ind=["IndexedEnabling/1/2/" + P["limit"]]))
    # the rack bar: a cell per slot (frame = 2 * module + on screen); tap one to bring it to the left edge
    cells = Image.new("RGBA", (CELL_PNG, BAR_H * (len(types) + 1) * 2), (0, 0, 0, 0))
    short = {"MIDI-CV": "MIDI", "CV EXP": "EXP"}
    for ti, name in enumerate([""] + types):
        for on in (0, 1):
            c = Image.new("RGBA", (CELL_PNG * 4, BAR_H * 4), (0, 0, 0, 0))
            dc = ImageDraw.Draw(c)
            xa = (CELL_PNG - BAR_W) / 2 * 4
            fill = ((112, 114, 124) if name else (82, 84, 94)) if on else ((72, 74, 82) if name else (50, 52, 60))
            dc.rectangle((xa + 3, 8, xa + BAR_W * 4 - 4, BAR_H * 4 - 9), fill=fill + (255,))
            if on:
                for yy in (0, BAR_H * 4 - 6):
                    dc.rectangle((xa, yy, xa + BAR_W * 4 - 1, yy + 5), fill=(240, 150, 40, 255))
            if name:
                label_ = short.get(name, name)
                v = Image.new("RGBA", (BAR_H * 4, BAR_W * 4), (0, 0, 0, 0))   # written bottom to top
                draw.text(v, label_, v.width / 2, v.height / 2, 38)
                c.alpha_composite(v.rotate(90, expand=True), (int(xa), 0))
            cells.paste(c.resize((CELL_PNG, BAR_H), Image.LANCZOS), (0, BAR_H * (ti * 2 + on)))
    save(cells, "cells.png")
    for sl in range(SLOTS):
        x = BAR_X + sl * BAR_W
        bottom.append(image("cell %d" % sl, "cells.png", B_(x - (CELL_PNG - BAR_W) / 2, BAR_Y, CELL_PNG, BAR_H), P["w%02d" % sl], (len(types) + 1) * 2))
    for sl in range(SLOTS):
        bottom.append(button("jump %d" % sl, clear_img, clear_img, P["scroll"], B_(BAR_X + sl * BAR_W, BAR_Y, BAR_W, BAR_H), sl, SLOTS))
    bon, boff = {}, {}
    def btn(text, w, h):
        kk = "%s_%dx%d" % (text.strip().lower().replace(" ", "_").replace("<", "prev").replace(">", "next"), w, h)
        if kk not in bon:
            bon[kk] = save(button_img(text, w, h, True), "hb_%s_on.png" % kk)
            boff[kk] = save(button_img(text, w, h, False), "hb_%s_off.png" % kk)
        return bon[kk], boff[kk]
    for text, key, x in (("<", "prev", BAR_X - 50), (">", "next", BAR_X + SLOTS * BAR_W + 6)):
        on, off = btn(text, 44, 56)
        bottom.append(button(key, on, off, "ResetOnGestureEnd/" + P[key], B_(x, STRIP_Y + 5, 44, 56), 1, 1, "Hold"))
    on, off = btn("CABLES", 72, 50)
    bottom.append(button("cables", on, off, P["cables"], B_(1192, STRIP_Y + 8, 72, 50), 1, 1))
    bottom.append(label(P["status"], B_(BAR_X, STRIP_Y + 43, SLOTS * BAR_W, 21)))

    settings = settings_tab(P, btn)

    # cables
    cable_layer = []
    beads = [save(dot(13, col), "bead_%d.png" % c) for c, col in enumerate(COLOURS)]
    cable_layer.append(image("dim", save(Image.new("RGBA", (PAGE_W, CARD_H), (0, 0, 0, 165)), "dim.png"), B_(0, 0, PAGE_W, CARD_H),
                             ind=["IndexedEnabling/1/2/" + P["map"]]))
    for c in range(NC):
        for i in range(POOL):
            cable_layer.append(xypad("chain %d %d" % (c, i), P["p%d_%03dx" % (c, i)], P["p%d_%03dy" % (c, i)], beads[c], B_(0, 0, PAGE_W, PAGE_H),
                                     ind=["IndexedEnabling/1/2/" + P["pv%d" % c]]))
    held_layer = []
    for c in range(NC):
        for i in range(HELD):
            held_layer.append(xypad("held %d %d" % (c, i), P["h%d_%02dx" % (c, i)], P["h%d_%02dy" % (c, i)], beads[c], B_(0, 0, PAGE_W, PAGE_H),
                                    ind=["IndexedEnabling/1/2/" + P["hv%d" % c]]))
    for c, col in enumerate(COLOURS):
        big = Image.new("RGBA", (36 * 4, 36 * 4), (0, 0, 0, 0))
        plug(ImageDraw.Draw(big), 72, 72, 30, col)
        held_layer.append(xypad("drag plug %d" % c, P["drag_x"], P["drag_y"], save(big.resize((40, 40), Image.LANCZOS), "drag_%d.png" % c),
                                B_(0, 0, PAGE_W, PAGE_H), ind=["IndexedEnabling/%d/5/%s" % (c + 1, P["drag_col"])]))
    for side, xx in (("l", 0), ("r", PAGE_W - CELL_PNG)):   # the sides that turn the case, shown while a plug is held
        ez = Image.new("RGBA", (CELL_PNG, CARD_H), (0, 0, 0, 0))
        ex = 0 if side == "l" else CELL_PNG - 30
        ImageDraw.Draw(ez).rectangle((ex, 0, ex + 29, CARD_H), fill=(255, 210, 60, 60))
        de = ImageDraw.Draw(ez)
        for yy in (CARD_H * 0.35, CARD_H * 0.5, CARD_H * 0.65):
            kx = 8 if side == "l" else -8
            de.polygon([(ex + 15 + kx, yy - 12), (ex + 15 - kx, yy), (ex + 15 + kx, yy + 12)], fill=(255, 220, 80, 210))
        f = save(ez, "edge_%s.png" % side)
        for c in range(NC):
            held_layer.append(image("edge %s %d" % (side, c), f, B_(xx, 0, CELL_PNG, CARD_H), ind=["IndexedEnabling/%d/5/%s" % (c + 1, P["drag_col"])]))
    save(Image.new("RGBA", (6, 6), (255, 255, 255, 3)), "touch_puck.png")
    touch = [xypad("touch", "ResetOnGestureEnd/" + P["tcx"], "ResetOnGestureEnd/" + P["tcy"], "touch_puck.png", B_(0, 0, PAGE_W, PAGE_H))]

    picker = picker_layer(types, P, {t: CARDS[t][0] for t in types})
    # full cables go over the controls (with their own touch pad above them); otherwise the controls sit on top of the touch pad
    touch_top = [xypad("touch top", "ResetOnGestureEnd/" + P["tcx"], "ResetOnGestureEnd/" + P["tcy"], "touch_puck.png", B_(0, 0, PAGE_W, PAGE_H),
                       ind=["IndexedEnabling/1/2/%s" % P["pview"]])]
    kids = art_layer + bottom_art + lamp_layer + badge_layer + jack_layer + touch + ctl_layer + cable_layer + held_layer + touch_top + plates + focus_layer + bottom + picker
    replacements = [{"key": P[p[0]], "value": p[2]} for p in params if p[1] == "choice"]
    replacements += [{"key": P[p[0]], "value": ["Off", "On"]} for p in params if p[1] == "bool"]
    DEFS["knob overlay"] = component([entry("overlay", "KnobOverlay", "__KNOB__", "0 0 1280 800", focus="Yes")])
    tabs = [{"version": 1, "tabName": n, "fnKeyIndex": i, "fnKeySubIndex": 0,
             "componentDefinition": component(w, background=bg("ff141414")), "qlinkBoundsData": []} for i, (n, w) in enumerate((("RACK", kids), ("SETTINGS", settings)))]
    tui = {"pageData": {"version": 1, "componentDefinitions": {"version": 2, "importFiles": [],
                                                                 "localComponentDefinitions": [{"key": kk, "value": v} for kk, v in DEFS.items()]},
                        "replacementStrings": replacements, "info": {"version": 1, "type": "CompleteDescription"}, "tabs": tabs}}
    txt = json.dumps(tui, indent=1)
    focus_lost = '"actions": [{"version": 1, "onAction": "Focus Lost", "handler": "Focus Lost", "handleName": "Focus Lost", "additionalData": ""}]'
    txt = txt.replace('"__KNOB__"', '{"version": 2, "version": 1, %s, "overlayType": "Knob With Header", "scaleType": "Linear", '
                      '"polarityType": "Unipolar", "showMinusSign": true, "handleName": "Data"}' % focus_lost)
    txt = txt.replace('"__MENU__"', '{"version": 1, "version": 1, %s, "withNumbers": false, "handleName": "Data"}' % focus_lost)
    open(os.path.join(OUT, "TUI.json"), "w").write(txt)
    # Q-Links: the sixteen on both tabs; the plugin points them at the section in focus
    qmap = [{"Tab": n + 1, "SubTab": 1, "Bank Direction": "RowTopDown",
             "Q-Links": {"Q-Link %d" % qlink(i): pid["q%02d" % (i + 1)] for i in range(NQ)}} for n in range(len(tabs))]
    json.dump({"version": 4, "info": {"version": 1, "type": "CompleteDescription"}, "Screen Mode Q-Links": {"version": 4, "map": qmap},
               "Program Mode Q-Links": {"Q-Link %d" % (i + 1): -1 for i in range(16)}}, open(os.path.join(OUT, "Q-Links.json"), "w"), indent=1)

    # src/params.h and src/layout.h
    h = ["// generated by tools/make_skin.py: the parameter table (order = the plugin's parameter indices)", "#pragma once", "namespace prm {",
         "enum Kind { kInt, kChoice, kBool, kFloat, kFrame, kPuck };", "struct Def { const char *id; Kind kind; int count; };",
         "constexpr int kNum = %d;" % len(params), "constexpr Def kDefs[kNum] = {"]
    kinds = {"int": "kInt", "choice": "kChoice", "bool": "kBool", "float": "kFloat", "frame": "kFrame", "puck": "kPuck"}
    for i, kind, extra in params:
        cnt = len(extra) if kind == "choice" else (extra if kind == "frame" else (extra[1] + 1 if kind == "int" else 0))
        h.append('  {"%s", %s, %d},' % (i, kinds[kind], cnt))
    h.append("};")
    for name in ("status", "patching", "cables", "map", "scroll", "prev", "next", "tcx", "tcy", "drag_x", "drag_y", "drag_col", "clear", "quality",
                 "pv0", "hv0", "out_level", "limit", "focus_req", "bv00", "cnv", "bg00x", "cn0x", "q01", "w00", "s00_module", "v0_module", "x_j01",
                 "p0_000x", "h0_00x", "ui_open", "pview", "kb_open", "kb_name", "pr_sel", "pr_info", "pr_row0", "pr_prev", "kb_k00"):
        h.append("constexpr int k_%s = %d;" % (name, pid[name]))
    h += ["constexpr int kSlotStride = %d, kViewStride = %d;" % (pid["s01_module"] - pid["s00_module"], pid["v1_module"] - pid["v0_module"]),
          "constexpr int kViewJackOffset = %d, kViewLampOffset = %d, kViewLamps = %d;" % (pid["v0_j01"] - pid["v0_module"], pid["v0_l1"] - pid["v0_module"], NLAMP), "} // namespace prm", ""]
    open(os.path.join(ROOT, "src", "params.h"), "w").write("\n".join(h))
    L = ["// generated by tools/make_skin.py: each card's width, where its jacks are (px from its top left), what its controls are and its",
         "// Q-Link banks. The last entry is the bottom row (jacks from its own top left).", "#pragma once", "namespace lay {",
         "constexpr int kSlots = %d, kCols = %d, kControls = %d, kJacks = %d, kTypes = %d, kStrip = %d, kCovered = %d, kBanks = %d, kQ = %d;"
         % (SLOTS, COLS, NCTL, NJACK, len(types), len(types), len(types) + 1, NBANK, NQ),
         "constexpr float kColW = %d.f, kCardH = %d.f, kStripY = %d.f, kPageW = %d.f, kPageH = %d.f, kHitR = %.1ff;" % (COLW, CARD_H, STRIP_Y, PAGE_W, PAGE_H, HIT_R),
         "constexpr int kColours = %d, kDirs = %d, kPool = %d, kHeld = %d, kStripJacks = %d;" % (NC, NDIR, POOL, HELD, len(strip_layout)),
         "constexpr int kFrSingle = %d, kFrPlain = %d, kFrStack = %d, kFrStackPlain = %d, kFrHover = %d, kFrSel = %d, kFrames = %d;"
         % (FR_SINGLE, FR_PLAIN, FR_STACK, FR_STACKP, FR_HOVER, FR_SEL, NFR),
         "enum CtlKind { kSlider, kKnob, kSwitch, kButton };",
         "struct Pt { float x, y; };",
         "struct Ctl { CtlKind kind; Pt badge; const char *name, *steps; };",
         "struct Bank { const char *title; float x0, x1; int n; int ctl[kQ]; };",
         "struct Type { const char *name; int halves; int numJacks; Pt jacks[kJacks]; int numControls; Ctl controls[kControls]; int numBanks; Bank banks[kBanks]; };",
         "constexpr Type kType[kTypes + 1] = {"]
    kmap = {"slider": "kSlider", "knob": "kKnob", "switch": "kSwitch", "button": "kButton"}
    cstr = lambda v: '"%s"' % v.replace("\\", "\\\\").replace('"', '\\"').replace("\n", " ")
    for t in types:
        l = layout[t]
        ctls = ", ".join("{%s, {%.1ff, %.1ff}, %s, %s}" % (kmap[c[0]], c[2][0] * PX, c[2][1] * PX, cstr(c[4]), cstr(c[3])) for c in l["controls"])
        bk = ", ".join("{%s, %.1ff, %.1ff, %d, {%s}}" % (cstr(b[0]), b[1] * PX, b[2] * PX, len(b[3]), ", ".join(map(str, b[3]))) for b in l["banks"])
        L.append('  {%s, %d, %d, {%s}, %d, {%s}, %d, {%s}},' % (cstr(t), l["halves"], len(l["jacks"]), ", ".join("{%.1ff, %.1ff}" % p for p in l["jacks"]),
                                                          len(l["controls"]), ctls, len(l["banks"]), bk))
    L.append('  {"STRIP", 0, %d, {%s}, 0, {}, 0, {}},' % (len(strip_layout), ", ".join("{%.1ff, %.1ff}" % p for p in strip_layout)))
    L += ["};", "} // namespace lay", ""]
    open(os.path.join(ROOT, "src", "layout.h"), "w").write("\n".join(L))
    bad = [(t, n, v[2]) for t, p in places.items() for n, v in p.items() if v[2] > 40]
    print("Q-Link numbers without clear room:", bad if bad else "none")
    print("skins/:", len(os.listdir(OUT)), "files,", len(kids), "+", len(settings), "widgets; TUI.json %.1f MB" % (len(txt) / 1e6))

if __name__ == "__main__":
    main()
