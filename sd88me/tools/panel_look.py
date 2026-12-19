#!/usr/bin/env python3
"""The SD88ME look, from the brand book (BRAND.md in the asset pack): a Stone panel with paper plates, fine grain, 1.5 px ink rules, Big Shoulders
for the name, Martian Mono for the labels, one accent (neon orange) for what is lit and for the knobs' pointers,
and the module's own sigil. A gate that is on is a ring of sand settled in orange; the step playing lights the lamp in its centre. Everything is drawn here (no Blender): fonts and grain are the
asset pack's (SIL OFL fonts; the grain and sigils are (c) SD88ME, free to use in SD88ME plugins: core/tools/brand/LICENSE-SD88ME.md)."""
import math, os, random
from PIL import Image, ImageDraw, ImageFilter, ImageFont

HERE = os.path.dirname(os.path.abspath(__file__))
ART = os.path.join(HERE, "..", "art")
import items                                                          # (core/tools, wherever this pack's folder is)
from cardlib import PX, UNIT_PX, CARD_H_PX

STONE, PAPER, INK, ORANGE, DEEP, WARM, GLOW, CREAM = (236, 232, 225), (245, 241, 234), (23, 20, 15), (255, 90, 26), (226, 74, 12), (31, 23, 18), (255, 208, 138), (246, 235, 221)
SS = 3                                                                 # the card is drawn at 3 x and made smaller
SIGILS = {"CARTESIAN": (6, 7)}                                        # a ratio no other SD88ME plugin has (asset pack: sigils.json)
FRAMES = 64

# ---- type -----------------------------------------------------------------------------------------------------------------------------
_fonts = {}
def font(kind, cap):
    """A font whose capitals are `cap` pixels high: big (Big Shoulders 900) or mono (Martian Mono 600)."""
    key = (kind, round(cap * 4))
    if key not in _fonts:
        path, axes = {"big": ("BigShouldersDisplay[wght].ttf", [900]), "mono": ("MartianMono[wdth,wght].ttf", [650, 85])}[kind]
        probe = ImageFont.truetype(os.path.join(ART, "fonts", path), 100)
        if axes: probe.set_variation_by_axes(axes)
        box = probe.getbbox("H"); size = max(6.0, cap * 100.0 / (box[3] - box[1]))
        f = ImageFont.truetype(os.path.join(ART, "fonts", path), size)
        if axes: f.set_variation_by_axes(axes)
        _fonts[key] = f
    return _fonts[key]

def width(s, kind, cap, space=0.0):
    f = font(kind, cap)
    return sum(f.getlength(c) for c in s) + space * cap * max(0, len(s) - 1)

def put(d, s, x, y, cap, kind, fill, anchor="m", space=0.0):
    """Capitals `cap` px high on the line through y, at x (anchor l: from x; r: ending at x; m: centred), letters spaced by `space` caps."""
    f = font(kind, cap); w = width(s, kind, cap, space)
    xx = x - (w / 2 if anchor == "m" else w if anchor == "r" else 0); base = y + cap / 2
    for c in s:
        d.text((xx, base), c, font=f, fill=fill, anchor="ls"); xx += f.getlength(c) + space * cap
    return w

def sigil(a, b, px, colour=INK, ss=4):
    """The asset pack's Lissajous figure: x = 50 + 40 sin(a t + pi / (a + b + 2)), y = 50 - 40 sin(b t)."""
    n = px * ss; im = Image.new("RGBA", (n, n), (0, 0, 0, 0)); ph = math.pi / (a + b + 2)
    pts = [((50 + 40 * math.sin(a * t + ph)) * n / 100, (50 - 40 * math.sin(b * t)) * n / 100) for t in (2 * math.pi * q / 720 for q in range(721))]
    ImageDraw.Draw(im).line(pts, fill=colour + (255,), width=max(1, int(n * 0.045)), joint="curve")
    return im.resize((px, px), Image.LANCZOS)

# ---- the card ---------------------------------------------------------------------------------------------------------------------------
def disc(d, x, y, r, fill=None, outline=None, width=1):
    d.ellipse((x - r, y - r, x + r, y + r), fill=fill, outline=outline, width=width)

def grain(im):
    g = Image.open(os.path.join(ART, "grain-tile-256.png")).convert("RGBA")
    a = g.getchannel("A").point(lambda v: int(v * 0.55)); g.putalpha(a)
    for yy in range(0, im.height, g.height):
        for xx in range(0, im.width, g.width): im.paste(g, (xx, yy), g)

CHAR = (66, 63, 59)                                                    # the output plates: charcoal, not black

def jack_socket(d, x, y, k, on_dark):
    if on_dark:
        disc(d, x, y, 3.9 * k, fill=(214, 207, 196)); disc(d, x, y, 3.2 * k, fill=(70, 58, 48)); disc(d, x, y, 1.8 * k, fill=(8, 6, 4))
    else:
        disc(d, x, y, 3.9 * k, fill=INK); disc(d, x, y, 3.2 * k, fill=(214, 208, 197)); disc(d, x, y, 1.8 * k, fill=WARM)

