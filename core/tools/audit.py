#!/usr/bin/env python3
"""Clash check of the printed cards: every item's print on its own, against the other items' print and against the room the
physical parts take (nuts, knobs, fader caps, switch slots, LEDs, buttons, screws). Needs build/modules.txt not at all.
    python3 tools/audit.py [outdir] [card ...]      (outdir: also writes audit_<card>.png with the clashes boxed in magenta)"""
import os, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from PIL import Image, ImageChops, ImageDraw, ImageFilter
sys.path[:0] = [os.path.dirname(os.path.abspath(__file__)), os.path.join(os.path.abspath(os.environ.get("PACK", os.getcwd())), "tools")]
import draw, make_skin as M
from cards import CARDS

draw.SS = 2                         # the same drawing, half the supersampling: the masks are at 2x

Z = 2                              # panel_art(ink=True) is at 2x
K = M.PX * Z                       # px per mm in the masks
NEAR = 0.35                        # mm: closer than this counts as touching

def alpha(t, items, units, near=None):
    return M.panel_art(t, items, ink=True, units=units, near=near).split()[-1].point(lambda v: 255 if v > 90 else 0)

def footprint(i, size):
    """The room the physical part takes, or None (make_skin.footprint, as a mask)."""
    f = M.footprint(i)
    if not f: return None
    m = Image.new("L", size, 0); d = ImageDraw.Draw(m)
    if f[0] == "circle": d.ellipse(((f[1] - f[3]) * K, (f[2] - f[3]) * K, (f[1] + f[3]) * K, (f[2] + f[3]) * K), fill=255)
    else: d.rectangle(tuple(v * K for v in f[1:]), fill=255)
    return m

def label(i):
    return "%s %r" % (i["kind"], i.get("name") or i.get("text") or (round(i.get("x0", i.get("pts", [[0]])[0][0]), 1), round(i.get("y0", 0), 1)))

class Mask:
    """A mask kept as its bounding box and the pixels inside it."""
    def __init__(self, im):
        self.box = im.getbbox() if im is not None else None
        self.im = im.crop(self.box) if self.box else None
    def grown(self, r):
        if not self.box: return self
        x0, y0, x1, y1 = self.box
        c = Image.new("L", (x1 - x0 + 2 * r, y1 - y0 + 2 * r), 0); c.paste(self.im, (r, r))
        m = Mask(None); m.box = (x0 - r, y0 - r, x1 + r, y1 + r); m.im = c.filter(ImageFilter.MaxFilter(2 * r + 1)) if r > 0 else c.filter(ImageFilter.MinFilter(1 - 2 * r))
        return m
    def shrunk(self, r):
        if not self.box: return self
        m = Mask(None); m.box = self.box; m.im = self.im
        c = Image.new("L", (self.im.width + 2, self.im.height + 2), 0); c.paste(self.im, (1, 1))
        m.im = c.filter(ImageFilter.MinFilter(2 * r + 1)).crop((1, 1, self.im.width + 1, self.im.height + 1))
        return m

def count(a, b):
    if not a.box or not b.box: return 0, None
    x0, y0, x1, y1 = max(a.box[0], b.box[0]), max(a.box[1], b.box[1]), min(a.box[2], b.box[2]), min(a.box[3], b.box[3])
    if x0 >= x1 or y0 >= y1: return 0, None
    c = ImageChops.multiply(a.im.crop((x0 - a.box[0], y0 - a.box[1], x1 - a.box[0], y1 - a.box[1])),
                            b.im.crop((x0 - b.box[0], y0 - b.box[1], x1 - b.box[0], y1 - b.box[1])))
    box = c.getbbox()
    return (c.histogram()[255], (box[0] + x0, box[1] + y0, box[2] + x0, box[3] + y0)) if box else (0, None)

