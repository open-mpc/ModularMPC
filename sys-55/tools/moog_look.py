#!/usr/bin/env python3
"""The 900 Series' own look, after the 1970s studio modular's panels (photos in docs/ref/photos, not in the repository): black anodised
panels, white condensed legends, printed dial scales round aluminium-capped knobs, chrome jacks with hex nuts, small black screws.
Drawn here from scratch (no photo pixels, no maker's lettering or logo). Knob caps: the Maze knob filmstrip (MAZE_KNOB).
Used by tools/pack.py (card_art, moving_frames) for every 900 Series card, from the layouts in tools/cards.py."""
import math, os, random, sys
from PIL import Image, ImageDraw, ImageFilter, ImageFont

HERE = os.path.dirname(os.path.abspath(__file__))
FONT = os.path.join(HERE, "..", "..", "core", "tools", "fonts", "RobotoCondensed.ttf")
MAZE_KNOB = os.path.expanduser(os.environ.get("MAZE_KNOB", "~/mpc-vst-maze/vst/images/moog_knob_voice.png"))
SS = 3                                   # supersampling for drawn parts

PANEL = (17, 17, 18)
INK = (236, 236, 230)
RAIL = (168, 170, 172)
WALNUT = (92, 52, 28)
ORANGE = (236, 96, 40)        # lit things (the theme's accent)

def font(px, weight="Bold"):
    f = ImageFont.truetype(FONT, max(6, int(round(px))))
    f.set_variation_by_name(weight)
    return f

# ---- panels -------------------------------------------------------------------------------------------------------------------
def panel(w, h, seed=1):
    """A black anodised panel: faint grain, a lighter bevel at the edges, darker inner shadow."""
    rnd = random.Random(seed)
    im = Image.new("RGB", (w, h), PANEL)
    px = im.load()
    for y in range(h):
        row = rnd.uniform(-1.2, 1.2)                         # brushed horizontally, very faint
        for x in range(w):
            v = row + rnd.uniform(-2.2, 2.2)
            px[x, y] = tuple(max(0, min(255, int(c + v))) for c in PANEL)
    d = ImageDraw.Draw(im)
    d.rectangle((0, 0, w - 1, h - 1), outline=(58, 58, 60))
    d.line((1, 1, w - 2, 1), fill=(44, 44, 46))
    d.line((1, h - 2, w - 2, h - 2), fill=(6, 6, 6))
    d.line((w - 2, 1, w - 2, h - 2), fill=(8, 8, 8))
    return im.convert("RGBA")

def screw(r=5):
    """A small black pan-head screw with a cross slot, lit from the top left."""
    n = r * 2 * SS
    im = Image.new("RGBA", (n, n), (0, 0, 0, 0))
    d = ImageDraw.Draw(im)
    d.ellipse((0, 0, n - 1, n - 1), fill=(10, 10, 10, 255))
    d.ellipse((SS, SS, n - 1 - SS, n - 1 - SS), fill=(34, 34, 36, 255))
    d.ellipse((SS * 2, SS * 2, n * 0.62, n * 0.62), fill=(62, 62, 64, 255))
    im = im.filter(ImageFilter.GaussianBlur(SS * 0.8))
    d = ImageDraw.Draw(im)
    c, s = n / 2, n * 0.3
    d.line((c - s, c, c + s, c), fill=(4, 4, 4, 255), width=SS)
    d.line((c, c - s, c, c + s), fill=(4, 4, 4, 255), width=SS)
    return im.resize((r * 2, r * 2), Image.LANCZOS)