def arc(a):                                  # a knob's angle: 0 up, clockwise, -135 .. +135
    return math.radians(a)

def card(t, its, units):
    W, H = int(round(units * UNIT_PX)), CARD_H_PX; k = PX * SS
    im = Image.new("RGB", (W * SS, H * SS), STONE); grain(im); d = ImageDraw.Draw(im); wmm = W / PX; rule = max(1, int(round(0.30 * k)))
    # screws
    for sx in (4.6, wmm - 4.6):
        disc(d, sx * k, 4.6 * k, 1.5 * k, fill=(188, 182, 172), outline=INK, width=rule); d.line((sx * k - 1.0 * k, 4.6 * k + 0.35 * k, sx * k + 1.0 * k, 4.6 * k - 0.35 * k), fill=INK, width=rule)
    # the header: the name, its sigil, one phrase
    title = next((i for i in its if i["kind"] == "text" and not i.get("pill") and i["size"] >= 5), None)
    if title:
        cap = title["size"] * k; left = title["x"] * k - width(title["text"], "big", cap, 0.03) / 2; end = left + put(d, title["text"], left, title["y"] * k, cap, "big", INK, "l", 0.03)
        a, b = SIGILS.get(t, (1, 2)); s = sigil(a, b, int(9.5 * k)); im.paste(s, (int(end + 4.0 * k), int(title["y"] * k - s.height / 2)), s)
    pills = [i for i in its if i["kind"] == "text" and i.get("pill")]
    for p in pills:                           # the section plates, their headings
        x0, x1 = p["span"]; px0, px1 = max(x0, 0) + 4.0, min(x1, wmm) - 4.0
        py0, py1 = p.get("plate", (22.5, 99.5)); d.rounded_rectangle((px0 * k, py0 * k, px1 * k, py1 * k), radius=2.2 * k, fill=PAPER, outline=INK, width=rule)
    # the plates under the jacks, a group each: the inputs on paper, the outputs on warm black
    groups = {}
    for i in its:
        if i["kind"] == "jack": groups.setdefault((bool(i.get("out")), i.get("plate")), []).append(i)
    for (dark, _), js in sorted(groups.items(), key=lambda g: g[0][0]):          # (paper first, so the dark ones sit on it)
        box = next((i["plate_box"] for i in js if "plate_box" in i), None); hw = 6.0 if len(js) == 1 else 7.4
        x0, x1 = min(i["x"] for i in js) - hw, max(i["x"] for i in js) + hw; y0, y1 = min(i["y"] for i in js) - (7.4 if dark else 7.8), max(i["y"] for i in js) + 4.3
        if box: x0, y0, x1, y1 = box
        d.rounded_rectangle((x0 * k, y0 * k, x1 * k, y1 * k), radius=2.2 * k, fill=CHAR if dark else PAPER, outline=None if dark else INK, width=rule)
    for i in its:
        kind = i["kind"]; x, y = i.get("x", 0) * k, i.get("y", 0) * k
        if kind == "jack":
            dark = bool(i.get("out")); jack_socket(d, x, y, k, dark)
            put(d, i["label"] or i["name"], x, y - 6.2 * k, 1.75 * k, "mono", CREAM if dark else INK)
            if i.get("normal"): tag(d, i["normal"], x, y + items.NORMAL_DY * k, 1.7 * k, k)
        elif kind == "tag":                                         # a small pill: the source a jack is normalled to (charcoal like the output plates)
            tag(d, i["text"], x, y, i["size"] * k, k)
        elif kind == "route":                                       # a printed leader line (a normal): a dot where it starts, an arrow where it ends
            pts = [(px * k, py * k) for px, py in i["pts"]]; col = CREAM if i.get("colour") == "cream" else INK; w = max(1, int(round(0.28 * k)))
            d.line(pts, fill=col, width=w, joint="curve")
            if i.get("head"):
                (x0_, y0_), (x1_, y1_) = pts[-2], pts[-1]; ang = math.atan2(y1_ - y0_, x1_ - x0_); h = 1.5 * k
                d.polygon([(x1_, y1_), (x1_ - h * math.cos(ang - 0.45), y1_ - h * math.sin(ang - 0.45)), (x1_ - h * math.cos(ang + 0.45), y1_ - h * math.sin(ang + 0.45))], fill=col)
        elif kind == "led" and i.get("art") == "ring":             # round a knob: a thin ring, lit by the lamp
            r = RING_R * k; d.ellipse((x - r, y - r, x + r, y + r), outline=(74, 66, 58), width=max(1, int(0.2 * k)))
        elif kind == "led":
            disc(d, x, y, 1.75 * k, fill=(96, 44, 26))
        elif kind == "knob":
            r = i["d"] / 2; n = i["steps"] or 0
            marks = None if i.get("lit") else i["marks"]; ticks = 0 if i.get("lit") else (n if 1 < n <= 16 else 0)
            for q in range(ticks):
                a = arc(-135 + 270 * q / (ticks - 1)); R = r + 1.7
                disc(d, x + R * k * math.sin(a), y - R * k * math.cos(a), 0.34 * k, fill=INK)
            if marks:
                m = len(marks)
                for q, s in enumerate(marks):
                    a = arc(-135 + 270 * q / (m - 1)); R = r + i.get("mro", 4.2) + (3.2 if m > 12 and q % 2 else 0.0)      # (crowded: every other label on an outer ring)
                    put(d, s, x + R * k * math.sin(a), y - R * k * math.cos(a), 1.5 * k, "mono", INK)
            if i["label"]: put(d, i["label"], x, y + (r + 5.0) * k, 1.9 * k, "mono", INK)
        elif kind == "switch" and i["label"]:
            if i.get("btn"):                                         # the recess the key sits in
                hh = (BTN / 2 + 0.8) * k; d.rounded_rectangle((x - hh, y - hh, x + hh, y + hh), radius=2.3 * k, fill=(214, 208, 197), outline=INK, width=rule)
            else:
                put(d, i["label"], x, y + 7.6 * k, 1.75 * k, "mono", INK)
        elif kind == "text" and not i.get("pill") and i["size"] < 5:
            put(d, i["text"], x, y, i["size"] * k, "mono", INK)
    return im.resize((W, H), Image.LANCZOS)

