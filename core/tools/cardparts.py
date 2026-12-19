"""Moving parts a card can ask for by a flag, drawn from a palette: any pack may use them, in its own colours and type.

  lit knob     K(...) with lit=True       the knob's 64 frames carry every option's name round it; the chosen one sits in an accent pill
  push key     W_(...) with btn=True      a two-state key with its name on the cap (charcoal raised / accent pressed); tap=True makes it a tap-key
  gate cap     W_(...) with within=<knob> a small two-state cap set in a knob's centre
  ring lamp    L(...)  with art="ring"    a lamp drawn as a ring round a knob (two frames)
  pad          W_(...) two states         a ring that fills when on

items.py has the short forms (KL, KEY, CAP, RING). A pack's tools/pack.py hands the work to a Parts of its own palette:

    from cardparts import Parts, Palette
    PARTS = Parts(Palette(ink=(23, 20, 15), accent=(255, 90, 26)), put=my_put, width=my_width)     # (put and width: the pack's own type, optional)
    def moving_frames(t, i, px): return PARTS.moving(i, px)
    def lamp_strip(t, i): return PARTS.lamp_strip(i)

A pack that defines neither gets DEFAULT (a neutral dark look in the plugin's own type) from make_skin for any item that carries a flag."""
import math, os, random
from PIL import Image, ImageDraw, ImageFilter, ImageFont

FRAMES = 64

class Palette:
    def __init__(self, ink=(28, 28, 30), accent=(255, 160, 30), deep=None, glow=None, rim=(74, 66, 58), key_off=(74, 70, 65), key_text=(232, 226, 214), on_text=(40, 20, 8)):
        self.ink, self.accent = ink, accent
        self.deep = deep or tuple(int(v * 0.88) for v in accent)
        self.glow = glow or tuple(min(255, int(v + (255 - v) * 0.55)) for v in accent)
        self.rim, self.key_off, self.key_text, self.on_text = rim, key_off, key_text, on_text

def arc(deg):
    return math.radians(deg)

def _plain_text(px):
    """put(d, s, x, y, cap, kind, fill, anchor) and width(s, kind, cap, space): the plugin's own bold sans."""
    from draw import FONT
    fonts = {}
    def font(cap):
        k = round(cap * 4)
        if k not in fonts:
            fonts[k] = ImageFont.truetype(FONT, max(6, int(round(cap / 0.72))))
        return fonts[k]
    def width(s, kind, cap, space=0.0):
        return font(cap).getlength(s) + space * cap * max(0, len(s) - 1)
    def put(d, s, x, y, cap, kind, fill, anchor="m", space=0.0):
        w = width(s, kind, cap, space); xx = x - (w / 2 if anchor == "m" else w if anchor == "r" else 0)
        d.text((xx, y + cap / 2), s, font=font(cap), fill=fill, anchor="ls")
        return w
    return put, width