def jack(d=34):
    """A chrome 1/4" jack: a hex nut, the bush's ring and its hole."""
    n = d * SS
    im = Image.new("RGBA", (n, n), (0, 0, 0, 0))
    dr = ImageDraw.Draw(im)
    c = n / 2
    hexr = n * 0.49
    pts = [(c + hexr * math.cos(math.radians(30 + 60 * k)), c + hexr * math.sin(math.radians(30 + 60 * k))) for k in range(6)]
    dr.polygon(pts, fill=(150, 152, 156, 255))
    shade = Image.new("L", (n, n), 0)                       # light from the top left across the nut
    sd = ImageDraw.Draw(shade)
    for k in range(n):
        sd.line((0, k, n, k), fill=int(255 * (1 - k / n)))
    hi = Image.new("RGBA", (n, n), (235, 236, 238, 255))
    nutmask = Image.new("L", (n, n), 0)
    ImageDraw.Draw(nutmask).polygon(pts, fill=255)
    im.paste(hi, (0, 0), Image.composite(shade, Image.new("L", (n, n), 0), nutmask).point(lambda v: v * 0.55))
    dr = ImageDraw.Draw(im)
    for k, (rr, col) in enumerate(((0.36, (60, 62, 66)), (0.33, (210, 212, 216)), (0.27, (120, 122, 126)), (0.22, (24, 24, 26)))):
        dr.ellipse((c - n * rr, c - n * rr, c + n * rr, c + n * rr), fill=col + (255,))
    dr.ellipse((c - n * 0.15, c - n * 0.15, c + n * 0.15, c + n * 0.15), fill=(2, 2, 2, 255))
    dr.arc((c - n * 0.33, c - n * 0.33, c + n * 0.33, c + n * 0.33), 200, 290, fill=(255, 255, 255, 255), width=SS)
    return im.resize((d, d), Image.LANCZOS)

_strip = None
def knob(d, value=0.5):
    """The Maze knob at diameter d (its film strip's frame for a 0..1 value over 270 degrees)."""
    global _strip
    if _strip is None:
        _strip = Image.open(MAZE_KNOB).convert("RGBA")
    s = _strip.width
    n = _strip.height // s
    f = _strip.crop((0, int(round(value * (n - 1))) * s, s, (int(round(value * (n - 1))) + 1) * s))
    return f.resize((d, d), Image.LANCZOS)

def rocker(w=46, h=20, right=False):
    """The 902's slide switch: a black housing, its lever."""
    n = SS
    im = Image.new("RGBA", (w * n, h * n), (0, 0, 0, 0))
    d = ImageDraw.Draw(im)
    d.rounded_rectangle((0, 0, w * n - 1, h * n - 1), 3 * n, fill=(8, 8, 8, 255), outline=(90, 90, 92, 255), width=n)
    lx = (w * 0.55 if right else w * 0.08) * n
    d.rounded_rectangle((lx, 3 * n, lx + w * 0.37 * n, (h - 3) * n), 2 * n, fill=(48, 48, 50, 255))
    d.line((lx + 2 * n, 4 * n, lx + w * 0.37 * n - 2 * n, 4 * n), fill=(130, 130, 132, 255), width=n)
    return im.resize((w, h), Image.LANCZOS)

# ---- printing ---------------------------------------------------------------------------------------------------------------
def text(im, s, x, y, px, weight="Bold", anchor="mm", fill=INK):
    ImageDraw.Draw(im).text((x, y), s, font=font(px, weight), fill=fill, anchor=anchor)

def scale(im, cx, cy, r, labels, px=9, ticks=None, long_every=1, dots=False):
    """A dial's printed scale: ticks from 7:30 to 4:30 o'clock, labels at the major ones (None: no label)."""
    big = Image.new("RGBA", (im.width * SS, im.height * SS), (0, 0, 0, 0))
    d = ImageDraw.Draw(big)
    n = ticks or len(labels)
    for k in range(n):
        a = math.radians(-135 + 270 * k / (n - 1))
        major = k % long_every == 0
        r0, r1 = r * (1.0 if major else 1.04), r * (1.22 if major else 1.14)
        x0, y0 = cx + r0 * math.sin(a), cy - r0 * math.cos(a)
        x1, y1 = cx + r1 * math.sin(a), cy - r1 * math.cos(a)
        if dots:
            d.ellipse(((x1 - 1.3) * SS, (y1 - 1.3) * SS, (x1 + 1.3) * SS, (y1 + 1.3) * SS), fill=INK + (255,))
        else:
            d.line((x0 * SS, y0 * SS, x1 * SS, y1 * SS), fill=INK + (255,), width=int(SS * (1.4 if major else 1.0)))
    im.alpha_composite(big.resize(im.size, Image.LANCZOS))
    for k, lab in enumerate(labels):
        if lab is None:
            continue
        kk = k * long_every if ticks else k
        a = math.radians(-135 + 270 * kk / (n - 1))
        rl = r * 1.22 + px * 0.85
        text(im, lab, cx + rl * math.sin(a), cy - rl * math.cos(a), px, "Medium")

