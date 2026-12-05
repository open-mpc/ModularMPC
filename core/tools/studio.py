"""The "studio" theme (pack.py THEME = "studio"; ModularMPC): the rack's own parts in near-black with a crimson accent, Titillium
Web (SIL OFL) and a colour per module type. Module cards keep their packs' styles. Empty slots keep the rendered case, its inside
thrown out of focus; the bottom row is rendered by Blender (blender/centum.py) from the same printed layer, in this finish."""
import contextlib, os
from PIL import Image, ImageChops, ImageDraw, ImageEnhance, ImageFilter
import draw

BG, PANEL, RAISED, LINE = (30, 29, 30), (41, 40, 42), (55, 54, 58), (74, 73, 78)
TEXT, MUTED, ACCENT, WELL = (255, 255, 255), (140, 139, 143), (211, 17, 69), (17, 16, 18)
TYPE = {"oscillators": (242, 194, 48), "filters": (79, 195, 107), "amplifiers": (74, 155, 232), "envelopes": (240, 138, 52),
        "modulators": (168, 120, 224), "utilities": (154, 160, 168), "sequencers": (232, 110, 168), "effects": (53, 198, 208)}
FONTS = os.path.join(os.path.dirname(os.path.abspath(__file__)), "fonts")

@contextlib.contextmanager
def type_face(weight="Bold"):
    """draw.text and friends in Titillium Web for a while."""
    old, cache = draw.FONT, draw._fonts
    draw.FONT, draw._fonts = os.path.join(FONTS, "TitilliumWeb-%s.ttf" % weight), {}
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