class Parts:
    def __init__(self, palette=None, put=None, width=None, px=4.6):
        self.p = palette or Palette()
        self.px = px
        if put is None:
            put, width = _plain_text(px)
        self.put, self.width = put, width
        self._cache = {}

    def disc(self, d, x, y, r, fill=None, outline=None, width=1):
        d.ellipse((x - r, y - r, x + r, y + r), fill=fill, outline=outline, width=width)

    def lit_radius(self, dmm, m, q=0):
        """mm to the name of option q: one ring, or (many names) two, every other one outside."""
        return dmm / 2 + (4.2 if m <= 12 else 5.6 + (3.0 if q % 2 else 0.0))

    def knob_frames(self, dmm, marks=None):
        PX, p, S = self.px, self.p, 4
        ext = dmm + 3.0 if not marks else 2 * (self.lit_radius(dmm, len(marks), 1) + 2.0); F = int(round(ext * PX / 2)) * 2; frames = []
        for f in range(FRAMES):
            a = arc(-135 + 270 * f / (FRAMES - 1)); big = F * S; c = big / 2; r = dmm * PX * S / 2
            sh = Image.new("RGBA", (big, big), (0, 0, 0, 0)); ImageDraw.Draw(sh).ellipse((c - r, c - r + 0.35 * PX * S, c + r, c + r + 0.35 * PX * S), fill=(0, 0, 0, 90))
            im = Image.new("RGBA", (big, big), (0, 0, 0, 0)); im.alpha_composite(sh.filter(ImageFilter.GaussianBlur(0.5 * PX * S)))
            d = ImageDraw.Draw(im)
            for n in range(int(r), 0, -1):                                     # the cap, lighter toward the top left
                t = 1 - n / r; shade = tuple(int(v + 22 * t) for v in p.ink)
                d.ellipse((c - n - 0.04 * r * t * 3, c - n - 0.05 * r * t * 3, c + n - 0.04 * r * t * 3, c + n - 0.05 * r * t * 3), fill=shade + (255,))
            d.ellipse((c - r, c - r, c + r, c + r), outline=p.rim + (255,), width=max(1, int(0.18 * PX * S)))
            x0, y0, x1, y1 = c + 0.30 * r * math.sin(a), c - 0.30 * r * math.cos(a), c + 0.88 * r * math.sin(a), c - 0.88 * r * math.cos(a)
            d.line((x0, y0, x1, y1), fill=p.accent + (255,), width=max(2, int(0.62 * PX * S)))
            self.disc(d, x1, y1, 0.31 * PX * S, fill=p.accent + (255,))
            if marks:                                                          # the names round it, the chosen one lit
                m = len(marks); on = int(round(f * (m - 1) / (FRAMES - 1)))
                for q, name in enumerate(marks):
                    aq = arc(-135 + 270 * q / (m - 1)); R = self.lit_radius(dmm, m, q) * PX * S; xq, yq = c + R * math.sin(aq), c - R * math.cos(aq)
                    if q == on:
                        hw = self.width(name, "mono", 1.55 * PX * S) / 2 + 0.9 * PX * S; hh = 1.7 * PX * S
                        d.rounded_rectangle((xq - hw, yq - hh, xq + hw, yq + hh), radius=hh, fill=p.accent + (255,))
                    self.put(d, name, xq, yq, 1.55 * PX * S, "mono", p.ink if q != on else (255, 255, 255))
            frames.append(im.resize((F, F), Image.LANCZOS))
        return frames

    def pad_frames(self):
        PX, p, S = self.px, self.p, 4
        F = int(round(9.6 * PX / 2)) * 2; out = []
        for on in (0, 1):
            big = F * S; c = big / 2; r = 3.0 * PX * S; im = Image.new("RGBA", (big, big), (0, 0, 0, 0)); d = ImageDraw.Draw(im)
            if on:                                                           # sand settled into a ring, lit
                glow = Image.new("RGBA", (big, big), (0, 0, 0, 0)); ImageDraw.Draw(glow).ellipse((c - r * 1.12, c - r * 1.12, c + r * 1.12, c + r * 1.12), fill=p.accent + (110,))
                im.alpha_composite(glow.filter(ImageFilter.GaussianBlur(0.55 * PX * S)))
                d.ellipse((c - r, c - r, c + r, c + r), fill=p.glow + (95,))
                d.ellipse((c - r, c - r, c + r, c + r), outline=p.accent + (255,), width=max(3, int(0.75 * PX * S)))
                d.ellipse((c - r, c - r, c + r, c + r), outline=p.deep + (255,), width=max(2, int(0.2 * PX * S)))
                rnd = random.Random(88)
                for _ in range(46):                                         # grains thrown out of the ring
                    a = rnd.uniform(0, 2 * math.pi); q = r * rnd.uniform(1.06, 1.28); self.disc(d, c + q * math.cos(a), c + q * math.sin(a), rnd.uniform(0.07, 0.17) * PX * S, fill=p.glow + (210,))
            else:                                                            # nothing settled: a thin ring
                d.ellipse((c - r, c - r, c + r, c + r), outline=p.ink + (200,), width=max(2, int(0.24 * PX * S)))
            out.append(im.resize((F, F), Image.LANCZOS))
        return out

    RING_R = 6.5                                                            # mm: the lit ring round a knob (a lamp cell is 64 px, 13.9 mm)

    def lamp_ring(self, key="ring"):
        """A lamp as a ring round its knob: (key, a strip of two 64 x 64 px frames: nothing, lit)."""
        PX, p, S, N = self.px, self.p, 4, 64; out = []
        for on in (0, 1):
            big = N * S; c = big / 2; r = self.RING_R * PX * S; im = Image.new("RGBA", (big, big), (0, 0, 0, 0))
            if on:
                glow = Image.new("RGBA", (big, big), (0, 0, 0, 0)); ImageDraw.Draw(glow).ellipse((c - r, c - r, c + r, c + r), outline=p.accent + (150,), width=int(1.4 * PX * S))
                im.alpha_composite(glow.filter(ImageFilter.GaussianBlur(0.5 * PX * S)))
                d = ImageDraw.Draw(im)
                d.ellipse((c - r, c - r, c + r, c + r), outline=p.accent + (255,), width=max(3, int(0.75 * PX * S)))
                d.ellipse((c - r, c - r, c + r, c + r), outline=p.glow + (230,), width=max(2, int(0.25 * PX * S)))
            out.append(im.resize((N, N), Image.LANCZOS))
        strip = Image.new("RGBA", (N, 2 * N), (0, 0, 0, 0))
        for n, f in enumerate(out): strip.alpha_composite(f, (0, n * N))
        return key, strip

    def cap_frames(self):
        """The gate switch set into a knob's centre: a small cap, dark when off and lit when on."""
        PX, p, S = self.px, self.p, 4
        F = int(round(7.4 * PX / 2)) * 2; out = []
        for on in (0, 1):
            big = F * S; c = big / 2; r = 2.5 * PX * S; im = Image.new("RGBA", (big, big), (0, 0, 0, 0)); d = ImageDraw.Draw(im)
            if on:
                glow = Image.new("RGBA", (big, big), (0, 0, 0, 0)); ImageDraw.Draw(glow).ellipse((c - r * 1.15, c - r * 1.15, c + r * 1.15, c + r * 1.15), fill=p.accent + (120,))
                im.alpha_composite(glow.filter(ImageFilter.GaussianBlur(0.5 * PX * S)))
                d.ellipse((c - r, c - r, c + r, c + r), fill=p.accent + (255,)); d.ellipse((c - r, c - r, c + r, c + r), outline=p.deep + (255,), width=max(2, int(0.2 * PX * S)))
                d.ellipse((c - r * 0.5, c - r * 0.55, c - r * 0.05, c - r * 0.1), fill=p.glow + (230,))
            else:
                d.ellipse((c - r, c - r, c + r, c + r), fill=(52, 46, 40, 255), outline=(96, 88, 78, 255), width=max(2, int(0.22 * PX * S)))
            out.append(im.resize((F, F), Image.LANCZOS))
        return out

    BTN = 7.8                                                                # mm: a push key's cap

    def btn_frames(self, label=""):
        """A push key, two frames (off: raised; on: lit and pressed), its name on the cap."""
        PX, p, S = self.px, self.p, 4
        F = int(round(9.0 * PX / 2)) * 2; out = []
        for on in (0, 1):
            big = F * S; c = big / 2; h = self.BTN * PX * S / 2; rad = 2.0 * PX * S
            im = Image.new("RGBA", (big, big), (0, 0, 0, 0)); d = ImageDraw.Draw(im)
            if on:
                glow = Image.new("RGBA", (big, big), (0, 0, 0, 0)); ImageDraw.Draw(glow).rounded_rectangle((c - h, c - h, c + h, c + h), radius=rad, fill=p.accent + (130,))
                im.alpha_composite(glow.filter(ImageFilter.GaussianBlur(0.7 * PX * S)))
                d.rounded_rectangle((c - h, c - h, c + h, c + h), radius=rad, fill=p.accent + (255,), outline=p.deep + (255,), width=max(2, int(0.25 * PX * S)))
                d.rounded_rectangle((c - h * 0.72, c - h * 0.78, c + h * 0.72, c - h * 0.15), radius=rad * 0.6, fill=p.glow + (120,))
            else:
                d.rounded_rectangle((c - h, c - h + 0.5 * PX * S, c + h, c + h + 0.5 * PX * S), radius=rad, fill=(20, 17, 13, 255))      # the key's side
                d.rounded_rectangle((c - h, c - h, c + h, c + h - 0.5 * PX * S), radius=rad, fill=p.key_off + (255,), outline=(104, 98, 90, 255), width=max(2, int(0.22 * PX * S)))
                d.rounded_rectangle((c - h * 0.8, c - h * 0.82, c + h * 0.8, c - h * 0.3), radius=rad * 0.6, fill=(98, 93, 86, 120))
            if label: self.put(d, label, c, c + (0.1 if on else -0.2) * PX * S, 1.65 * PX * S, "mono", p.on_text if on else p.key_text)
            out.append(im.resize((F, F), Image.LANCZOS))
        return out

    def moving(self, i, px=None):
        """(key, frames) of a flagged control's moving part, centred on the item; None for one that has no flag."""
        c = self._cache
        if i["kind"] == "knob" and i.get("lit"):
            key = "pt_knob_%d_lit%d" % (round(i["d"] * 10), len(i["marks"]))
            if key not in c: c[key] = self.knob_frames(i["d"], i["marks"])
            return key, c[key]
        if i["kind"] == "switch" and i.get("btn"):
            key = "pt_btn_" + "".join(ch if ch.isalnum() else "_" for ch in i["label"])
            if key not in c: c[key] = self.btn_frames(i["label"])
            return key, c[key]
        if i["kind"] == "switch" and i.get("within"):
            if "pt_cap" not in c: c["pt_cap"] = self.cap_frames()
            return "pt_cap", c["pt_cap"]
        return None

    def lamp_strip(self, i):
        return self.lamp_ring("pt_ring") if i.get("art") == "ring" else None

_default = []
def default():
    """The neutral look make_skin uses for a flagged item when the pack draws none."""
    if not _default: _default.append(Parts())
    return _default[0]
