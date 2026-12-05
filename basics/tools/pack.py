"""What makes the skin BASICS' (core/tools/make_skin.py imports this and cards.py): names and Q-Link layouts."""
import os
from PIL import Image, ImageDraw, ImageFont
from cards import PX, UNIT_PX

FONT = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "..", "core", "tools", "fonts", "Roboto.ttf")     # OFL

NAME = "BASICS"                         # printed on every panel
UNIT = UNIT_PX
PROFILE = dict(places=None, nctl=12, njack=12, nlamp=8, whole_wide=False)
SINGLES = ()
SHORT = {}                              # rack-bar names that are too long

def PICKER_TILE(size, name, description, width, colour, down):
    """BASICS' tile in a combined rack's picker: its own look, nothing of the 100M's: an off-white plate under a solid band in the
    module type's colour, dark Roboto lettering, a row of round dots."""
    w, h = size
    s = 3
    im = Image.new("RGBA", (w * s, h * s), (0, 0, 0, 0))
    d = ImageDraw.Draw(im)
    paper, ink, grey = (244, 240, 230), (24, 26, 32), (112, 108, 100)
    d.rounded_rectangle((3 * s, 5 * s, (w - 3) * s, (h - 1) * s), 16 * s, fill=(0, 0, 0, 120))
    box = (3 * s, 2 * s, (w - 3) * s, (h - 4) * s)
    mask = Image.new("L", im.size, 0)
    ImageDraw.Draw(mask).rounded_rectangle(box, 16 * s, fill=255)
    face = Image.new("RGBA", im.size, (colour if down else paper) + (255,))
    ImageDraw.Draw(face).rectangle((0, 0, w * s, 52 * s), fill=colour + (255,))
    im.paste(face, (0, 0), mask)
    d = ImageDraw.Draw(im)
    def font(px):
        f = ImageFont.truetype(FONT, px * s)
        try:
            f.set_variation_by_name("Black" if px > 20 else "Bold")
        except (OSError, ValueError):
            pass
        return f
    d.text((20 * s, 28 * s), name, font=font(31), fill=ink, anchor="lm")
    d.text(((w - 20) * s, 28 * s), width, font=font(13), fill=ink, anchor="rm")
    d.text((20 * s, 70 * s), description.title().replace("Midi", "MIDI").replace("Cv", "CV"), font=font(16), fill=ink, anchor="lm")
    d.text((w // 2 * s, 90 * s), "BASICS", font=font(11), fill=ink if down else grey, anchor="lm")
    for i in range(5):
        x = 26 + i * 19
        d.ellipse(((x - 6) * s, 84 * s, (x + 6) * s, 96 * s), outline=ink + (255,), width=2 * s)
        d.ellipse(((x - 2) * s, 88 * s, (x + 2) * s, 92 * s), fill=ink + (255,))
    return im.resize((w, h), Image.LANCZOS)

def shown_name(t):
    return t

def short_control(n, t):
    return n

def section_spans(t, w):
    return None

def qlink_layout():
    one = lambda t, *b: (t, [(t, list(b))])
    return dict([
        one("KEYS", ["VOICES", "BEND RANGE"]),
        one("VCO", ["FREQ", "PW", "FM", "PW CV"], ["FM MODE", "SYNC MODE"]),
        one("VCF", ["CUTOFF", "RES", "DRIVE", "FREQ CV"], ["RES CV", "DRIVE CV"]),
        one("ADSR", ["ATTACK", "DECAY", "SUSTAIN", "RELEASE"], ["ATT CV", "DEC CV", "SUS CV", "REL CV"]),
        one("VCA", ["LEVEL", "RESPONSE"]),
    ])