def audit(t, out=None):
    units, items = CARDS[t]
    W, H = int(units * M.UNIT) * Z, M.CARD_H * Z
    base = alpha(None, [], units)                       # the header rule
    head = alpha(t, [], units)                          # with the card's header text
    ink = []
    for i in items:
        a = ImageChops.subtract(alpha(None, [i], units, CARDS[t][1]), base)
        ink.append(Mask(a))
    ink_head = Mask(ImageChops.subtract(head, base))
    foot = [footprint(i, (W, H)) for i in items]
    foot = [Mask(f) if f is not None else None for f in foot]
    for sx, sy in M.screws(units):
        items_s = dict(kind="screw", name="screw", x=sx, y=sy)
        m = Image.new("L", (W, H), 0); r = 2.9
        ImageDraw.Draw(m).ellipse(((sx - r) * K, (sy - r) * K, (sx + r) * K, (sy + r) * K), fill=255)
        items = items + [items_s]; foot.append(Mask(m)); ink.append(Mask(None))
    items = items + [dict(kind="header", name=t)]; ink.append(ink_head); foot.append(None)
    fat = [a.grown(int(NEAR * K)) for a in ink]
    found = []
    lines = ("route", "frame", "line")
    for a, i in enumerate(items):
        box = ink[a].box
        if box and (box[0] < 6 or box[2] > W - 6 or box[3] > H - 4) and i["kind"] not in lines:
            found.append((999, "EDGE", label(i), "card edge", box))
        for b, j in enumerate(items):
            # print against print
            if b > a and box and ink[b].box and not (i["kind"] in lines and j["kind"] in lines):
                n, where = count(fat[a], ink[b])
                if n > 6:
                    found.append((n, "INK", label(i), label(j), where))
            # print against a part (its own too: a legend under its own knob is lost)
            if box and foot[b] is not None:
                if i["kind"] in lines and j["kind"] in ("jack", "led", "slider", "switch", "knob", "button"):
                    shrink = foot[b].shrunk(int(0.6 * K))      # paths run up to a part
                    n, where = count(ink[a], shrink)
                elif a == b and i["kind"] in ("jack", "led", "button"):
                    n, where = count(ink[a], foot[b])
                elif a == b:
                    continue
                else:
                    n, where = count(ink[a], foot[b])
                if n > 6:
                    found.append((n, "PART", label(i), label(j), where))
    # parts against parts
    for a in range(len(items)):
        for b in range(a + 1, len(items)):
            if foot[a] is not None and foot[b] is not None:
                ka, kb = items[a].get("kind"), items[b].get("kind")
                if {ka, kb} == {"led", "switch"} and (items[a]["x"], items[a]["y"]) == (items[b]["x"], items[b]["y"]):
                    continue                                    # a lamp in the middle of its own pad (a lit pad)
                if items[a].get("within") == items[b].get("name") or items[b].get("within") == items[a].get("name"):
                    continue                                    # a part set into another on purpose (a switch in a knob's centre)
                if items[a].get("art") == "ring" or items[b].get("art") == "ring":
                    continue                                    # a lamp that draws a ring round its knob
                n, where = count(foot[a], foot[b])
                if n > 6:
                    found.append((n, "PARTS", label(items[a]), label(items[b]), where))
    if out and found:
        im = M.panel_art(t, CARDS[t][1], units=units).resize((W, H), Image.LANCZOS)
        d = ImageDraw.Draw(im)
        for k, f in enumerate(found):
            x0, y0, x1, y1 = f[4]
            d.rectangle((x0 - 4, y0 - 4, x1 + 4, y1 + 4), outline=(255, 0, 255), width=2)
            d.text((x1 + 5, y0 - 6), str(k), fill=(255, 120, 255))
        im.save(os.path.join(out, "audit_%s.png" % t))
    return found

if __name__ == "__main__":
    out = sys.argv[1] if len(sys.argv) > 1 else None
    if out: os.makedirs(out, exist_ok=True)
    total = 0
    for t in (sys.argv[2:] or list(CARDS)):
        f = audit(t, out)
        total += len(f)
        for k, (n, kind, a, b, w) in enumerate(f):
            print("%-7s #%-3d %-5s %-40s x %-40s %5d px at %.0f,%.0f mm" % (t, k, kind, a, b, n, (w[0] + w[2]) / 2 / K, (w[1] + w[3]) / 2 / K))
    print("clashes:", total)
