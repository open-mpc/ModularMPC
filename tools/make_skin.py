#!/usr/bin/env python3
"""SYSM-100 skin: panel art for every module, film strips, TUI.json / Q-Links.json, and src/layout.h + src/params.h for the plugin.
    python3 tools/make_skin.py            (needs build/modules.txt: g++ -I src tools/dump_modules.cpp ... > build/modules.txt)

One tab, RACK: a page of four unit-wide positions (case_view picks which of the pages is on screen). Modules are cards one to four
units wide (tools/cards.py: the 100M's parts and print, laid out for the screen); a card starts at a position and covers the ones
after it. Every card's art, jacks and controls exist at every position it fits, shown by IndexedEnabling on the position's view
parameter (v<k>_module: Empty, the types, Covered). The plugin keeps the view parameters in step with the per-slot parameters."""
import json, math, os, sys
from PIL import Image, ImageDraw

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import draw
from cards import CARDS, PX as CARD_PX, UNIT_PX, CARD_H_PX

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
OUT = os.path.join(ROOT, "skins")
PAGE_W, PAGE_H = 1280, 628
RACK_Y = 56                             # the header above the cards
PX = CARD_PX                            # px per mm (4.6)
UNIT, CARD_H = UNIT_PX, CARD_H_PX       # 320 x 572
CASES, VIEWS = 6, 4                     # pages, positions per page (the names kept from the rack of cases)
SLOTS = CASES * VIEWS
NCTL, NJACK = 25, 40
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

def read_modules(path):
    mods, cur = [], None
    for line in open(path):
        k, _, rest = line.rstrip("\n").partition(" ")
        if k == "MODULE":
            cur = {"type": rest, "jacks": [], "controls": []}
            mods.append(cur)
        elif k == "J":
            n, o = rest.split("|")
            cur["jacks"].append((n, int(o)))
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
    add("map", "bool", 0); add("case_view", "choice", ["Page %d" % (c + 1) for c in range(CASES)])
    add("tcx", "float", 0); add("tcy", "float", 0); add("drag_x", "float", 0); add("drag_y", "float", 0)
    add("drag_col", "choice", ["Off", "Red", "Yellow", "Blue", "Green"]); add("clear", "bool", 0); add("quality", "choice", ["Eco", "HQ"])
    for c in range(NC): add("pv%d" % c, "bool", 0)
    for c in range(NC): add("hv%d" % c, "bool", 0)
    return P

def full_params(types):
    P = param_table()
    menu = ["Empty"] + types
    for s in range(SLOTS):
        P.append(("s%02d_module" % s, "choice", menu))
        for c in range(NCTL):
            P.append(("s%02d_c%02d" % (s, c + 1), "float", 0))
    for k in range(VIEWS):
        P.append(("v%d_module" % k, "choice", menu + ["Covered"]))
        for c in range(NCTL):
            P.append(("v%d_c%02d" % (k, c + 1), "float", 0))
        for j in range(NJACK):
            P.append(("v%d_j%02d" % (k, j + 1), "frame", NFR))
    for c in range(NC):
        for i in range(POOL):
            P.append(("p%d_%03dx" % (c, i), "puck", 0)); P.append(("p%d_%03dy" % (c, i), "puck", 0))
    for c in range(NC):
        for i in range(HELD):
            P.append(("h%d_%02dx" % (c, i), "puck", 0)); P.append(("h%d_%02dy" % (c, i), "puck", 0))
    P.append(("ui_open", "int", (0, VIEWS, 0)))   # the module picker: 0 closed, k + 1 open for slot k on screen (MPC's MenuOverlay is empty for VST2)
    P.append(("pview", "bool", 0))   # set by the plugin: cables drawn in full (CABLES, MAP, or one in the hand), over the controls
    return P

# ---- art ----------------------------------------------------------------------------------------------------------------------
def mm(v):
    return v * PX * draw.SS

def screws(units):
    w, h = units * UNIT / PX, CARD_H / PX
    return [(5.0, 5.2), (w - 5.0, 5.2), (3.4, h - 3.3), (w - 3.4, h - 3.3)]

