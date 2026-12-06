"""The shared look of the plugins' own pages (design 2026-12-07, mock-ups approved): cards with hairline borders and rounded corners, a header
with an accent tick, two text levels, toggles, segmented controls, outlined and primary buttons, the accent only for what is active.
Colours and the face come from studio.py (a pack's THEME_PALETTE swaps them). Used by core/tools/modules_page.py and settings_page.py."""
import os
from PIL import Image, ImageDraw, ImageFont

import studio

SS = 2

def font(weight, px):
    return ImageFont.truetype(os.path.join(studio.FONTS, studio.FACE % weight), int(px * SS))

def rr(d, box, r, fill=None, line=None, wd=1):
    x0, y0, x1, y1 = [v * SS for v in box]
    d.rounded_rectangle((x0, y0, x1, y1), r * SS, fill=fill, outline=line, width=wd * SS)

def tx(d, x, y, s, weight="Regular", px=14, colour=None, anchor="l"):
    d.text((x * SS, y * SS), s, font=font(weight, px), fill=colour or studio.TEXT, anchor={"l": "lm", "r": "rm", "c": "mm"}[anchor])

def hair(d, x0, y, x1):
    d.line((x0 * SS, y * SS, x1 * SS, y * SS), fill=studio.LINE, width=SS)

def fin(im, w, h, alpha=False):
    return im.resize((w, h), Image.LANCZOS)

def dim(c, k):
    return tuple(int(v * k) for v in c)

def chip_images(w, h):
    """(on, off): a quick-filter chip; off is the outline, on the accent-tinted one."""
    out = []
    for on in (True, False):
        im = Image.new("RGBA", (w * SS, h * SS), (0, 0, 0, 0))
        d = ImageDraw.Draw(im)
        rr(d, (1, 1, w - 1, h - 1), h / 2, fill=dim(studio.ACCENT, 0.28) + (255,) if on else None, line=studio.ACCENT if on else (96, 95, 100))
        out.append(fin(im, w, h))
    return out

def row_images(w, h):
    """(on, off) for a list or filter row: a tinted, outlined row when picked; a clear touch area otherwise."""
    on = Image.new("RGBA", (w * SS, h * SS), (0, 0, 0, 0))
    rr(ImageDraw.Draw(on), (1, 1, w - 1, h - 1), 8, fill=dim(studio.ACCENT, 0.25) + (255,), line=studio.ACCENT)
    return fin(on, w, h), Image.new("RGBA", (w, h), (255, 255, 255, 3))

def button_images(w, h, kind, text=""):
    """(on, off, (disabled)): ghost (outline) or primary (accent); pressed is lighter."""
    out = []
    for pressed in (True, False):
        im = Image.new("RGBA", (w * SS, h * SS), (0, 0, 0, 0))
        d = ImageDraw.Draw(im)
        if kind == "primary":
            c = studio.ACCENT
            rr(d, (1, 1, w - 1, h - 1), 8, fill=tuple(min(255, int(v * (1.18 if pressed else 1.0))) for v in c) + (255,))
        else:
            rr(d, (1, 1, w - 1, h - 1), 8, fill=studio.RAISED + (255,) if pressed else None, line=(96, 95, 100))
        if text:
            tx(d, w / 2, h / 2, text, "SemiBold", 15 if kind == "primary" else 14, (255, 255, 255) if kind == "primary" else studio.TEXT, "c")
        out.append(fin(im, w, h))
    dis = Image.new("RGBA", (w * SS, h * SS), (0, 0, 0, 0))
    rr(ImageDraw.Draw(dis), (1, 1, w - 1, h - 1), 8, fill=dim(studio.PANEL, 1.0) + (225,), line=studio.LINE)
    out.append(fin(dis, w, h))
    return out

def strip(frames, w, h, draw_frame):
    im = Image.new("RGBA", (w, h * len(frames)), (0, 0, 0, 0))
    for n, f in enumerate(frames):
        fr = Image.new("RGBA", (w * SS, h * SS), (0, 0, 0, 0))
        draw_frame(ImageDraw.Draw(fr), f, w, h)
        im.alpha_composite(fin(fr, w, h), (0, n * h))
    return im

def colour_strip(palette, w, h, radius=3):
    """Frame 0 empty, then a rounded square per colour."""
    def one(d, f, w, h):
        if f:
            d.rounded_rectangle((2 * SS, 2 * SS, (w - 2) * SS, (h - 2) * SS), radius * SS, fill=palette[f - 1])
    return strip(range(len(palette) + 1), w, h, one)

def hexcol(c, a=255):
    return "%02x%02x%02x%02x" % (a, c[0], c[1], c[2])



def toggle_images(w, h, cx, cy):
    """(on, off) for a switch row: the track and knob at (cx, cy) in a w x h picture, clear elsewhere (the touch area is the picture)."""
    out = []
    for on in (True, False):
        im = Image.new("RGBA", (w * SS, h * SS), (255, 255, 255, 3))
        d = ImageDraw.Draw(im)
        rr(d, (cx - 23, cy - 12, cx + 23, cy + 12), 12, fill=studio.ACCENT if on else studio.RAISED)
        kx = cx + 11 if on else cx - 11
        d.ellipse(((kx - 9) * SS, (cy - 9) * SS, (kx + 9) * SS, (cy + 9) * SS), fill=(255, 255, 255) if on else (170, 169, 175))
        out.append(fin(im, w, h))
    return out

def segment_images(w, h, text):
    """(on, off) for one segment of a segmented control: the picked one is an accent pill; the others are plain words."""
    out = []
    for on in (True, False):
        im = Image.new("RGBA", (w * SS, h * SS), (255, 255, 255, 3))
        d = ImageDraw.Draw(im)
        if on:
            rr(d, (0, 0, w, h), 7, fill=studio.ACCENT)
        tx(d, w / 2, h / 2, text, "SemiBold", 14, (255, 255, 255) if on else studio.MUTED, "c")
        out.append(fin(im, w, h))
    return out
