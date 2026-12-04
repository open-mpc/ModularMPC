#!/usr/bin/env python3
"""Draft of the "less realism" rack: modules as flat cards laid out for the screen (mock-up images only).
A page is 4 units wide (320 px each) and 7 grid rows tall; each card is 1-4 units; controls sit on an 80 x 76 px grid.
    python3 tools/flat_mock.py   -> build/flat_page1.png, build/flat_page2.png"""
import math, os, sys
from PIL import Image, ImageDraw
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import draw

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
PW, PH, TOP = 1280, 628, 56
UNIT, CW, RH, HEAD = 320, 80, 71, 30
BG, CARD, SECT, INK, DIM, ACC = (18, 18, 20), (58, 60, 66), (70, 73, 80), (238, 238, 232), (150, 152, 158), (240, 128, 32)

def f(px):
    return draw.font(px)

def ctext(d, s, cx, cy, px, col=INK):
    ft = f(px)
    for n, line in enumerate(s.split("\n")):
        w = d.textlength(line, font=ft)
        d.text((cx - w / 2, cy - px * 0.62 + n * px * 1.08 - (s.count("\n") * px * 0.54)), line, font=ft, fill=col)

# ---- widgets (cx, cy, width, height in px) --------------------------------------------------------------------------------
def fader(d, x, y, w, h, label, v):
    ctext(d, label, x + w / 2, y + 12, 15)
    t0, t1 = y + 36, y + h - 20
    cx = x + w / 2
    d.rounded_rectangle((cx - 5, t0, cx + 5, t1), 5, fill=(16, 16, 18))
    for i in range(11):
        yy = t0 + (t1 - t0) * i / 10
        d.line((cx - 20, yy, cx - 11, yy), fill=DIM, width=2 if i % 5 == 0 else 1)
    yy = t1 - (t1 - t0) * v
    d.rectangle((cx - 4, yy, cx + 4, t1), fill=ACC)
    d.rounded_rectangle((cx - 26, yy - 15, cx + 26, yy + 15), 6, fill=(214, 214, 208), outline=(90, 90, 90), width=2)
    d.line((cx - 20, yy, cx + 20, yy), fill=(60, 60, 60), width=3)

def knob(d, x, y, w, h, label, v):
    ctext(d, label, x + w / 2, y + 12, 15)
    cx, cy, r = x + w / 2, y + 30 + (h - 30) / 2, min(w, h - 30) * 0.40
    d.arc((cx - r - 6, cy - r - 6, cx + r + 6, cy + r + 6), 135, 405, fill=(30, 30, 33), width=7)
    d.arc((cx - r - 6, cy - r - 6, cx + r + 6, cy + r + 6), 135, 135 + 270 * v, fill=ACC, width=7)
    d.ellipse((cx - r, cy - r, cx + r, cy + r), fill=(26, 26, 29), outline=(96, 96, 100), width=2)
    a = math.radians(135 + 270 * v)
    d.line((cx + math.cos(a) * r * 0.2, cy + math.sin(a) * r * 0.2, cx + math.cos(a) * r * 0.9, cy + math.sin(a) * r * 0.9), fill=(230, 50, 40), width=5)

def segs(d, x, y, w, h, label, opts, sel):
    """A switch / stepped knob as tap buttons, one per position (stacked)."""
    ctext(d, label, x + w / 2, y + 12, 15)
    n = len(opts)
    bh = min(44, (h - 34) / n - 4)
    for i, o in enumerate(opts):
        yy = y + 32 + i * (bh + 4)
        on = i == sel
        d.rounded_rectangle((x + 6, yy, x + w - 6, yy + bh), 6, fill=ACC if on else (36, 37, 41), outline=(110, 110, 114), width=1)
        ctext(d, o, x + w / 2, yy + bh / 2 + 2, 15, (12, 12, 12) if on else INK)

def jack(d, x, y, w, h, label, out=False, plug=None):
    cx, cy = x + w / 2, y + h / 2 - 9
    r = 21
    d.ellipse((cx - r, cy - r, cx + r, cy + r), fill=(232, 232, 226) if out else (40, 41, 45), outline=(200, 200, 196), width=3)
    d.ellipse((cx - 9, cy - 9, cx + 9, cy + 9), fill=(8, 8, 8))
    if plug:
        d.ellipse((cx - 15, cy - 15, cx + 15, cy + 15), fill=plug, outline=(0, 0, 0), width=2)
    ctext(d, label, cx, cy + r + 11, 13, INK if not out else (255, 230, 170))

