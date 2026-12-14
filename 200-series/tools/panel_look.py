#!/usr/bin/env python3
"""The 200 SERIES' look: brushed aluminium panels with a blue print, after the 1970s west-coast studio modules. The 207 is the template for
the whole series: its blue, its rules between sections, its slanted legends, nickel jacks, and lever and cap colours.
The plates and every part are rendered in Blender (tools/blender/panel.py, from the layouts in tools/cards.py) and kept small in art/.
This file draws the printing, writes Blender's job, trims the renders to size, and hands the pictures to the skin tool (tools/pack.py).
No photograph and no maker's name is used.
    panel_look.py job DIR | finish DIR      (tools/blender/render.sh runs both)"""
import hashlib, json, math, os, sys
from PIL import Image, ImageChops, ImageDraw, ImageFont

HERE = os.path.dirname(os.path.abspath(__file__))
ART = os.path.join(HERE, "..", "art")
import items                                                           # (the project's core/tools, wherever this pack's folder is)
FONTS = os.path.join(os.path.dirname(os.path.abspath(items.__file__)), "fonts")     # (SIL OFL: the licences are beside them)
CONDENSED, WIDE = os.path.join(FONTS, "RobotoCondensed-Bold.ttf"), os.path.join(FONTS, "LiberationSans-Bold.ttf")
Z = 4                                                                  # the renders' scale over the skin's pixels
INK = (12, 108, 212)                                                  # the series' one print colour: the 207 is the template for every card
FRAMES = 64
SCREWS = {"205 MATRIX MIXER": [(20.5, 45.65), (58.5, 45.65), (20.5, 82.65), (58.5, 82.65)], "207 MIXER": [(34.6, 32.2), (69.7, 32.2)],
          "292 LOPASS GATE": [(65.6, 44.0), (6.6, 87.0)],
          "281 QUAD FUNCTION": [(39.1, 46.6), (23.6, 118.0)],
          "259 COMPLEX OSC": [(19.0, 111.0), (89.0, 111.0)],
          "266 UNCERTAINTY": [(55.0, 40.4), (40.0, 92.4)],
          "284 QUAD ENVELOPE": [(13.8, 19.5), (65.0, 120.0)],
          "291 DUAL FILTER": [(4.4, 50.0), (65.4, 42.8), (4.4, 104.8), (65.4, 97.6)],
          "258 DUAL OSC": [(4.2, 32.8), (65.4, 40.0), (4.2, 87.6), (65.4, 94.8)]}

def slug(t):
    return "card_" + t.split()[0]

# ---- the printing -------------------------------------------------------------------------------------------------------------------
_fonts = {}
def font(path, px):
    key = (path, round(px))
    if key not in _fonts: _fonts[key] = ImageFont.truetype(path, max(6, int(round(px))))
    return _fonts[key]

def text(im, s, x, y, cap, colour, anchor="m", space=0.07, slant=0.19, path=CONDENSED):
    """A legend whose capitals are `cap` pixels high, centred on (x, y) (or from x: anchor l / r), slanted, letter-spaced."""
    f = font(path, cap / 0.711); sp = space * cap / 0.711
    adv = [f.getlength(c) + sp for c in s]; width = sum(adv) - sp; pad = int(cap)
    layer = Image.new("L", (int(width) + 2 * pad, int(cap * 2.4)), 0); d = ImageDraw.Draw(layer); xx, base = pad, layer.height / 2 + cap / 2
    for c, a in zip(s, adv): d.text((xx, base), c, font=f, fill=255, anchor="ls"); xx += a
    if slant: layer = layer.transform(layer.size, Image.AFFINE, (1, slant, -slant * layer.height / 2, 0, 1, 0), Image.BICUBIC)
    ox = {"l": 0, "r": -width, "m": -width / 2}[anchor] - pad
    c = Image.new("RGBA", layer.size, colour + (255,)); c.putalpha(layer); im.alpha_composite(c, (max(0, int(round(x + ox))), max(0, int(round(y - layer.height / 2)))))
    return width

