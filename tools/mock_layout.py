#!/usr/bin/env python3
"""Mock-up of the proposed screen (not the skin): half-unit cards, a 191J-style bottom strip (keyboard jacks, rack position and
scroll arrows, output fader and jacks), scrolling one card at a time. Cards come from the offline preview; the new half card is
rendered in Blender. python3 tools/mock_layout.py outdir"""
import json, os, shutil, subprocess, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from PIL import Image, ImageDraw
import draw, make_skin as M
from panels import J, K, T, A, G

ROOT = M.ROOT; OUT = os.path.abspath(sys.argv[1]); os.makedirs(OUT, exist_ok=True)
PX, CH, STRIP = M.PX, M.CARD_H, 628 - M.CARD_H

half = [T("MIDI-CV", 17.4, 6.0, 4.0),
        K("TRANSPOSE", 17.4, 28, 14, "TRANSPOSE", marks=["-2", "0", "+2"]), K("BEND RANGE", 17.4, 50.5, 14, "BEND RANGE", marks=["0", "12"]),
        K("PORTAMENTO", 17.4, 73, 14, "PORTA", marks=["0", "10"])] + [
        J(n, 9 + 17 * (i % 2), 94 + 11.5 * (i // 2), n, lpos="above") for i, n in enumerate(("CV", "GATE", "TRIG", "VEL", "MOD", "BEND"))]

def render_half():
    d = os.path.join(ROOT, "build", "skin"); job_path = os.path.join(d, "layout.json")
    shutil.copy(job_path, job_path + ".keep")
    try:
        M.panel_art(None, half, ink=True, units=0.5).save(os.path.join(d, "ink_mockhalf.png"))
        p = {"type": "mockhalf", "ink": "ink_mockhalf.png", "w": 320, "h": CH * 2, "slots": [], "switches": [], "leds": [], "wells": [],
             "jacks": [[i["x"] * PX * 2, i["y"] * PX * 2, 0] for i in half if i["kind"] == "jack"],
             "screws": [[x * PX * 2, y * PX * 2] for x, y in M.screws(0.5)[2:]]}
        job = json.load(open(job_path)); job["panels"] = [p]; json.dump(job, open(job_path, "w"))
        subprocess.run(["docker", "run", "--rm", "-u", str(os.getuid()), "-e", "SCALE=1", "-v", ROOT + ":/w", "analogspice-blender", "blender", "-b",
                        "-P", "tools/blender/centum.py", "--", "/w/build/skin/mock", "panels", "48"], cwd=ROOT, check=True, capture_output=True)
    finally:
        shutil.move(job_path + ".keep", job_path)
    return Image.open(os.path.join(d, "mock", "bg_mockhalf.png")).convert("RGBA").resize((160, CH), Image.LANCZOS)

def part(name):
    return Image.open(os.path.join(ROOT, "build", "skin", "render", name)).convert("RGBA")

def card(t, units):
    f = os.path.join(OUT, "tmp.png")
    subprocess.run([sys.executable, os.path.join(ROOT, "tools", "preview_skin.py"), f, t], check=True)
    c = Image.open(f).convert("RGBA").crop((0, 56, units * M.UNIT, 628)); os.remove(f)
    return c

def mcv():
    im = render_half().copy()
    k = part("knob_%02d.png" % 32); d = int(round(k.width / 2 * 14 / 22.0)); k = k.resize((d, d), Image.LANCZOS)
    for i in half:
        if i["kind"] == "knob":
            im.alpha_composite(k, (int(i["x"] * PX - d / 2), int(i["y"] * PX - d / 2)))
    return im

# ---- the bottom strip ------------------------------------------------------------------------------------------------------
def jack_img():
    bg = part("bg_110.png"); x, y, r = 21 * PX * 2, 111 * PX * 2, 36      # a jack cut from a rendered card
    c = bg.crop((int(x - r), int(y - r), int(x + r), int(y + r))); m = Image.new("L", c.size, 0)
    ImageDraw.Draw(m).ellipse((3, 3, c.width - 4, c.height - 4), fill=255); c.putalpha(m)
    return c.resize((30, 30), Image.LANCZOS)

def strip(position, total, window):
    S = 4; W, H = 1280, STRIP
    im = Image.new("RGBA", (W * S, H * S), (27, 28, 34, 255)); d = ImageDraw.Draw(im)
    def t(s, x, y, size=10, c=draw.INK, align="c"): draw.text(im, s, x * S, y * S, size * S, colour=c, align=align)
    def line(*pts): d.line([(x * S, y * S) for x, y in pts], fill=draw.INK + (255,), width=S)
    line((0, 1), (W, 1))
    for x0, x1 in ((0, 14), (W - 14, W)):                                     # wooden end cheeks
        for i in range(x0, x1):
            k = (i * 37 % 11) * 4
            d.rectangle((i * S, 0, (i + 1) * S, H * S), fill=(78 + k, 40 + k // 2, 27 + k // 3, 255))
    t("KEYBOARD", 60, 28, 10)
    jacks = []
    for n, (lab, x) in enumerate((("CV", 122), ("GATE", 200), ("TRIG", 278))):
        t(lab, x + 17, 9, 9); t("IN", x - 6, 49, 7); t("OUT", x + 40, 49, 7)
        jacks += [(x, 31), (x + 34, 31)]; line((x + 8, 31), (x + 26, 31))
    for x in (340, 872):
        line((x, 7), (x, H - 5))
    for x, s in ((354, "<"), (810, ">")):
        d.rounded_rectangle((x * S, 6 * S, (x + 50) * S, (H - 5) * S), radius=6 * S, fill=(58, 60, 68, 255), outline=(200, 200, 195, 255), width=S)
        t(s, x + 25, 28, 18)
    x0, x1 = 416, 798                                                           # the whole rack, and the part on screen
    u = (x1 - x0) / total; x = x0
    for name, units, on in window:
        d.rounded_rectangle((x * S + S, 9 * S, (x + units * u) * S - S, 38 * S), radius=3 * S,
                            fill=(104, 106, 114, 255) if on else (44, 45, 52, 255))
        if units >= 2:
            t(name, x + units * u / 2, 23, 9)
        x += units * u
    d.rounded_rectangle((( x0 + position * u) * S, 7 * S, (x0 + (position + 8) * u) * S, 40 * S), radius=4 * S, outline=(240, 150, 40, 255), width=2 * S)
    t("RACK", (x0 + x1) / 2, 49, 8)
    t("OUTPUT", 910, 28, 10)
    d.rounded_rectangle((950 * S, 29 * S, 1122 * S, 34 * S), radius=2 * S, fill=(8, 8, 9, 255))
    for i in range(11):
        xx = 957 + i * 15.8; line((xx, 17), (xx, 23 if i % 5 else 21))
    t("0", 950, 10, 8); t("LEVEL", 1036, 10, 8); t("10", 1118, 10, 8)
    for lab, x in (("L", 1150), ("R", 1186), ("MONO", 1226)):
        t(lab, x, 8, 8); jacks.append((x, 31))
    d.ellipse((1128 * S, 40 * S, 1136 * S, 48 * S), fill=(110, 20, 18, 255)); t("LIMIT", 1150, 45, 7, align="l")
    im = im.resize((W, H), Image.LANCZOS)
    j = jack_img()
    for x, y in jacks:
        im.alpha_composite(j, (x - 15, y - 15))
    cap = part("cap.png"); cap = cap.resize((cap.width // 2, cap.height // 2), Image.LANCZOS).rotate(90, expand=True)
    cap = cap.resize((int(cap.width * 0.75), int(cap.height * 0.75)), Image.LANCZOS)
    im.alpha_composite(cap, (1082 - cap.width // 2, 31 - cap.height // 2))
    return im

def main():
    cards = [("MIDI-CV", 0.5, mcv()), ("110", 3, card("110", 3)), ("140", 3, card("140", 3)), ("150", 3, card("150", 3)), ("172", 4, card("172", 4))]
    for n, start in enumerate((0, 1)):                 # the screen, then after one press of ">"
        page = Image.new("RGBA", (1280, 628), (12, 12, 13, 255))
        x = 0
        for name, units, im in cards[start:]:
            if x >= 1280:
                break
            page.alpha_composite(im.crop((0, 0, min(im.width, 1280 - x), CH)), (x, 0)); x += im.width
        pos = sum(c[1] for c in cards[:start]) * 2     # in half units
        win = [(c[0], c[1] * 2, True) for c in cards]
        total = 32
        win.append(("", total - sum(w[1] for w in win), False))
        page.alpha_composite(strip(pos, total, win), (0, CH))
        page.convert("RGB").save(os.path.join(OUT, "mock_%d.png" % (n + 1)))
    print("ok")

main()