# ---- a card: (units, number, name, sections, items); grid units: col (80 px), row (76 px) ------------------------------------
def card(img, ux, c):
    d = ImageDraw.Draw(img)
    x0, y0, w = ux * UNIT, TOP, c["units"] * UNIT
    d.rounded_rectangle((x0 + 3, y0, x0 + w - 3, PH - 2), 10, fill=CARD, outline=(96, 98, 104), width=2)
    d.text((x0 + 14, y0 + 2), c["number"], font=f(24), fill=INK)
    d.text((x0 + 14 + d.textlength(c["number"], font=f(24)) + 12, y0 + 9), c["name"], font=f(14), fill=DIM)
    for (title, c0, c1) in c.get("sections", []):
        sx0, sx1 = x0 + c0 * CW + 6, x0 + c1 * CW - 6
        d.rounded_rectangle((sx0, y0 + HEAD + 4, sx1, PH - 8), 8, fill=SECT)
        tw = d.textlength(title, font=f(14)) + 22
        d.rounded_rectangle(((sx0 + sx1) / 2 - tw / 2, y0 + HEAD - 6, (sx0 + sx1) / 2 + tw / 2, y0 + HEAD + 16), 10, fill=(226, 226, 220))
        ctext(d, title, (sx0 + sx1) / 2, y0 + HEAD + 6, 14, (40, 40, 44))
    for it in c["items"]:
        kind, col, row, cs, rs = it[:5]
        x, y = x0 + col * CW, y0 + HEAD + 16 + row * RH
        ww, hh = cs * CW, rs * RH
        args = it[5:]
        {"fader": fader, "knob": knob, "segs": segs, "jack": jack}[kind](d, x, y, ww, hh, *args)

C110 = {"units": 3, "number": "110", "name": "VCO - VCF - VCA",
        "sections": [("VCO", 0, 4), ("VCF", 4, 8), ("VCA", 8, 12)],
        "items": [
            ("jack", 0, 0, 1, 1, "EXT PW"), ("jack", 1, 0, 1, 1, "VCO OUT", True, (214, 40, 40)),
            ("segs", 2, 0, 1, 3, "WAVE", ["TRI", "SAW", "PULSE"], 1), ("segs", 3, 0, 1, 4, "RANGE", ["32'", "16'", "8'", "4'", "2'"], 2),
            ("fader", 0, 1, 1, 3, "PW", 0.0), ("knob", 1, 1, 1, 2, "PITCH", 0.5),
            ("fader", 0, 4, 1, 2, "MOD 1", 1.0), ("fader", 1, 4, 1, 2, "MOD 2", 0.0), ("jack", 0, 6, 1, 1, "MOD IN 1"), ("jack", 1, 6, 1, 1, "MOD IN 2"),
            ("jack", 4, 0, 1, 1, "SIG IN 1"), ("jack", 5, 0, 1, 1, "SIG IN 2"),
            ("fader", 4, 1, 1, 3, "SIG 1", 0.85), ("fader", 5, 1, 1, 3, "SIG 2", 0.0),
            ("fader", 6, 0, 1, 4, "CUTOFF", 0.45), ("fader", 7, 0, 1, 4, "RES", 0.35),
            ("fader", 4, 4, 1, 2, "MOD 1", 0.5), ("fader", 5, 4, 1, 2, "MOD 2", 0.45), ("jack", 4, 6, 1, 1, "MOD IN 1"),
            ("jack", 5, 6, 1, 1, "MOD IN 2", False, (240, 200, 30)),
            ("jack", 8, 0, 1, 1, "SIG IN 1"), ("jack", 9, 0, 1, 1, "SIG IN 2"),
            ("fader", 8, 1, 1, 3, "SIG 1", 0.9), ("fader", 9, 1, 1, 3, "SIG 2", 0.0),
            ("knob", 10, 0, 2, 2, "INITIAL GAIN", 0.0), ("jack", 10, 2, 1, 1, "OUT LOW", True), ("jack", 11, 2, 1, 1, "OUT HIGH", True, (40, 110, 220)),
            ("fader", 8, 4, 1, 2, "MOD 1", 0.9), ("fader", 9, 4, 1, 2, "MOD 2", 0.0), ("jack", 8, 6, 1, 1, "MOD IN 1"), ("jack", 9, 6, 1, 1, "MOD IN 2"),
        ]}