_maps = {}
def print_map(t):
    """The card with all that is printed (darker than the stone) white, the rest black: where a Q-Link number badge may not go."""
    if t not in _maps:
        from cards import CARDS
        units, its = CARDS[t]
        _maps[t] = card(t, its, units).convert("L").point(lambda v: 255 if v < 190 else 0).convert("RGB")
    return _maps[t]

def tag(d, text, x, y, cap, k):
    """A small charcoal pill with cream text: the source a jack is normalled to."""
    tw = width(text, "mono", cap, 0.0); hh = 1.75 * k
    d.rounded_rectangle((x - tw / 2 - 1.3 * k, y - hh, x + tw / 2 + 1.3 * k, y + hh), radius=hh, fill=CHAR)
    put(d, text, x, y, cap, "mono", CREAM)

# ---- the moving parts: drawn by core/tools/cardparts.py in this look's colours and type ------------------------------------------------------
import cardparts
PARTS = cardparts.Parts(cardparts.Palette(ink=INK, accent=ORANGE, deep=DEEP, glow=GLOW), put=lambda *a, **k: put(*a, **k), width=lambda *a, **k: width(*a, **k), px=PX)
lit_radius, knob_frames, pad_frames, cap_frames, btn_frames = PARTS.lit_radius, PARTS.knob_frames, PARTS.pad_frames, PARTS.cap_frames, PARTS.btn_frames
RING_R, BTN = PARTS.RING_R, PARTS.BTN

def lamp_ring():
    """The step lamp as a ring round its knob: two frames (nothing, lit), each 64 x 64 px."""
    return PARTS.lamp_ring("sd88me_ring")

_moving = {}
def moving(i, px):
    """(key, frames) of a control's moving part, centred on the item."""
    if i["kind"] == "knob":
        key = "sd_knob_%d" % round(i["d"] * 10) + ("_lit%d" % len(i["marks"]) if i.get("lit") else "")
        if key not in _moving: _moving[key] = knob_frames(i["d"], i["marks"] if i.get("lit") else None)
        return key, _moving[key]
    if i["kind"] == "switch" and i.get("btn"):
        key = "sd_btn_" + "".join(ch if ch.isalnum() else "_" for ch in i["label"])
        if key not in _moving: _moving[key] = btn_frames(i["label"])
        return key, _moving[key]
    if i["kind"] == "switch" and i.get("within"):
        if "sd_cap" not in _moving: _moving["sd_cap"] = cap_frames()
        return "sd_cap", _moving["sd_cap"]
    if i["kind"] == "switch" and len(i["values"]) == 2:
        if "sd_pad" not in _moving: _moving["sd_pad"] = pad_frames()
        return "sd_pad", _moving["sd_pad"]
    return None

def picker_tile(size, name, descr, units, colour, on):
    """A module's tile in the picker: stone, its name in Big Shoulders, what it is in Martian Mono, its sigil (lit: an orange edge)."""
    w, h = size; im = Image.new("RGB", size, STONE); d = ImageDraw.Draw(im)
    d.rectangle((0, 0, w - 1, h - 1), outline=ORANGE if on else INK, width=4 if on else 2)
    cap = 24.0
    while cap > 10 and width(name, "big", cap, 0.03) > w - 56: cap -= 0.5
    put(d, name, w / 2, h * 0.34, cap, "big", INK, "m", 0.03)
    cap = 9.5
    while cap > 6 and width(descr, "mono", cap, 0.1) > w - 24: cap -= 0.5
    put(d, descr, w / 2, h * 0.72, cap, "mono", INK, "m", 0.1)
    a, b = SIGILS.get(name, (1, 2)); s = sigil(a, b, 22); im.paste(s, (w - 28, 6), s)
    return im.convert("RGBA")