def frame_box(im, x0, y0, x1, y1):
    """The thin white rules that group a panel's sections."""
    ImageDraw.Draw(im).rectangle((x0, y0, x1, y1), outline=INK + (255,), width=1)

def card(w, h, title, number, seed):
    im = panel(w, h, seed)
    s = screw(5)
    for x, y in ((8, 8), (w - 18, 8), (8, h - 18), (w - 18, h - 18)):
        im.alpha_composite(s, (x, y))
    lines = title.split("\n")
    for i, l in enumerate(lines):
        text(im, l, w / 2, 30 + i * 13, 12.5)
    text(im, number, w - 14, h - 26, 17, "Bold", anchor="rm")
    return im

def put(im, part, cx, cy):
    im.alpha_composite(part, (int(round(cx - part.width / 2)), int(round(cy - part.height / 2))))

TIME = ["2", "5", "10", "20", "50", "100", "200", "500", "1", "2", "5", "10"]     # the 911's and 911A's time dials

# ---- cards from their items (tools/cards.py; mm from the card's top left) -----------------------------------------------------
def card_from_items(items, w, h, px, title, number, family="900 Series"):
    im = card(w, h, title, number, sum(map(ord, number)))
    mm = lambda v: v * px
    for i in items:
        k = i["kind"]
        if k == "frame":
            frame_box(im, mm(i["x0"]), mm(i["y0"]), mm(i["x1"]), mm(i["y1"]))
        elif k == "line":
            ImageDraw.Draw(im).line((mm(i["x0"]), mm(i["y0"]), mm(i["x1"]), mm(i["y1"])), fill=INK + (255,), width=1)
        elif k == "text" and not i.get("pill"):
            anchor = {"l": "lm", "r": "rm"}.get(i.get("align"), "mm")
            for n, line in enumerate(str(i["text"]).split("\n")):
                text(im, line, mm(i["x"]), mm(i["y"]) + n * mm(max(i["size"], 2.1)) * 1.15, mm(max(i["size"], 2.1)), "Medium", anchor)
        elif k == "jack":
            put(im, jack(int(round(mm(7.4)))), mm(i["x"]), mm(i["y"]))
            lab = i.get("label")
            if lab:
                dx, dy = {"above": (0, -6.0), "below": (0, 6.0), "left": (-7.2, 0), "right": (7.2, 0)}[i.get("lpos", "above")]
                text(im, lab, mm(i["x"] + dx), mm(i["y"] + dy), mm(2.2), "Medium")
        elif k == "knob":
            r = mm(i["d"]) / 2 * 1.06
            marks = i.get("marks")
            labels = marks if marks and len(marks) > 3 or (marks and i.get("steps")) else [str(v) for v in range(11)]
            fs = mm(2.1 if i["d"] < 14 else 2.3)
            scale(im, mm(i["x"]), mm(i["y"]), r, labels, px=fs)
            if i.get("label"):
                top = mm(i["y"]) - r * 1.22 - fs * 1.9 - mm(1.4)
                for n, line in enumerate(reversed(i["label"].split("\n"))):
                    text(im, line, mm(i["x"]), top - n * mm(2.5), mm(2.2), "Medium")
            for side, s_ in zip((-1, 1), i.get("sides", ())):
                text(im, s_, mm(i["x"]) + side * (r * 1.22 + mm(4.2)), mm(i["y"]) - r * 0.95, mm(1.9), "Medium")
        elif k == "switch":
            n = len(i["values"])
            if i["orient"] == "h":
                for pos, lab in enumerate(i["labels"]):
                    text(im, lab, mm(i["x"]) + (pos - (n - 1) / 2) * mm(9.6), mm(i["y"]) + mm(4.6), mm(2.0), "Medium")
            else:
                for pos, lab in enumerate(i["labels"]):
                    text(im, lab, mm(i["x"]) + mm(4.0), mm(i["y"]) + (pos - (n - 1) / 2) * mm(7.0), mm(2.0), "Medium", "lm")
            if i.get("label"):
                text(im, i["label"], mm(i["x"]), mm(i["y"]) - mm(6.8 if i["orient"] == "h" else 9.0), mm(2.2), "Medium")
        elif k == "led":
            d = ImageDraw.Draw(im)
            x, y, r = mm(i["x"]), mm(i["y"]), mm(2.0)
            d.ellipse((x - r, y - r, x + r, y + r), fill=(6, 6, 6, 255), outline=(120, 120, 122, 255))
        elif k == "button" and i.get("label"):
            text(im, i["label"], mm(i["x"]), mm(i["y"]) - mm(5.6), mm(2.2), "Medium")
    lk = lockup(family)
    im.alpha_composite(lk, (12, h - 12 - lk.height))
    return im