COUT = {"units": 1, "number": "OUTPUT", "name": "TO THE MPC", "sections": [("OUT", 0, 4)],
        "items": [("knob", 0, 0, 4, 3, "LEVEL", 0.9), ("jack", 0, 4, 2, 1, "L"), ("jack", 2, 4, 2, 1, "R"),
                  ("jack", 1, 5, 2, 1, "MONO", False, (40, 110, 220))]}
C140 = {"units": 3, "number": "140", "name": "DUAL ENVELOPE, LFO",
        "sections": [("ENV-1", 0, 4), ("ENV-2", 4, 8), ("LFO", 8, 12)],
        "items": [it for e, dx in ((1, 0), (2, 4)) for it in [
                ("jack", dx, 0, 1, 1, "EXT GATE"), ("segs", dx + 1, 0, 1, 3, "GATE", ["EXT", "G+T", "GATE"], 1),
                ("jack", dx + 2, 0, 1, 1, "OUT 1", True, (214, 40, 40) if e == 1 else None), ("jack", dx + 3, 0, 1, 1, "OUT 2", True),
                ("jack", dx + 3, 1, 1, 1, "INV", True), ("segs", dx + 2, 1, 1, 2, "MANUAL", ["GATE"], -1),
                ("fader", dx, 3, 1, 4, "A", 0.0 if e == 1 else 0.3), ("fader", dx + 1, 3, 1, 4, "D", 0.45),
                ("fader", dx + 2, 3, 1, 4, "S", 0.4), ("fader", dx + 3, 3, 1, 4, "R", 0.35)]]
              + [("segs", 8, 0, 1, 3, "RANGE", ["H", "M", "L"], 1), ("knob", 9, 0, 2, 2, "WAVEFORM", 0.25), ("segs", 11, 0, 1, 3, "LEVEL", ["x1", "x1/10"], 0),
                 ("fader", 8, 3, 1, 3, "FREQ", 0.5), ("fader", 9, 3, 1, 3, "DELAY", 0.0), ("segs", 10, 2, 1, 2, "KYBD TRIG", ["ON", "OFF"], 1),
                 ("jack", 8, 6, 1, 1, "FREQ CV"), ("jack", 10, 5, 1, 1, "LFO 1", True), ("jack", 11, 5, 1, 1, "LFO 2", True)]}
CMIDI = {"units": 1, "number": "MIDI-CV", "name": "MPC MIDI TO CV", "sections": [("KEYS", 0, 4)],
         "items": [("segs", 0, 0, 2, 2, "ASSIGN", ["MONO", "POLY"], 0), ("knob", 2, 0, 2, 2, "PORTA", 0.0),
                   ("segs", 0, 2, 2, 2, "TRANSPOSE", ["-1", "0", "+1"], 1), ("knob", 2, 2, 2, 2, "BEND", 0.15)]
                  + [("jack", 0, 4 + i // 2, 1, 1, "CV %d" % (i + 1), True) for i in range(4)][:0]
                  + [("jack", c, 4 + r, 1, 1, ("CV %d" if c % 2 == 0 else "GATE %d") % (r * 2 + c // 2 + 1), True) for r in range(2) for c in range(4)]
                  + [("jack", 0, 6, 1, 1, "TRIG", True), ("jack", 1, 6, 1, 1, "VEL", True), ("jack", 2, 6, 1, 1, "MOD", True), ("jack", 3, 6, 1, 1, "BEND", True)]}

def page(cards, out):
    img = Image.new("RGB", (PW, PH), BG)
    d = ImageDraw.Draw(img)
    x = 6
    for t in ("CASE 1", "CASE 2", "CASE 3", "CASE 4", "", "CABLES", "MAP", "CLEAR"):
        if t:
            d.rounded_rectangle((x, 12, x + 70, 42), 6, fill=(58, 58, 62), outline=(200, 200, 200))
            ctext(d, t, x + 35, 28, 15)
        x += 76 if t else 20
    ux = 0
    for c in cards:
        card(img, ux, c)
        ux += c["units"]
    img.save(out)

if __name__ == "__main__":
    page([C110, COUT], os.path.join(ROOT, "build", "flat_page1.png"))
    page([CMIDI, C140], os.path.join(ROOT, "build", "flat_page2.png"))
    print("ok")