def panel_art(t, items, ink=False, units=1):
    """The card as flat art; ink=True: only what is printed on it (transparent elsewhere, at 2x), as Blender's texture."""
    S = draw.SS
    W, H = int(units * UNIT), CARD_H
    im = Image.new("RGBA", (W * S, H * S), (0, 0, 0, 0) if ink else draw.PANEL + (255,))
    d = ImageDraw.Draw(im)
    if not ink:
        d.rectangle((0, 0, im.width - 1, im.height - 1), outline=draw.PANEL_EDGE + (255,), width=S * 2)
        for x, y in (screws(units) if t != "" else []):
            draw.screw(im, mm(x), mm(y), mm(2.6 if y < 20 else 2.1))
    wmm = W / PX
    if t:
        draw.text(im, "SYSM-100", mm(11), mm(6.2), mm(3.0), align="l", squeeze=0.80)
        draw.text(im, t, mm(36), mm(5.8), mm(5.0), align="l", squeeze=0.86)
        if units > 1:      # what the module is, after its number (a one-unit card's name already says it)
            draw.text(im, DESCR[t], mm(36) + draw.width(t, mm(5.0), 0.86) + mm(5), mm(6.2), mm(3.0), align="l")
    if t != "":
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
        elif k == "slider":
            draw.slot(im, mm(x), mm(i["y0"]), mm(i["y1"]), mm(3.0), scale=i["scale"], tick_w=mm(1.4), ink_size=mm(1.7), slot=not ink)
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
        ink = panel_art("" if empty else t, items, ink=True, units=units)
        name = "ink_%s.png" % t.lower().replace("-", "")
        ink.save(os.path.join(d, name))
        p = {"type": t, "ink": name, "w": units * UNIT * 2, "h": CARD_H * 2, "jacks": [], "slots": [], "switches": [], "leds": [], "wells": [],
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
    json.dump(job, open(os.path.join(d, "layout.json"), "w"), indent=1)
    print("blender job written:", len(job["panels"]), "panels")

def rendered(name):
    f = os.path.join(RENDER, name)
    return Image.open(f).convert("RGBA") if os.path.exists(f) else None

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

def jack_strip(dia):
    ss = 4
    strip = Image.new("RGBA", (BOX, BOX * NFR), (0, 0, 0, 0))
    def put(index, fn):
        im = Image.new("RGBA", (BOX * ss, BOX * ss), (0, 0, 0, 0))
        fn(ImageDraw.Draw(im), BOX * ss / 2)
        strip.alpha_composite(im.resize((BOX, BOX), Image.LANCZOS), (0, BOX * index))
    for c, col in enumerate(COLOURS):
        for k in range(NDIR):
            put(FR_SINGLE + c * NDIR + k, lambda d, m, a=2 * math.pi * k / NDIR, col=col: (tail(d, m, a, dia, col), plug(d, m, m, dia, col)))
        put(FR_PLAIN + c, lambda d, m, col=col: plug(d, m, m, dia, col))
        def stack(d, m, col=col, with_tail=True):
            if with_tail:
                tail(d, m, math.pi / 2, dia, col)
            plug(d, m + dia * 0.12 * ss, m + dia * 0.12 * ss, dia, (60, 60, 64))
            plug(d, m - dia * 0.05 * ss, m - dia * 0.05 * ss, dia * 0.9, col)
        put(FR_STACK + c, stack)
        put(FR_STACKP + c, lambda d, m, col=col: stack(d, m, col, False))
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
    f = draw.font(int(h * 0.42))
    tw = d.textlength(text, font=f)
    d.text(((w - tw) / 2, h * 0.24), text, font=f, fill=(0, 0, 0, 255) if on else (230, 230, 230, 255))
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
def label(handle, b, h=13.0, colour="ffffd84a"):
    style = {"version": 1, "font": {"version": 1, "name": "Titillium Web", "style": "SemiBold", "height": h}, "colour": colour,
             "justification": "horizontallyLeft verticallyCentred", "case": "Original"}
    return entry("status", "Label", {"version": 1, "textStyle": style, "type": "Value", "handleName": handle}, b)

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
         "173": "SIGNAL GATES, MULTIPLES", "174": "PARAMETRIC EQ", "182": "ANALOG SEQUENCER", "MIDI-CV": "MPC MIDI TO CV", "OUTPUT": "TO THE MPC"}