def printing(t, items, w, h, k):
    """What is printed on a card, transparent elsewhere, at k pixels to the mm."""
    col = INK; im = Image.new("RGBA", (w, h), col + (0,)); d = ImageDraw.Draw(im); full = col + (255,)
    line = lambda x0, y0, x1, y1, wd=0.5: d.line((x0 * k, y0 * k, x1 * k, y1 * k), fill=full, width=max(1, int(round(wd * k))))
    for i in items:
        if i["kind"] == "line":
            line(i["x0"], i["y0"], i["x1"], i["y1"], 0.38 if i.get("arrow") else 0.5)
            if i.get("arrow"):
                s = 1 if i["x1"] > i["x0"] else -1; x, y = i["x1"], i["y1"]
                d.polygon([((x + s * 0.6) * k, y * k), ((x - s * 2.2) * k, (y - 1.0) * k), ((x - s * 2.2) * k, (y + 1.0) * k)], fill=full)
        elif i["kind"] == "text" and i.get("pill"):                                  # the title: upright capitals, widely spaced
            num, _, name = i["text"].partition(" ")
            narrow = w / k < 80                                                  # (a one-unit panel: tighter, between the screw holes)
            text(im, "%s  MODEL %s" % (name, num), i["x"] * k, i["y"] * k, (1.6 if narrow else 1.75) * k, col, space=0.08 if narrow else (0.10 if len(name) > 30 else 0.30), slant=0, path=WIDE)
        elif i["kind"] == "text":
            s = i["text"].lower() if i.get("case") == "lower" else i["text"].replace(" ", "  ")
            text(im, s, i["x"] * k, i["y"] * k, i["size"] * 0.80 * k, col, {"c": "m"}.get(i["align"], i["align"]), space=0.10)
    f = sorted((i for i in items if i["kind"] == "slider"), key=lambda i: i["x"])
    if f:                                                                             # the faders' scale: lines from slot to slot, the numbers in the middle
        y0, y1 = f[0]["y0"] + 3.0, f[0]["y1"] - 3.0; half = len(f) // 2; mid = (f[half - 1]["x"] + f[half]["x"]) / 2
        for n in range(11):
            y = y1 + (y0 - y1) * n / 10; even = n % 2 == 0
            for a, b in zip(f, f[1:]):
                if a is f[half - 1]: continue
                line(a["x"] + 1.9, y, b["x"] - 1.9, y, 0.34 if even else 0.22)
            line(f[half - 1]["x"] + 1.9, y, mid - (4.0 if even else 3.0), y, 0.34 if even else 0.22)
            line(mid + (4.0 if even else 3.0), y, f[half]["x"] - 1.9, y, 0.34 if even else 0.22)
            if even: text(im, str(n), mid * k, y * k, 2.1 * k, col, space=0.02)
    return im

# ---- Blender's job, and its pictures made small ---------------------------------------------------------------------------------------
def part_of(i):
    """The rendered part a control uses: (name, what Blender needs), or None."""
    if i["kind"] == "knob": return dict(name="knob_%s" % i["style"], kind="knob", style=i["style"], d=i["d"], w=i["d"] + 4.0, h=i["d"] + 4.0, frames=FRAMES)
    if i["kind"] == "switch": n = len(i["values"]); return dict(name="toggle_%s%s" % (i["colour"], "" if n == 2 else n), kind="toggle", style=i["colour"], w=7.6, h=9.4, frames=n)
    if i["kind"] == "slider": return dict(name="bead_blue", kind="bead", style="blue", w=8.0, h=9.0, frames=1)
    return None

def _cards():
    from cards import CARDS
    return CARDS

def stamp(t):
    """What a card's picture was made from: its layout, its print and its screws."""
    units, items = _cards()[t]
    return hashlib.sha256(json.dumps([units, items, SCREWS[t], INK], sort_keys=True).encode()).hexdigest()[:16]

def job(out):
    from cardlib import PX, UNIT_PX, CARD_H_PX
    k = PX * Z; cards, parts = [], {}
    for t, (units, items) in _cards().items():
        w, h = int(round(units * UNIT_PX)), CARD_H_PX
        printing(t, items, w * Z, h * Z, k).save(os.path.join(out, "ink_%s.png" % slug(t)))
        W = w / PX; H = h / PX
        cards.append(dict(name=slug(t), w=W, h=H, ink="ink_%s.png" % slug(t), items=[i for i in items if i["kind"] in ("jack", "led", "slider")],
                          screws=SCREWS[t], holes=[(9.0, 5.4), (W - 9.0, 5.4)]))
        for i in items:
            p = part_of(i)
            if p:      # whole pixels at the skin's size, so a part sits square on the grid
                p["w"], p["h"] = (2 * round(v * PX / 2) / PX for v in (p["w"], p["h"])); parts[p["name"]] = p
    json.dump(dict(px=k, cards=cards, parts=list(parts.values())), open(os.path.join(out, "job.json"), "w"), indent=1)

