"""The SD88ME sand mark and a family's sigil on every module card (brand/: from the SD88ME asset pack, free for SD88ME plugins; see
brand/LICENSE-SD88ME.md). Sigils are Lissajous figures drawn as the asset pack's are (x = 50 + 40 sin(a t + pi / (a + b + 2)),
y = 50 - 40 sin(b t), cream, a 4 % stroke), each family its own ratio, unused by the pack's plugins (sigils.json).
Where it goes: per family (PLACE): the right end of the heading, or the bottom margin between the screws."""
import math, os
from PIL import Image, ImageDraw

HERE = os.path.dirname(os.path.abspath(__file__))
CREAM = (246, 235, 221)
SIGILS = {"SYS-100M": (1, 7), "900 Series": (2, 7), "ModularMPC": (3, 7)}     # BASICS: the mark only (the user's choice)

def sigil(a, b, px, colour=CREAM, ss=4):
    n = px * ss
    im = Image.new("RGBA", (n, n), (0, 0, 0, 0))
    ph = math.pi / (a + b + 2)
    pts = []
    for k in range(721):
        t = 2 * math.pi * k / 720
        pts.append(((50 + 40 * math.sin(a * t + ph)) * n / 100, (50 - 40 * math.sin(b * t)) * n / 100))
    ImageDraw.Draw(im).line(pts, fill=colour + (255,), width=max(1, int(n * 0.045)), joint="curve")
    return im.resize((px, px), Image.LANCZOS)

_marks = {}
def mark(h=22, alpha=0.8):
    """The SD88ME sand mark (the four rings, dense sand: brand/mark-large-cream.svg), h px tall, printed a little faint (as Jupe-6)."""
    if h not in _marks:
        import cairosvg, io
        png = cairosvg.svg2png(url=os.path.join(HERE, "brand", "mark-large-cream.svg"), output_height=h * 4)
        im = Image.open(io.BytesIO(png)).convert("RGBA")
        im = im.resize((max(1, im.width // 4), h), Image.LANCZOS)
        im.putalpha(im.getchannel("A").point(lambda v: int(v * alpha)))
        _marks[h] = im
    return _marks[h]

def lockup(family, h=24, gap=7):
    """The mark, a thin divider and the family's sigil (the mark alone for a family without one)."""
    m = mark(h)
    ab = SIGILS.get(family)
    if not ab:
        return m
    s = sigil(ab[0], ab[1], h - 2)
    s.putalpha(s.getchannel("A").point(lambda v: int(v * 0.85)))
    im = Image.new("RGBA", (m.width + 2 * gap + 1 + s.width, h), (0, 0, 0, 0))
    im.alpha_composite(m, (0, 0))
    ImageDraw.Draw(im).line((m.width + gap, 3, m.width + gap, h - 4), fill=CREAM + (130,), width=1)
    im.alpha_composite(s, (m.width + 2 * gap + 1, 1))
    return im

PLACE = {"SYS-100M": "head", "BASICS": "none", "ModularMPC": "bottom", "900 Series": "none", "200 SERIES": "none", "SD88ME": "none"}   # BASICS: none (the user's call)   # the 900 Series' own cards draw it themselves (sys-55/tools/moog_look.py)

def stamp(im, family, px, head_y=28, margin=40):
    """Puts the lockup on a card image (skin px) and returns it (RGBA)."""
    im = im.convert("RGBA")
    w, h = im.size
    where = PLACE.get(family, "bottom")
    if where == "none":
        return im
    lk = lockup(family)
    if where == "bottom":
        im.alpha_composite(lk, (int((w - lk.width) / 2), int(h - 8 - lk.height)))
    elif lk.width <= w - 2 * margin - 120:           # the heading's right end, clear of its name and description
        im.alpha_composite(lk, (int(w - margin - lk.width), int(head_y - lk.height / 2)))
    else:                                            # a narrow card: the sigil alone, under the heading's rule at the right
        ab = SIGILS.get(family)
        s = sigil(ab[0], ab[1], 15) if ab else mark(16)
        im.alpha_composite(s, (int(w - 20 - s.width), 52))
    return im
