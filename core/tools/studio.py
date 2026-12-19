"""The "studio" theme (pack.py THEME = "studio"; ModularMPC): the rack's own parts in near-black with a crimson accent, Titillium
Web (SIL OFL) and a colour per module type. Module cards keep their packs' styles. Empty slots keep the rendered case, its inside
thrown out of focus; the bottom row is rendered by Blender (blender/centum.py) from the same printed layer, in this finish."""
import contextlib, math, os
from PIL import Image, ImageChops, ImageDraw, ImageEnhance, ImageFilter
import draw

BG, PANEL, RAISED, LINE = (30, 29, 30), (41, 40, 42), (55, 54, 58), (74, 73, 78)
TEXT, MUTED, ACCENT, WELL = (255, 255, 255), (140, 139, 143), (211, 17, 69), (17, 16, 18)
TYPE = {"oscillators": (242, 194, 48), "filters": (79, 195, 107), "amplifiers": (74, 155, 232), "envelopes": (240, 138, 52),
        "modulators": (168, 120, 224), "utilities": (154, 160, 168), "sequencers": (232, 110, 168), "effects": (53, 198, 208)}
FONTS = os.path.join(os.path.dirname(os.path.abspath(__file__)), "fonts")
FACE = "TitilliumWeb-%s.ttf"            # a pack may swap the palette and face (pack.py THEME_PALETTE; SYS-55: black, orange, Roboto Condensed)

@contextlib.contextmanager
def type_face(weight="Bold"):
    """draw.text and friends in Titillium Web for a while."""
    old, cache = draw.FONT, draw._fonts
    draw.FONT, draw._fonts = os.path.join(FONTS, FACE % weight), {}
    try:
        yield
    finally:
        draw.FONT, draw._fonts = old, cache

def say(im, text, x, y, size, colour=TEXT, align="c", weight="Bold"):
    with type_face(weight):
        # (Titillium sits lower than the 100M face that draw.text centres)
        draw.text(im, text, x, y - size * 0.10, size, align=align, colour=colour, squeeze=0.96)

def lit(c, k):
    return tuple(max(0, min(255, int(v * k))) for v in c)