def lockup(family):
    """The SD88ME sand mark and the family's sigil (core/tools/brandmark.py), bottom left."""
    sys.path.insert(0, os.path.join(HERE, "..", "..", "core", "tools"))
    import brandmark
    return brandmark.lockup(family, h=20)

def toggle(n=2, pos=0, w=26, h=44):
    """The 960's bat-handle toggle: a nut, the lever up or down (pos 0: up)."""
    q = SS
    im = Image.new("RGBA", (w * q, h * q), (0, 0, 0, 0))
    d = ImageDraw.Draw(im)
    c = w * q / 2
    cy = h * q / 2
    d.ellipse((c - 9 * q, cy - 9 * q, c + 9 * q, cy + 9 * q), fill=(150, 152, 156, 255), outline=(40, 40, 42, 255), width=q)
    d.ellipse((c - 5 * q, cy - 5 * q, c + 5 * q, cy + 5 * q), fill=(70, 72, 76, 255))
    ty = cy - (h * q * 0.40 if pos == 0 else -h * q * 0.40) if n == 2 else cy + (pos - (n - 1) / 2) * h * q * 0.38
    d.line((c, cy, c, ty), fill=(200, 202, 206, 255), width=5 * q)
    d.ellipse((c - 4 * q, ty - 4 * q, c + 4 * q, ty + 4 * q), fill=(225, 226, 230, 255))
    return im.resize((w, h), Image.LANCZOS)

def moving(i, px):
    """(key, frames) of a control's moving part, or None (the rack's own, e.g. push buttons)."""
    if i["kind"] == "knob":
        dpx = int(round(i["d"] * px))
        return "mk%d" % dpx, [knob(dpx, f / 63) for f in range(64)]
    if i["kind"] == "switch":
        n = len(i["values"])
        if i["orient"] == "h":
            w = int(round((9.6 * (n - 1) + 9.0) * px))
            return "rk%d_%s" % (n, "".join(map(str, i["values"]))), [rocker(w, 22, right=i["values"].index(f) > 0) for f in range(n)]
        return "tg%d_%s" % (n, "".join(map(str, i["values"]))), [toggle(n, i["values"].index(f)) for f in range(n)]
    return None

def walnut(w, h, seed=0):
    """A walnut cheek: warm brown, fine grain along its length."""
    rnd = random.Random(seed)
    im = Image.new("RGBA", (w, h), WALNUT + (255,))
    d = ImageDraw.Draw(im)
    for y in range(0, h, 2):
        c = tuple(max(0, min(255, v + rnd.randint(-16, 10))) for v in WALNUT)
        d.line((0, y, w, y + rnd.randint(-1, 1)), fill=c + (255,))
    d.line((w - 1, 0, w - 1, h), fill=(40, 22, 10, 255))
    return im