def unveil(im, floor=9):
    """The faint veil the shadow catcher leaves over a part's whole frame is taken off, and the shadow fades out before the edge."""
    r, g, b, a = im.convert("RGBA").split(); w, h = im.size
    a = a.point(lambda v: 0 if v <= floor else int((v - floor) * 255 / (255 - floor)))
    fade = Image.new("L", (w, h), 0); d = ImageDraw.Draw(fade); n = max(2, w // 14)
    for q in range(n + 1): d.rectangle((q, q, w - 1 - q, h - 1 - q), fill=int(255 * q / n))
    return Image.merge("RGBA", (r, g, b, Image.composite(a, ImageChops.multiply(a, fade), a.point(lambda v: 255 if v > 200 else 0))))

def small(im):
    """Scaled down with its colour weighted by its alpha (no dark fringe)."""
    return im.convert("RGBa").resize((im.width // Z, im.height // Z), Image.LANCZOS).convert("RGBA")

def finish(out):
    """Takes in what was rendered; a card or part left out of this run keeps its picture (and its old stamp)."""
    os.makedirs(ART, exist_ok=True); j = json.load(open(os.path.join(out, "job.json"))); record = os.path.join(ART, "made_from.json")
    made = json.load(open(record)) if os.path.exists(record) else {}
    for t in _cards():
        src = os.path.join(out, slug(t) + ".png")
        if not os.path.exists(src): continue
        im = Image.open(src).convert("RGB")
        im.resize((im.width // Z, im.height // Z), Image.LANCZOS).save(os.path.join(ART, slug(t) + ".png"), optimize=True); made[t] = stamp(t)
    for p in j["parts"]:
        files = [os.path.join(out, "%s_%02d.png" % (p["name"], f)) for f in range(p["frames"])]
        if not all(map(os.path.exists, files)): continue
        fr = [small(unveil(Image.open(f))) for f in files]
        s = Image.new("RGBA", (fr[0].width, fr[0].height * len(fr)), (0, 0, 0, 0))
        for n, f in enumerate(fr): s.paste(f, (0, n * f.height))
        s.save(os.path.join(ART, p["name"] + ".png"), optimize=True)
    json.dump({t: made[t] for t in _cards() if t in made}, open(record, "w"), indent=1)
    print("art:", ", ".join(sorted(os.listdir(ART))))

# ---- what the skin tool asks for --------------------------------------------------------------------------------------------------------
_strips = {}
def strip(p):
    if p["name"] not in _strips:
        s = Image.open(os.path.join(ART, p["name"] + ".png")).convert("RGBA"); h = s.height // p["frames"]
        _strips[p["name"]] = [s.crop((0, n * h, s.width, (n + 1) * h)) for n in range(p["frames"])]
    return _strips[p["name"]]

def card(t):
    if json.load(open(os.path.join(ART, "made_from.json"))).get(t) != stamp(t):
        sys.exit("200-series: the layout of %s changed after its picture was rendered: run tools/blender/render.sh" % t)
    return Image.open(os.path.join(ART, slug(t) + ".png")).convert("RGB")

def print_map(t):
    """The card with all that is darker than its bare metal (print, jacks, slots) white, and the metal black."""
    grey = card(t).convert("L"); seen = 0
    for shade, n in enumerate(grey.histogram()):
        seen += n
        if seen * 2 >= grey.width * grey.height: break
    return grey.point(lambda v: 255 if v < shade - 45 else 0).convert("RGB")

def moving(i, px):
    """(key, frames) of a control's moving part, centred on the item."""
    p = part_of(i)
    if not p: return None
    fr = strip(p)
    if i["kind"] == "slider":                                                          # the bead at 64 places from the "0" line to the "10" line
        track = int(round((i["y1"] - i["y0"] - 6.0) * px)); b = fr[0]; out = []
        for f in range(FRAMES):
            im = Image.new("RGBA", (b.width, track + b.height), (0, 0, 0, 0)); im.paste(b, (0, int(round(track * (1 - f / (FRAMES - 1)))))); out.append(im)
        return "%s_%d" % (p["name"], track), out
    return p["name"], fr                                                               # (a switch's frames are its values: 0 down, 1 up)

def picker_tile(size, name, descr, units, colour, on):
    """A module's tile in the picker: a piece of its panel with its name and what it is (lit: a blue edge)."""
    w, h = size; col = INK
    face = Image.open(os.path.join(ART, slug(name) + ".png")).convert("RGBA") if name in _cards() else Image.new("RGBA", size, (200, 202, 206, 255))
    im = Image.new("RGBA", size, (206, 208, 211, 255))
    if name in _cards(): im.paste(face.crop((2, 2, 30, 34)).resize((1, h), Image.BOX).resize(size), (0, 0))
    d = ImageDraw.Draw(im); d.line((0, h * 0.60, w, h * 0.60), fill=col + (255,), width=2)
    d.rectangle((0, 0, w - 1, h - 1), outline=(col if on else (120, 126, 134)) + (255,), width=4 if on else 2)
    def fit(s, y, cap, lo, colour):
        while cap > lo and sum(font(CONDENSED, cap / 0.711).getlength(c) + 0.1 * cap / 0.711 for c in s) > w - 48: cap -= 0.5
        text(im, s, w / 2, y, cap, colour, space=0.10)
    fit(name, h * 0.32, 21, 10, col); fit(descr, h * 0.73, 10, 7, col)
    if units: fit(units, h * 0.89, 8, 7, (70, 80, 100))
    return im

if __name__ == "__main__":
    {"job": job, "finish": finish}[sys.argv[1]](sys.argv[2])