def slab(w, h, face, r, down=False, ss=4):
    """A raised key (or pressed): a soft shadow under it, a face a little lighter at the top, a thin lit edge."""
    im = Image.new("RGBA", (w * ss, h * ss), (0, 0, 0, 0))
    shadow = Image.new("RGBA", im.size, (0, 0, 0, 0))
    ImageDraw.Draw(shadow).rounded_rectangle((3 * ss, 5 * ss, (w - 3) * ss, (h - 1) * ss), r * ss, fill=(0, 0, 0, 170))
    im.alpha_composite(shadow.filter(ImageFilter.GaussianBlur((1.0 if down else 2.0) * ss)))
    box = (3 * ss, (3 if down else 2) * ss, (w - 3) * ss, (h - (3 if down else 4)) * ss)
    grad = Image.linear_gradient("L").resize(im.size)
    top, bottom = lit(face, 0.92 if down else 1.14), lit(face, 1.04 if down else 0.90)
    body = Image.composite(Image.new("RGB", im.size, bottom), Image.new("RGB", im.size, top), grad).convert("RGBA")
    mask = Image.new("L", im.size, 0)
    ImageDraw.Draw(mask).rounded_rectangle(box, r * ss, fill=255)
    im.paste(body, (0, 0), mask)
    d = ImageDraw.Draw(im)
    d.rounded_rectangle(box, r * ss, outline=(8, 8, 9, 255), width=ss)
    d.line((box[0] + r * ss, box[1] + ss * 3 // 2, box[2] - r * ss, box[1] + ss * 3 // 2), fill=(255, 255, 255, 25 if down else 60), width=ss)
    return im.resize((w, h), Image.LANCZOS)

def cap(kind, w, h, text, down, red, size):
    """A push button with its legend. Pressed (or lit) ones are crimson; a tile is a flat plate."""
    tile = kind == "tile"
    face = ACCENT if down else lit(ACCENT, 0.72) if red else PANEL if tile else RAISED
    im = slab(w, h, face, 8 if tile else 6, down)
    if text:
        s = 4
        t = Image.new("RGBA", (w * s, h * s), (0, 0, 0, 0))
        size = size or (30 if kind.startswith("key") and len(text) == 1 else min(21, int(h * 0.40)))
        with type_face():
            while size > 9 and draw.width(text, size * 1.12, 0.96) > w - 20:
                size -= 1
        say(t, text, w * s / 2, (h / 2 - 1 + (1 if down else 0)) * s, size * s * 1.12)
        im.alpha_composite(t.resize((w, h), Image.LANCZOS))
    return im

def page(w, h, spec, brand):
    """A flat page (settings, keyboard, picker) from make_skin.ui_panels' description; brand: the plugin's name."""
    s = 3
    im = Image.new("RGBA", (w * s, h * s), BG + (255,))
    d = ImageDraw.Draw(im)
    after = 0                                   # the title starts after the name, however long
    for kind, text, x, y, size, align in spec["texts"]:
        if kind == "brand":
            with type_face():
                after = x + draw.width(text, size * 1.08, 0.96) + 22
        elif kind == "title":
            x = max(x, after)
        if kind == "rule":
            d.line((x * s, y * s, size * s, y * s), fill=LINE + (255,), width=s * 2)
        elif kind == "vline":
            d.line((x * s, y * s, x * s, size * s), fill=LINE + (255,), width=s * 2)
        elif kind == "pill":
            say(im, text, x * s, y * s, size * s * 1.15, ACCENT, align or "c")
        else:
            say(im, text if kind != "title" else text.title(), x * s, y * s, size * s * 1.08,
                ACCENT if kind == "brand" else MUTED if kind == "text" else TEXT, align or "c", "SemiBold" if kind == "text" else "Bold")
    for x, y, ww, hh in spec["windows"]:
        d.rounded_rectangle((x * s, y * s, (x + ww) * s, (y + hh) * s), 5 * s, fill=WELL + (255,), outline=LINE + (255,), width=s)
    for x, y, _ in spec["lamps"]:
        d.ellipse(((x - 7) * s, (y - 7) * s, (x + 7) * s, (y + 7) * s), fill=WELL + (255,), outline=LINE + (255,), width=s)
    return im.resize((w, h), Image.LANCZOS).convert("RGB")

def blank(im):
    """An empty slot: the case's rails stay sharp, what is behind them goes out of focus (more the further from the rails) and a
    little darker; the + ADD MODULE plate on the top rail is the theme's. Blurred over repeated edges, so neighbours still join."""
    w, h = im.size
    pad = 24
    wide = Image.new("RGB", (w + 2 * pad, h))
    wide.paste(im, (pad, 0))
    wide.paste(im.crop((0, 0, 1, h)).resize((pad, h)), (0, 0))
    wide.paste(im.crop((w - 1, 0, w, h)).resize((pad, h)), (w + pad, 0))
    soft = wide.filter(ImageFilter.GaussianBlur(1.4)).crop((pad, 0, pad + w, h))
    deep = wide.filter(ImageFilter.GaussianBlur(3.0)).crop((pad, 0, pad + w, h))
    rail = 46                                   # px: the rails (9.6 mm) and a little of their shadow
    def band(lo, ramp):
        m = Image.new("L", (1, h), 0)
        for y in range(h):
            e = min(y, h - 1 - y)
            m.putpixel((0, y), int(255 * max(0.0, min(1.0, (e - lo) / ramp))))
        return m.resize((w, h))
    behind = Image.composite(deep, soft, band(rail + 20, 80))
    behind = ImageEnhance.Brightness(behind).enhance(0.84)
    out = Image.composite(behind, im, band(rail - 4, 14))
    s = 4
    pw, ph = 188, 30
    plate = slab(pw, ph, BG, 6, ss=4).resize((pw * s, ph * s), Image.LANCZOS)
    d = ImageDraw.Draw(plate)
    cx, cy = 24 * s, (ph / 2 - 1) * s
    d.rectangle((cx - 7 * s, cy - 1.5 * s, cx + 7 * s, cy + 1.5 * s), fill=ACCENT + (255,))
    d.rectangle((cx - 1.5 * s, cy - 7 * s, cx + 1.5 * s, cy + 7 * s), fill=ACCENT + (255,))
    say(plate, "ADD MODULE", (pw / 2 + 12) * s, cy, 15 * s)
    p = plate.resize((pw, ph), Image.LANCZOS)
    out = out.convert("RGBA")
    out.alpha_composite(p, ((w - pw) // 2, 8))
    return out.convert("RGB")

def missing(w, h):
    s = 3
    im = Image.new("RGBA", (w * s, h * s), BG + (255,))
    d = ImageDraw.Draw(im)
    d.rectangle((0, 0, w * s - 1, h * s - 1), outline=(6, 6, 7, 255), width=2 * s)
    for y in range(40, h - 40, 24):
        for x in (10, w - 12):
            d.rectangle((x * s, y * s, (x + 2) * s, (y + 12) * s), fill=ACCENT + (255,))
    t = Image.new("RGBA", (h * s, w * s), (0, 0, 0, 0))
    say(t, "MISSING MODULE", t.width / 2, t.height / 2, 24 * s)
    t = t.rotate(90, expand=True)
    im.alpha_composite(t)
    return im.resize((w, h), Image.LANCZOS).convert("RGB")

def cell(w, h, bar, name, on, kind):
    """A slot in the rack bar (w x h, its drawn part `bar` wide): a key with the module's type colour at its head; the slots on
    screen are lit and underlined."""
    s = 4
    c = Image.new("RGBA", (w * s, h * s), (0, 0, 0, 0))
    d = ImageDraw.Draw(c)
    x = (w - bar) / 2
    face = (lit(RAISED, 1.45 if on else 1.0)) if name else (lit(PANEL, 1.25) if on else (28, 27, 29))
    d.rounded_rectangle(((x + 1) * s, 1 * s, (x + bar - 1) * s, (h - 6) * s), 3 * s, fill=face + (255,), outline=(6, 6, 7, 255), width=s)
    if name and kind:
        d.rectangle(((x + 3) * s, 3 * s, (x + bar - 3) * s, 7 * s), fill=TYPE[kind] + (255,))
    if on:
        d.rectangle((x * s, (h - 4) * s, (x + bar) * s, h * s), fill=ACCENT + (255,))
    if name:
        v = Image.new("RGBA", ((h - 14) * s, bar * s), (0, 0, 0, 0))
        say(v, name, v.width / 2, v.height / 2, 11.5 * s)
        c.alpha_composite(v.rotate(90, expand=True), (int(x * s), 8 * s))
    return c.resize((w, h), Image.LANCZOS)


# ---- studio cards (a pack's CARD_STYLE = "studio"; BASICS) ---------------------------------------------------------------------
SCREW_R = 1.7                                  # mm: the studio cards' small black screws

def screws(units, W, H, PX):
    """Their places (mm): the four corners."""
    w, h = W / PX, H / PX
    return [(3.3, 6.7), (w - 3.3, 6.7), (3.3, h - 3.3), (w - 3.3, h - 3.3)]

def card(items, units, name, brand, description, colour, ink, W, H, PX, printed=False):
    """A module's card: near-black with its type colour along the top, white Titillium lettering, sockets (outputs on a plate
    of their own), small black screws. ink: only what is printed or fitted, on nothing (make_skin's Q-Link number placing).
    printed: only what is printed, at 2x, as Blender's texture (it makes the sockets, slots and screws itself)."""
    ink = ink or printed
    s = 4
    im = Image.new("RGBA", (W * s, H * s), (0, 0, 0, 0) if ink else PANEL + (255,))
    d = ImageDraw.Draw(im)
    p = lambda mm: mm * PX * s
    if not ink:
        d.rectangle((0, 0, W * s - 1, H * s - 1), outline=(6, 6, 7, 255), width=2 * s)
        d.rectangle((2 * s, 2 * s, (W - 2) * s, 8 * s), fill=colour + (255,))
        for sx, sy in screws(units, W, H, PX):
            cx, cy, r = p(sx), p(sy), p(SCREW_R)
            d.ellipse((cx - r, cy - r, cx + r, cy + r), fill=(14, 14, 15, 255), outline=(70, 70, 74, 255), width=s)
            for dx, dy in ((r * 0.55, r * 0.2), (-r * 0.2, r * 0.55)):
                d.line((cx - dx, cy - dy, cx + dx, cy + dy), fill=(0, 0, 0, 255), width=s * 2)
    if printed:
        d.rectangle((2 * s, 2 * s, (W - 2) * s, 8 * s), fill=colour + (255,))
    left = 30 if units >= 1 else 28              # (clear of the corner screw)
    with type_face():
        room = W - left - 27                    # (a long name is set smaller, short of the other screw)
        size = min(29.0, 29.0 * room / max(1.0, draw.width(name, 29, 0.96)))
    say(im, name, left * s, 31 * s, size * s, align="l")
    with type_face():
        after = left + draw.width(name, size, 0.96) + 12
    if units >= 1:                              # what it is and whose, if there is room
        with type_face("SemiBold"):
            room = W - after - 30
            fits = draw.width(description, 13, 0.96) <= room
            both = draw.width(description, 13, 0.96) + draw.width(brand, 13, 0.96) + 18 <= room
        if fits:
            say(im, description, after * s, 33 * s, 13 * s, MUTED, "l", "SemiBold")
        if both:
            say(im, brand, (W - 30) * s, 33 * s, 13 * s, colour, "r")
    d.line((12 * s, 52 * s, (W - 12) * s, 52 * s), fill=LINE + (255,), width=s)
    def socket(x, y, big, out):
        r = p(4.2 if big else 3.4)
        d.ellipse((x - r, y - r, x + r, y + r), fill=(150, 152, 158, 255), outline=(8, 8, 9, 255), width=s)
        d.ellipse((x - r * 0.72, y - r * 0.72, x + r * 0.72, y + r * 0.72), fill=(104, 106, 112, 255))
        d.ellipse((x - r * 0.46, y - r * 0.46, x + r * 0.46, y + r * 0.46), fill=(6, 6, 7, 255))
    outs = [i for i in items if i["kind"] == "jack" and i.get("out")]
    if outs and (printed or not ink):           # the outputs' plate, round their jacks and names
        xs, ys = [i["x"] for i in outs], [i["y"] for i in outs]
        d.rounded_rectangle((p(max(1.2, min(xs) - 6.4)), p(min(ys) - 9.4), p(min(W / PX - 1.2, max(xs) + 6.4)), p(max(ys) + 5.2)), 7 * s,
                            fill=WELL + (255,), outline=colour + (255,), width=s)
    for i in items:
        k, x, y = i["kind"], i.get("x"), i.get("y")
        label = i.get("label")
        if k == "text" and not i.get("pill"):
            say(im, i["text"], p(x), p(y), p(i["size"]) * 1.1, MUTED)
        elif k == "jack":
            if not ink:
                socket(p(x), p(y), i["big"], i.get("out"))
            elif not printed:
                d.ellipse((p(x) - p(3.4), p(y) - p(3.4), p(x) + p(3.4), p(y) + p(3.4)), fill=TEXT + (255,))
            if label:
                lines = label.split("\n")
                for n, line in enumerate(lines):
                    say(im, line, p(x), p(y - 6.4 - (len(lines) - 1 - n) * 2.5), p(2.4))
        elif k == "slider":
            if not ink:
                d.rounded_rectangle((p(x) - p(0.8), p(i["y0"]), p(x) + p(0.8), p(i["y1"])), p(0.8), fill=WELL + (255,), outline=LINE + (255,), width=s)
            if printed or not ink:
                for n in range(11):
                    yy = p(i["y0"] + 3.0 + (i["y1"] - i["y0"] - 6.0) * n / 10)
                    for side in (-1, 1):
                        d.line((p(x) + side * p(2.4), yy, p(x) + side * p(3.6 if n % 5 == 0 else 3.1), yy), fill=LINE + (255,), width=s)
            if label:
                say(im, label, p(x), p(i["y0"] - 3.2), p(2.6))
        elif k == "knob":
            r = i["d"] / 2
            marks = i.get("marks")
            if marks and len(marks) == 3 and not i.get("lit"):           # a centred control: its ends and middle (a lit knob carries its names)
                for m, (dx, dy) in zip(marks, ((-0.86, 0.80), (0, -1.30), (0.86, 0.80))):
                    say(im, m, p(x + dx * r * 1.12), p(y + dy * r), p(2.1), MUTED)
            if label:
                say(im, label, p(x), p(y - (r * 1.30 + 4.0 if marks else r + 3.4)), p(2.4))
        elif k == "switch" and (i.get("btn") or i.get("within")):
            pass                                    # a push key or a cap in a knob carries its own name
        elif k == "switch":
            n = len(i["values"])
            h = 4.6 * n + 2
            for q, text in enumerate(i["labels"]):
                say(im, text, p(x + 4.6), p(y - h / 2 + 1 + (h - 2) * (q + 0.5) / n), p(2.0), MUTED, "l", "SemiBold")
            if label:
                say(im, label, p(x), p(y - h / 2 - 3.2), p(2.4))
        elif k == "button":
            if not ink:
                d.ellipse((p(x - 4.0), p(y - 4.0), p(x + 4.0), p(y + 4.0)), fill=WELL + (255,), outline=LINE + (255,), width=s)
            if label:
                say(im, label, p(x), p(y - 6.8), p(2.4))
    return im.resize((W * 2, H * 2), Image.LANCZOS) if ink else im.resize((W, H), Image.LANCZOS).convert("RGB")

def knob(size, angle, span, colour, centred, render=None):
    """A knob: an arc in the type colour (from the middle if centred) round a dark cap with a white pointer. render: Blender's
    knob at this angle (the part and its shadow, in a frame RENDER_MARGIN of its skirt wide), instead of the flat cap."""
    s = 4
    im = Image.new("RGBA", (size * s, size * s), (0, 0, 0, 0))
    d = ImageDraw.Draw(im)
    c, r = size * s / 2, size * s / 2 - 2 * s
    w = max(3 * s, int(r * 0.13))
    box = (c - r, c - r, c + r, c + r)
    a = lambda v: v - 90                          # PIL's angles run from 3 o'clock
    d.arc(box, a(-span / 2), a(span / 2), fill=WELL + (255,), width=w)
    lo = 0 if centred else -span / 2
    if abs(angle - lo) > 0.5:
        d.arc(box, a(min(lo, angle)), a(max(lo, angle)), fill=colour + (255,), width=w)
    cr = r - w - 3 * s
    if render is not None:
        out = im.resize((size, size), Image.LANCZOS)
        d_px = 2 * (cr / s + 1.5)
        fw = max(1, int(round(render.width * d_px / (render.width / RENDER_MARGIN))))
        part = render.resize((fw, fw), Image.LANCZOS)
        full = Image.new("RGBA", (size + fw, size + fw), (0, 0, 0, 0))
        o = (full.width - size) // 2
        full.alpha_composite(out, (o, o))
        full.alpha_composite(part, ((full.width - fw) // 2, (full.height - fw) // 2))
        return full.crop((o, o, o + size, o + size))
    shadow = Image.new("RGBA", im.size, (0, 0, 0, 0))
    ImageDraw.Draw(shadow).ellipse((c - cr, c - cr + 3 * s, c + cr, c + cr + 3 * s), fill=(0, 0, 0, 170))
    im.alpha_composite(shadow.filter(ImageFilter.GaussianBlur(2 * s)))
    d = ImageDraw.Draw(im)
    d.ellipse((c - cr, c - cr, c + cr, c + cr), fill=lit(RAISED, 1.25) + (255,), outline=(8, 8, 9, 255), width=s)
    d.ellipse((c - cr * 0.84, c - cr * 0.84, c + cr * 0.84, c + cr * 0.84), fill=RAISED + (255,))
    t = math.radians(angle - 90)
    d.line((c + math.cos(t) * cr * 0.34, c + math.sin(t) * cr * 0.34, c + math.cos(t) * cr * 0.92, c + math.sin(t) * cr * 0.92),
           fill=TEXT + (255,), width=max(3 * s, int(cr * 0.11)))
    return im.resize((size, size), Image.LANCZOS)

RENDER_MARGIN = 1.4 / 0.92                    # centum.py's knob renders: frame width over skirt diameter

def slider(w, track, h, f, colour, render=None):
    """Frame f (0..63) of a fader: the track filled in the type colour up to a flat cap. w x (track + h)."""
    s = 4
    im = Image.new("RGBA", (w * s, (track + h) * s), (0, 0, 0, 0))
    d = ImageDraw.Draw(im)
    top = int(track * (1 - f / 63))
    mid = (top + h / 2) * s
    d.rectangle((w * s / 2 - 2.5 * s, mid, w * s / 2 + 2.5 * s, (track + h / 2) * s), fill=colour + (255,))
    im = im.resize((w, track + h), Image.LANCZOS)
    if render is None:
        im.alpha_composite(slab(w, h, (214, 214, 218), 4), (0, top))
    else:                                      # (render: Blender's cap with its shadow, centred in its frame)
        full = Image.new("RGBA", (w + 2 * render.width, track + h + 2 * render.height), (0, 0, 0, 0))
        full.alpha_composite(im, (render.width, render.height))
        full.alpha_composite(render, (render.width + (w - render.width) // 2, render.height + top + (h - render.height) // 2))
        im = full.crop((render.width, render.height, render.width + w, render.height + track + h))
    ImageDraw.Draw(im).rectangle((6, top + h // 2 - 1, w - 7, top + h // 2 + 1), fill=colour + (255,))
    return im

def tint(im, colour):
    """A grey rendered part, dyed."""
    r, g, b, a = im.split()
    grey = im.convert("L")
    return Image.merge("RGBA", tuple(grey.point(lambda v, c=c: min(255, int(v * c / 150))) for c in colour) + (a,))

def switch(w, h, pos, n, colour, render=None):
    if render is not None:                     # a lever in the slot Blender cut into the panel
        im = Image.new("RGBA", (w, h), (0, 0, 0, 0))
        lev = tint(render, colour)
        cell = h / max(2, n)
        cy = (h - cell * 1.15) * pos / max(1, n - 1) + cell * 0.575
        im.alpha_composite(lev.crop((max(0, (lev.width - w) // 2), 0, max(0, (lev.width - w) // 2) + min(w, lev.width), lev.height)),
                           (max(0, (w - lev.width) // 2), max(0, min(h - lev.height, int(cy - lev.height / 2)))))
        return im
    s = 4
    im = Image.new("RGBA", (w * s, h * s), (0, 0, 0, 0))
    d = ImageDraw.Draw(im)
    d.rounded_rectangle((s, s, (w - 1) * s, (h - 1) * s), 6 * s, fill=WELL + (255,), outline=LINE + (255,), width=s)
    step = (h - 6) / n
    d.rounded_rectangle((4 * s, (3 + step * pos) * s, (w - 4) * s, (3 + step * (pos + 1)) * s), 4 * s, fill=colour + (255,))
    return im.resize((w, h), Image.LANCZOS)

def key(size, colour, down, render=None):
    if render is not None:
        part = render.resize((size, size), Image.LANCZOS)
        return tint(part, colour) if down else part
    s = 4
    im = Image.new("RGBA", (size * s, size * s), (0, 0, 0, 0))
    d = ImageDraw.Draw(im)
    c, r = size * s / 2, size * s / 2 - 3 * s
    d.ellipse((c - r, c - r, c + r, c + r), fill=(colour if down else lit(RAISED, 1.2)) + (255,), outline=(8, 8, 9, 255), width=s)
    d.ellipse((c - r * 0.42, c - r * 0.42, c + r * 0.42, c + r * 0.42), fill=(TEXT if down else colour) + (255,))
    return im.resize((size, size), Image.LANCZOS)