def strip_art(items, w, h, px, geo):
    """The bottom row as the cabinet's console strip: black, an aluminium rail along the top, walnut ends; its printing from
    core/tools/cardlib.py STRIP (mm from the row's top left); wells for the rack bar and its arrows."""
    im = panel(w, h, 7)
    d = ImageDraw.Draw(im)
    d.rectangle((0, 0, w, 3), fill=RAIL + (255,))
    d.line((0, 4, w, 4), fill=(70, 70, 72))
    im.alpha_composite(walnut(16, h, 1), (0, 0))
    im.alpha_composite(walnut(16, h, 2).transpose(Image.FLIP_LEFT_RIGHT), (w - 16, 0))
    x0, y0, x1, y1 = geo["bar"]
    d.rounded_rectangle((x0, y0, x1, y1), 3, fill=(4, 4, 4, 255), outline=(80, 80, 82, 255))
    mm = lambda v: v * px
    for i in items:
        k = i["kind"]
        if k == "jack" and i["name"] != "MONO":
            put(im, jack(int(round(mm(6.4)))), mm(i["x"]), mm(i["y"]))
        elif k == "text":
            text(im, i["text"], mm(i["x"]), mm(i["y"]), mm(i["size"]) * 1.05, "Bold")
        elif k == "line":
            d.line((mm(i["x0"]), mm(i["y0"]), mm(i["x1"]), mm(i["y1"])), fill=INK + (200,), width=1)
        elif k == "route":
            pts = [(mm(p[0]), mm(p[1])) for p in i["pts"]]
            d.line(pts, fill=INK + (220,), width=1)
        elif k == "slider" and i.get("horizontal"):
            xa, xb, y = mm(i["x0"]), mm(i["x1"]), mm(i["y"])
            d.rounded_rectangle((xa, y - 3, xb, y + 3), 3, fill=(3, 3, 3, 255), outline=(90, 90, 92, 255))
            for n in range(11):
                xx = mm(i["x0"] + 3.0 + (i["x1"] - i["x0"] - 6.0) * n / 10)
                d.line((xx, y - 13, xx, y - (8 if n % 5 == 0 else 10)), fill=INK + (255,), width=1)
    lx, ly = geo["lamp"]
    d.ellipse((lx - 7, ly - 7, lx + 7, ly + 7), fill=(6, 6, 6, 255), outline=(110, 110, 112, 255))
    return im.convert("RGB")

def blank_art(n, w, h):
    """An empty place: blank panels, one per half unit, with their screws (the cabinet's spare spaces)."""
    im = Image.new("RGBA", (w, h), (0, 0, 0, 255))
    half = w // 2
    s = screw(5)
    for k in range(2):
        p = panel(half, h, 40 + k + 2 * ("blank", "blank1", "blank2").index(n))
        for x, y in ((8, 8), (half - 18, 8), (8, h - 18), (half - 18, h - 18)):
            p.alpha_composite(s, (x, y))
        text(p, "+ ADD", half / 2, 24, 14, "Bold", fill=ORANGE)     # (the top of a place opens the picker)
        im.alpha_composite(p, (k * half, 0))
    return im

def picker_tile(size, name, descr, units, colour, on):
    """A module's tile in the picker: a small black panel with an aluminium edge, its number and what it is (lit: an orange edge)."""
    w, h = size
    im = panel(w, h, sum(map(ord, name)))
    d = ImageDraw.Draw(im)
    d.rectangle((0, 0, w - 1, h - 1), outline=(ORANGE if on else RAIL) + (255,), width=3 if on else 2)
    if colour:                                      # the module type's colour: a small square in the top right corner
        d.rectangle((w - 22, 8, w - 10, 20), fill=tuple(colour) + (255,), outline=(0, 0, 0, 255))
    text(im, name, 18, h * 0.40, 34, "Bold", "lm")
    size_ = 15
    while size_ > 10 and font(size_, "Medium").getlength(descr) > w - 36:
        size_ -= 1
    text(im, descr, 18, h * 0.76, size_, "Medium", "lm")
    if units:
        text(im, units, w - 16, h * 0.76, 12, "Medium", "rm", fill=(170, 170, 166))
    return im

if __name__ == "__main__":
    print(__doc__)
