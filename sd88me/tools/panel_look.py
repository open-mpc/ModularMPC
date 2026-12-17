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
    d.line((4 * k, 20.6 * k, (wmm - 4) * k, 20.6 * k), fill=INK, width=rule)
    title = next((i for i in its if i["kind"] == "text" and not i.get("pill") and i["size"] >= 5), None)
    if title:
        cap = title["size"] * k; left = title["x"] * k - width(title["text"], "big", cap, 0.03) / 2; end = left + put(d, title["text"], left, title["y"] * k, cap, "big", INK, "l", 0.03)
        a, b = SIGILS.get(t, (1, 2)); s = sigil(a, b, int(9.5 * k)); im.paste(s, (int(end + 4.0 * k), int(title["y"] * k - s.height / 2)), s)
    pills = [i for i in its if i["kind"] == "text" and i.get("pill")]
    for p in pills:                           # the section plates, their headings
        x0, x1 = p["span"]; px0, px1 = max(x0, 0) + 4.0, min(x1, wmm) - 4.0
        py0, py1 = p.get("plate", (22.5, 99.5)); d.rounded_rectangle((px0 * k, py0 * k, px1 * k, py1 * k), radius=2.2 * k, fill=PAPER, outline=INK, width=rule)
        put(d, p["text"], p["x"] * k, p["y"] * k, p["size"] * 0.9 * k, "mono", INK, "m", 0.28)
    # the plates under the jacks, a group each: the inputs on paper, the outputs on warm black
    groups = {}
    for i in its:
        if i["kind"] == "jack": groups.setdefault((bool(i.get("out")), i.get("plate")), []).append(i)
    for (dark, _), js in sorted(groups.items(), key=lambda g: g[0][0]):          # (paper first, so the dark ones sit on it)
        box = next((i["plate_box"] for i in js if "plate_box" in i), None); hw = 7.0 if len(js) == 1 else 8.5
        x0, x1 = min(i["x"] for i in js) - hw, max(i["x"] for i in js) + hw; y0, y1 = min(i["y"] for i in js) - (7.4 if dark else 8.4), max(i["y"] for i in js) + 5.0
        if box: x0, y0, x1, y1 = box
        d.rounded_rectangle((x0 * k, y0 * k, x1 * k, y1 * k), radius=2.2 * k, fill=WARM if dark else PAPER, outline=None if dark else INK, width=rule)
    for i in its:
        kind = i["kind"]; x, y = i.get("x", 0) * k, i.get("y", 0) * k
        if kind == "jack":
            dark = bool(i.get("out")); jack_socket(d, x, y, k, dark)
            put(d, i["label"] or i["name"], x, y - 6.2 * k, 1.75 * k, "mono", CREAM if dark else INK)
        elif kind == "led":
            disc(d, x, y, 1.75 * k, fill=(96, 44, 26))
        elif kind == "knob":
            r = i["d"] / 2; n = i["steps"] or 0
            marks = i["marks"]; ticks = n if 1 < n <= 16 else 0
            for q in range(ticks):
                a = arc(-135 + 270 * q / (ticks - 1)); R = r + 1.7
                disc(d, x + R * k * math.sin(a), y - R * k * math.cos(a), 0.34 * k, fill=INK)
            if marks:
                m = len(marks)
                for q, s in enumerate(marks):
                    a = arc(-135 + 270 * q / (m - 1)); R = r + 4.2
                    put(d, s, x + R * k * math.sin(a), y - R * k * math.cos(a), 1.5 * k, "mono", INK)
            if i["label"]: put(d, i["label"], x, y + (r + 5.0) * k, 1.9 * k, "mono", INK)
        elif kind == "switch" and i["label"]:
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

# ---- the moving parts: a knob's 64 frames, a pad's two ------------------------------------------------------------------------------------
def knob_frames(dmm):
    S = 4; F = int(round((dmm + 3.0) * PX / 2)) * 2; frames = []
    for f in range(FRAMES):
        a = arc(-135 + 270 * f / (FRAMES - 1)); big = F * S; c = big / 2; r = dmm * PX * S / 2
        sh = Image.new("RGBA", (big, big), (0, 0, 0, 0)); ImageDraw.Draw(sh).ellipse((c - r, c - r + 0.35 * PX * S, c + r, c + r + 0.35 * PX * S), fill=(0, 0, 0, 90))
        im = Image.new("RGBA", (big, big), (0, 0, 0, 0)); im.alpha_composite(sh.filter(ImageFilter.GaussianBlur(0.5 * PX * S)))
        d = ImageDraw.Draw(im)
        for n in range(int(r), 0, -1):                                     # ink, lighter toward the top left
            t = 1 - n / r; shade = tuple(int(v + 22 * t) for v in INK)
            d.ellipse((c - n - 0.04 * r * t * 3, c - n - 0.05 * r * t * 3, c + n - 0.04 * r * t * 3, c + n - 0.05 * r * t * 3), fill=shade + (255,))
        d.ellipse((c - r, c - r, c + r, c + r), outline=(74, 66, 58, 255), width=max(1, int(0.18 * PX * S)))
        x0, y0, x1, y1 = c + 0.30 * r * math.sin(a), c - 0.30 * r * math.cos(a), c + 0.88 * r * math.sin(a), c - 0.88 * r * math.cos(a)
        d.line((x0, y0, x1, y1), fill=ORANGE + (255,), width=max(2, int(0.62 * PX * S)))
        disc(d, x1, y1, 0.31 * PX * S, fill=ORANGE + (255,))
        frames.append(im.resize((F, F), Image.LANCZOS))
    return frames

def pad_frames():
    S = 4; F = int(round(9.6 * PX / 2)) * 2; out = []
    for on in (0, 1):
        big = F * S; c = big / 2; r = 3.0 * PX * S; im = Image.new("RGBA", (big, big), (0, 0, 0, 0)); d = ImageDraw.Draw(im)
        if on:                                                           # sand settled into a ring, lit
            glow = Image.new("RGBA", (big, big), (0, 0, 0, 0)); ImageDraw.Draw(glow).ellipse((c - r * 1.12, c - r * 1.12, c + r * 1.12, c + r * 1.12), fill=ORANGE + (110,))
            im.alpha_composite(glow.filter(ImageFilter.GaussianBlur(0.55 * PX * S)))
            d.ellipse((c - r, c - r, c + r, c + r), fill=GLOW + (95,))
            d.ellipse((c - r, c - r, c + r, c + r), outline=ORANGE + (255,), width=max(3, int(0.75 * PX * S)))
            d.ellipse((c - r, c - r, c + r, c + r), outline=DEEP + (255,), width=max(2, int(0.2 * PX * S)))
            rnd = random.Random(88)
            for _ in range(46):                                         # grains thrown out of the ring
                a = rnd.uniform(0, 2 * math.pi); q = r * rnd.uniform(1.06, 1.28); disc(d, c + q * math.cos(a), c + q * math.sin(a), rnd.uniform(0.07, 0.17) * PX * S, fill=GLOW + (210,))
        else:                                                            # nothing settled: a thin ring
            d.ellipse((c - r, c - r, c + r, c + r), outline=INK + (200,), width=max(2, int(0.24 * PX * S)))
        out.append(im.resize((F, F), Image.LANCZOS))
    return out

_moving = {}
def moving(i, px):
    """(key, frames) of a control's moving part, centred on the item."""
    if i["kind"] == "knob":
        key = "sd_knob_%d" % round(i["d"] * 10)
        if key not in _moving: _moving[key] = knob_frames(i["d"])
        return key, _moving[key]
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