def picker_layer(types, P, units):
    opts = ["Empty"] + types
    cols, tw, th, gap = 4, 280, 96, 12
    rows = (len(opts) + cols - 1) // cols
    pw, ph = cols * tw + (cols + 1) * gap, rows * th + (rows + 1) * gap + 56
    px0, py0 = (PAGE_W - pw) // 2, RACK_Y + (PAGE_H - RACK_Y - ph) // 2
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
            u = "%d UNIT%s" % (units[name], "S" if units[name] > 1 else "")
            dd.text((tw - 16 - dd.textlength(u, font=draw.font(16)), 18), u, font=draw.font(16), fill=ink)
        return im
    files = [(save(tile(o, True), "pick_%d_on.png" % n), save(tile(o, False), "pick_%d_off.png" % n)) for n, o in enumerate(opts)]
    xon = save(button_img("X", 56, 40, True), "pick_x_on.png"); xoff = save(button_img("X", 56, 40, False), "pick_x_off.png")
    out = []
    for k in range(VIEWS):
        ind = ["IndexedEnabling/%d/%d/%s" % (k + 1, VIEWS + 1, P["ui_open"])]
        out.append(image("picker %d" % k, pfile, B_(px0, py0, pw, ph), ind=ind))
        for n, (on, off) in enumerate(files):
            x = px0 + gap + (n % cols) * (tw + gap)
            y = py0 + 56 + gap + (n // cols) * (th + gap)
            out.append(button("pick %d %d" % (k, n), on, off, P["v%d_module" % k], B_(x, y, tw, th), n, len(opts) + 1, ind=ind))
        out.append(button("pick close %d" % k, xon, xoff, P["ui_open"], B_(px0 + pw - 70, py0 + 10, 56, 40), 0, VIEWS + 1, ind=ind))
    return out

# ---- build ----------------------------------------------------------------------------------------------------------------------
def main():
    mods = read_modules(os.path.join(ROOT, "build", "modules.txt"))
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
        r = rendered("bg_%s.png" % t.lower().replace("-", ""))   # the Blender render (tools/blender/centum.py), else flat art
        return r.resize((units * UNIT, CARD_H), Image.LANCZOS).convert("RGB") if r is not None else flat()
    for m in mods:
        t = m["type"]
        arts[t] = save(art(t, CARDS[t][0], lambda t=t: panel_art(t, CARDS[t][1], units=CARDS[t][0])), "card_%s.png" % t.lower().replace("-", ""))
    blanks = [save(art(n, 1, lambda: panel_art("", [], units=1)), "card_%s.png" % n) for n in ("blank", "blank1", "blank2")]
    print("panels:", "rendered" if rendered("bg_110.png") is not None else "flat")
    jstrip = save(jack_strip(6.6 * PX), "jack.png")

    strips = {}
    def slider_strip(track_px):
        key = ("s", track_px)
        if key not in strips:
            r = rendered("cap.png")
            if r is not None:   # rendered at 2x with a margin for its shadow
                cap = r.resize((r.width // 2, r.height // 2), Image.LANCZOS)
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
                frames = [fr.resize((dpx, dpx), Image.LANCZOS) for fr in frames]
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
                lev = lev.resize((lev.width // 2, lev.height // 2), Image.LANCZOS)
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
                on, off = on.resize((dpx, dpx), Image.LANCZOS), off.resize((dpx, dpx), Image.LANCZOS)
            else:
                on, off = draw.button_frame(dpx, colour, True), draw.button_frame(dpx, colour, False)
            btn_imgs[key] = (save(on, "btn_%02x%02x%02x_on.png" % key), save(off, "btn_%02x%02x%02x_off.png" % key), dpx)
        return btn_imgs[key]

    # widgets
    menu_ind = lambda k, t: ["IndexedEnabling/%d/%d/%s" % (t, len(types) + 2, P["v%d_module" % k])]
    art_layer, jack_layer, ctl_layer, plates = [], [], [], []
    layout = {}
    for k in range(VIEWS):
        x0 = k * UNIT
        art_layer.append(image("blank %d" % k, blanks[(0, 1, 2, 1)[k % 4]], B_(x0, RACK_Y, UNIT, CARD_H), ind=menu_ind(k, 0)))
        for ti, m in enumerate(mods):
            t = m["type"]
            units = CARDS[t][0]
            if k + units > VIEWS:
                continue                     # the card does not fit from this position
            ind = menu_ind(k, ti + 1)
            art_layer.append(image("card %d %s" % (k, t), arts[t], B_(x0, RACK_Y, units * UNIT, CARD_H), ind=ind))
            items = {i["name"]: i for i in CARDS[t][1] if "name" in i}
            jl = []
            for jn, (name, out) in enumerate(m["jacks"]):
                i = items[name]
                px, py = i["x"] * PX, i["y"] * PX
                jl.append((round(px, 1), round(py, 1)))
                jack_layer.append(image("jack %d %s %d" % (k, t, jn), jstrip, B_(x0 + px - BOX / 2, RACK_Y + py - BOX / 2, BOX, BOX),
                                        P["v%d_j%02d" % (k, jn + 1)], NFR, ind=ind))
            cl = []
            for cn, (name, steps, default) in enumerate(m["controls"]):
                i = items[name]
                h = P["v%d_c%02d" % (k, cn + 1)]
                if i["kind"] == "slider":
                    tp = int(round((i["y1"] - i["y0"] - 6.0) * PX))      # the cap runs from the "0" tick to the "10" tick
                    f, w, fh, n = slider_strip(tp)
                    ctl_layer.append(control(strip_def(f, w, fh, n), h, B_(x0 + i["x"] * PX - w / 2, RACK_Y + (i["y0"] + 3.0) * PX - (fh - tp) / 2, w, fh), ind))
                    cl.append(("slider", steps))
                elif i["kind"] == "knob":
                    f, w, fh, n = knob_strip(i["d"], 120 if i["marks"] and len(i["marks"]) == 5 else 270)
                    ctl_layer.append(control(strip_def(f, w, fh, n), h, B_(x0 + i["x"] * PX - w / 2, RACK_Y + i["y"] * PX - fh / 2, w, fh), ind))
                    cl.append(("knob", steps))
                elif i["kind"] == "switch":
                    f, w, fh, n = switch_strip(i["values"], i["orient"])
                    o = "Vertical" if i["orient"] == "v" else "Horizontal"
                    ctl_layer.append(control(strip_def(f, w, fh, n, o), h, B_(x0 + i["x"] * PX - w / 2, RACK_Y + i["y"] * PX - fh / 2, w, fh), ind))
                    cl.append(("switch", steps))
                elif i["kind"] == "button":
                    on, off, dpx = momentary(i["colour"])
                    ctl_layer.append(button("btn %d %s %d" % (k, t, cn), on, off, "ResetOnGestureEnd/" + h,
                                            B_(x0 + i["x"] * PX - dpx / 2, RACK_Y + i["y"] * PX - dpx / 2, dpx, dpx), 1, 1, "Hold", ind=ind))
                    cl.append(("button", steps))
            layout[t] = {"jacks": jl, "controls": cl, "units": units}
        # the number plate: a clear button that opens the module picker for this slot
        clear_img = "clear.png"
        if not os.path.exists(os.path.join(OUT, clear_img)):
            save(Image.new("RGBA", (8, 8), (255, 255, 255, 3)), clear_img)
        plates.append(button("plate %d" % k, clear_img, clear_img, P["ui_open"], B_(x0 + 4, RACK_Y + 1, UNIT - 8, 9.5 * PX), k + 1, VIEWS + 1))

    # cables
    cable_layer = []
    beads = [save(dot(13, col), "bead_%d.png" % c) for c, col in enumerate(COLOURS)]
    cable_layer.append(image("dim", save(Image.new("RGBA", (PAGE_W, CARD_H), (0, 0, 0, 165)), "dim.png"), B_(0, RACK_Y, PAGE_W, CARD_H),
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
    for side, xx in (("l", 0), ("r", PAGE_W - 30)):   # the sides that turn the case, shown while a plug is held
        ez = Image.new("RGBA", (30, CARD_H), (255, 210, 60, 60))
        de = ImageDraw.Draw(ez)
        for yy in (CARD_H * 0.35, CARD_H * 0.5, CARD_H * 0.65):
            kx = 8 if side == "l" else -8
            de.polygon([(15 + kx, yy - 12), (15 - kx, yy), (15 + kx, yy + 12)], fill=(255, 220, 80, 210))
        f = save(ez, "edge_%s.png" % side)
        for c in range(NC):
            held_layer.append(image("edge %s %d" % (side, c), f, B_(xx, RACK_Y, 30, CARD_H), ind=["IndexedEnabling/%d/5/%s" % (c + 1, P["drag_col"])]))
    save(Image.new("RGBA", (6, 6), (255, 255, 255, 3)), "touch_puck.png")
    touch = [xypad("touch", "ResetOnGestureEnd/" + P["tcx"], "ResetOnGestureEnd/" + P["tcy"], "touch_puck.png", B_(0, 0, PAGE_W, PAGE_H))]

    # header
    header = []
    bon, boff = {}, {}
    def btn(text, w, h=30):
        kk = text.lower().replace(" ", "_")
        if kk not in bon:
            bon[kk] = save(button_img(text, w, h, True), "hb_%s_on.png" % kk)
            boff[kk] = save(button_img(text, w, h, False), "hb_%s_off.png" % kk)
        return bon[kk], boff[kk]
    row = [("PAGE %d" % (c + 1), "case_view", c, CASES) for c in range(CASES)] + [
           ("CABLES", "cables", 1, 1), ("MAP", "map", 1, 1), ("CLEAR", "clear", 1, 1),
           ("BOTH", "patching", 0, 3), ("DRAG", "patching", 1, 3), ("TAP", "patching", 2, 3)]
    x = 6
    for t, kk, bid, n in row:
        on, off = btn(t, 64)
        hold = kk == "clear"
        header.append(button("hdr %s %d" % (kk, bid), on, off, ("ResetOnGestureEnd/" + P[kk]) if hold else P[kk], B_(x, 12, 64, 30), bid, n,
                             "Hold" if hold else "Instant"))
        x += 67 + (8 if t in ("PAGE %d" % CASES, "CABLES", "MAP", "CLEAR") else 0)
    header.append(label(P["status"], B_(x + 6, 10, PAGE_W - x - 10, 34)))

    picker = picker_layer(types, P, {t: CARDS[t][0] for t in types})
    # full cables go over the controls (with their own touch pad above them); otherwise the controls sit on top of the touch pad
    touch_top = [xypad("touch top", "ResetOnGestureEnd/" + P["tcx"], "ResetOnGestureEnd/" + P["tcy"], "touch_puck.png", B_(0, 0, PAGE_W, PAGE_H),
                       ind=["IndexedEnabling/1/2/%s" % P["pview"]])]
    kids = art_layer + jack_layer + touch + ctl_layer + cable_layer + held_layer + touch_top + plates + header + picker
    replacements = [{"key": P[p[0]], "value": p[2]} for p in params if p[1] == "choice"]
    replacements += [{"key": P[p[0]], "value": ["Off", "On"]} for p in params if p[1] == "bool"]
    DEFS["knob overlay"] = component([entry("overlay", "KnobOverlay", "__KNOB__", "0 0 1280 800", focus="Yes")])
    tabs = [{"version": 1, "tabName": "RACK", "fnKeyIndex": 0, "fnKeySubIndex": 0,
             "componentDefinition": component(kids, background=bg("ff141414")), "qlinkBoundsData": []}]
    tui = {"pageData": {"version": 1, "componentDefinitions": {"version": 2, "importFiles": [],
                                                                 "localComponentDefinitions": [{"key": kk, "value": v} for kk, v in DEFS.items()]},
                        "replacementStrings": replacements, "info": {"version": 1, "type": "CompleteDescription"}, "tabs": tabs}}
    txt = json.dumps(tui, indent=1)
    focus_lost = '"actions": [{"version": 1, "onAction": "Focus Lost", "handler": "Focus Lost", "handleName": "Focus Lost", "additionalData": ""}]'
    txt = txt.replace('"__KNOB__"', '{"version": 2, "version": 1, %s, "overlayType": "Knob With Header", "scaleType": "Linear", '
                      '"polarityType": "Unipolar", "showMinusSign": true, "handleName": "Data"}' % focus_lost)
    txt = txt.replace('"__MENU__"', '{"version": 1, "version": 1, %s, "withNumbers": false, "handleName": "Data"}' % focus_lost)
    open(os.path.join(OUT, "TUI.json"), "w").write(txt)
    # Q-Links: one sub-page per slot on screen, its first 16 controls
    qmap = [{"Tab": 1, "SubTab": k + 1, "Bank Direction": "RowTopDown",
             "Q-Links": {"Q-Link %d" % (i + 1): pid["v%d_c%02d" % (k, i + 1)] for i in range(16)}} for k in range(VIEWS)]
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
    for name in ("status", "patching", "cables", "map", "case_view", "tcx", "tcy", "drag_x", "drag_y", "drag_col", "clear", "quality",
                 "pv0", "hv0", "s00_module", "v0_module", "p0_000x", "h0_00x", "ui_open", "pview"):
        h.append("constexpr int k_%s = %d;" % (name, pid[name]))
    h += ["constexpr int kSlotStride = %d, kViewStride = %d;" % (pid["s01_module"] - pid["s00_module"], pid["v1_module"] - pid["v0_module"]),
          "constexpr int kViewJackOffset = %d;" % (pid["v0_j01"] - pid["v0_module"]), "} // namespace prm", ""]
    open(os.path.join(ROOT, "src", "params.h"), "w").write("\n".join(h))
    L = ["// generated by tools/make_skin.py: where each card's jacks are (px from the card's top left), its width and what its controls are",
         "#pragma once", "namespace lay {",
         "constexpr int kCases = %d, kViews = %d, kSlots = %d, kControls = %d, kJacks = %d, kTypes = %d, kCovered = %d;"
         % (CASES, VIEWS, SLOTS, NCTL, NJACK, len(types), len(types) + 1),
         "constexpr float kModW = %d.f, kModH = %d.f, kRackY = %d.f, kPageW = %d.f, kPageH = %d.f, kHitR = %.1ff;" % (UNIT, CARD_H, RACK_Y, PAGE_W, PAGE_H, HIT_R),
         "constexpr int kColours = %d, kDirs = %d, kPool = %d, kHeld = %d;" % (NC, NDIR, POOL, HELD),
         "constexpr int kFrSingle = %d, kFrPlain = %d, kFrStack = %d, kFrStackPlain = %d, kFrHover = %d, kFrSel = %d, kFrames = %d;"
         % (FR_SINGLE, FR_PLAIN, FR_STACK, FR_STACKP, FR_HOVER, FR_SEL, NFR),
         "enum CtlKind { kSlider, kKnob, kSwitch, kButton };",
         "struct Pt { float x, y; };", "struct Type { const char *name; int units; int numJacks; Pt jacks[kJacks]; int numControls; CtlKind kinds[kControls]; };",
         "constexpr Type kType[kTypes] = {"]
    kmap = {"slider": "kSlider", "knob": "kKnob", "switch": "kSwitch", "button": "kButton"}
    for t in types:
        lj, lc = layout[t]["jacks"], layout[t]["controls"]
        L.append('  {"%s", %d, %d, {%s}, %d, {%s}},' % (t, layout[t]["units"], len(lj), ", ".join("{%.1ff, %.1ff}" % p for p in lj), len(lc),
                                                 ", ".join(kmap[c[0]] for c in lc)))
    L += ["};", "} // namespace lay", ""]
    open(os.path.join(ROOT, "src", "layout.h"), "w").write("\n".join(L))
    print("skins/:", len(os.listdir(OUT)), "files,", len(kids), "widgets; TUI.json %.1f MB" % (len(txt) / 1e6))

if __name__ == "__main__":
    main()
