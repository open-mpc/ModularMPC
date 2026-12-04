#!/usr/bin/env python3
"""Patch Lab (device test for the modular plugin): skins/ + src/geometry.h from the case photo.

LOCAL TEST ONLY: the pages use a photo of a real case (Roland marks visible), so skins/ and the built package must never be
committed or published (spike/.gitignore). The real plugin draws its own panels.

Pages (fn keys): A = the whole case photo with its bottom strip (module ~472 px tall); B = the five modules at the design
size (module ~576 px tall, no strip); Z = the 112 at 2x, top and bottom halves side by side; STRESS = 300 film strips the plugin
animates, plus a rename test. Every page except STRESS has a full-page XYPad under its controls (the patching touch pad).
    python3 tools/make_spike.py <photo 1.jpg>
"""
import json, math, os, subprocess, sys
from PIL import Image, ImageDraw, ImageFilter, ImageFont

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
OUT = os.path.join(ROOT, "skins")
W, H = 1280, 628
PHOTO = sys.argv[1] if len(sys.argv) > 1 else os.path.expanduser("~/roms/roland/100m/1.jpg")
FONT = "/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf"
N_BEADS = 48
N_STRESS = 300
N_TOTAL = 1000
COLOURS = [(214, 40, 40), (240, 200, 30), (40, 110, 220), (40, 170, 70), (235, 235, 230), (30, 30, 32), (240, 120, 30), (140, 70, 190)]
N_DIR = 8
FR_SINGLE = 1                      # 1 + colour*8 + dir
FR_STACK = 1 + len(COLOURS) * N_DIR  # + colour
FR_HOVER = FR_STACK + len(COLOURS)
FR_SEL = FR_HOVER + 1
N_FRAMES = FR_SEL + 1

# ---- jacks ---------------------------------------------------------------------------------------------------------------
def find_jacks():
    tmp = os.path.join(ROOT, "build", "jacks.json")
    os.makedirs(os.path.dirname(tmp), exist_ok=True)
    subprocess.check_call([sys.executable, os.path.join(ROOT, "tools", "find_jacks.py"), PHOTO, tmp, os.path.join(ROOT, "build", "jacks_overlay.jpg"), "0.5"])
    pts = [(x, y) for x, y, v in json.load(open(tmp))["jacks"]]
    keep = []
    for x, y in pts:
        if 430 <= x <= 600 and 760 <= y <= 880:        # letters of the strip's logo and model name
            continue
        if 495 <= x <= 565 and 295 <= y <= 330:        # two slider slots of the 121
            continue
        keep.append((x, y))
    keep += [(613, 790), (613, 835), (613, 880), (1305, 813), (1305, 858)]   # the strip's large 1/4" jacks
    keep.sort(key=lambda p: (round(p[1] / 25), p[0]))
    return keep

MODULES = [("112", 130, 400), ("121", 400, 668), ("130", 668, 940), ("140", 940, 1210), ("150", 1210, 1480)]
def jack_name(x, y):
    if y > 750:
        return "case"
    for n, x0, x1 in MODULES:
        if x0 <= x < x1:
            return n
    return "?"

# ---- page transforms (photo pixel -> page pixel) ----------------------------------------------------------------------------
A_SRC, A_SC, A_X = (75, 140, 1525, 925), 628 / 785, 60
B_SRC, B_SC, B_Y = (130, 140, 1475, 745), 1280 / 1345, 46
Z_SRC = (130, 150, 400, 745)       # the 112
Z_SC, Z_TOP, Z_X = 2.0, 18, (20, 580)
def pa(x, y):
    return (x - A_SRC[0]) * A_SC + A_X, (y - A_SRC[1]) * A_SC
def pb(x, y):
    if not (B_SRC[0] <= x < B_SRC[2] and B_SRC[1] <= y < B_SRC[3]):
        return None
    return (x - B_SRC[0]) * B_SC, (y - B_SRC[1]) * B_SC + B_Y
def pz(x, y):
    x0, y0, x1, y1 = Z_SRC
    if not (x0 <= x < x1 and y0 <= y < y1):
        return None
    mid = (y0 + y1) / 2
    if y < mid:
        return (x - x0) * Z_SC + Z_X[0], (y - y0) * Z_SC + Z_TOP
    return (x - x0) * Z_SC + Z_X[1], (y - mid) * Z_SC + Z_TOP

C2_ORDER = ["150", "140", "130", "121", "112"]
C2_X0 = 130
C2_SC = 1280 / 1350
def c2_start():
    st, x = {}, C2_X0
    for n in C2_ORDER:
        m = [mm for mm in MODULES if mm[0] == n][0]
        st[n] = x
        x += m[2] - m[1]
    return st
def pc2(x, y):
    if not (B_SRC[1] <= y < B_SRC[3]):
        return None
    for n, x0, x1 in MODULES:
        if x0 <= x < x1:
            nx = c2_start()[n] + (x - x0)
            return (nx - C2_X0) * C2_SC, (y - B_SRC[1]) * C2_SC + B_Y
    return None

PAGES = [  # name, fn, transform, plug diameter, tail, hit radius
    ("A", 0, pa, 21, 18, 16),
    ("B", 1, pb, 25, 22, 19),
    ("Z", 2, pz, 36, 30, 34),
]
# the CASES tab's two cases: plugin pages 3 (case 1, laid out as RACK B) and 4 (case 2)
CASE_PAGES = [("C1", pb, 25, 22, 19), ("C2", pc2, 24, 21, 18)]

# ---- parameters (must match src/PatchLab.cpp) -------------------------------------------------------------------------------
def param_ids(nj):
    ids = ["status", "mode", "beads_on", "clear", "cal_yinv", "cal_inset", "anim", "anim_rate", "rename",
           "tax", "tay", "tbx", "tby", "tzx", "tzy", "drag_x", "drag_y", "drag_vis", "beads_vis",
           "sl1", "sl2", "sl3", "kn1", "kn2"]
    for i in range(N_BEADS):
        ids += ["bx%02d" % i, "by%02d" % i]
    ids += ["j%03d" % i for i in range(nj)]
    ids += ["st%03d" % i for i in range(N_STRESS)]
    ids += ["lift", "case_view", "tcx", "tcy"]
    ids += ["vj%03d" % i for i in range(nj)]
    ids += ["f%03d" % i for i in range(N_TOTAL - len(ids))]
    return ids

# ---- drawing --------------------------------------------------------------------------------------------------------------
def font(px):
    return ImageFont.truetype(FONT, px)

def plug(d, cx, cy, dia, colour, ss=4):
    """A moulded mini-jack plug seen from the front: shaded body, darker strain-relief ring, a highlight."""
    r = dia / 2
    for i in range(int(r * ss), 0, -1):          # radial shading
        t = i / (r * ss)
        k = 0.55 + 0.45 * (1 - t) ** 0.6
        c = tuple(min(255, int(v * k + 18 * (1 - t))) for v in colour)
        d.ellipse((cx - i, cy - i, cx + i, cy + i), fill=c + (255,))
    d.ellipse((cx - r * ss, cy - r * ss, cx + r * ss, cy + r * ss), outline=(0, 0, 0, 200), width=max(1, ss))
    ri = r * 0.45 * ss
    d.ellipse((cx - ri, cy - ri, cx + ri, cy + ri), outline=tuple(int(v * 0.45) for v in colour) + (255,), width=max(1, ss))
    hl = r * 0.35 * ss
    d.ellipse((cx - r * 0.55 * ss - hl / 2, cy - r * 0.6 * ss - hl / 2, cx - r * 0.55 * ss + hl / 2, cy - r * 0.6 * ss + hl / 2), fill=(255, 255, 255, 90))

def cable(d, x0, y0, x1, y1, w, colour, ss=4):
    d.line((x0, y0, x1, y1), fill=tuple(int(v * 0.5) for v in colour) + (255,), width=int(w * ss))
    d.line((x0, y0, x1, y1), fill=colour + (255,), width=max(1, int(w * ss * 0.6)))

def jack_strip(dia, tail):
    """Film strip for one jack: empty, plug colour x tail direction, stacked plug per colour, hover ring, selected ring."""
    box = int(math.ceil(dia + 2 * tail + 4))
    ss = 4
    strip = Image.new("RGBA", (box, box * N_FRAMES), (0, 0, 0, 0))
    def frame(draw_fn):
        im = Image.new("RGBA", (box * ss, box * ss), (0, 0, 0, 0))
        draw_fn(ImageDraw.Draw(im), box * ss / 2)
        return im.resize((box, box), Image.LANCZOS)
    for c, col in enumerate(COLOURS):
        for k in range(N_DIR):
            a = math.radians(k * 45)
            def fn(d, m, a=a, col=col):
                cable(d, m, m, m + math.cos(a) * (dia / 2 + tail) * ss, m + math.sin(a) * (dia / 2 + tail) * ss, dia * 0.32, col)
                plug(d, m, m, dia, col)
            strip.alpha_composite(frame(fn), (0, box * (FR_SINGLE + c * N_DIR + k)))
        def fs(d, m, col=col):
            cable(d, m, m, m, m + (dia / 2 + tail) * ss, dia * 0.32, col)
            plug(d, m + dia * 0.12 * ss, m + dia * 0.12 * ss, dia, (60, 60, 64))
            plug(d, m - dia * 0.05 * ss, m - dia * 0.05 * ss, dia * 0.9, col)
        strip.alpha_composite(frame(fs), (0, box * (FR_STACK + c)))
    def ring(colour):
        def fn(d, m):
            r = dia * 0.62 * ss
            d.ellipse((m - r, m - r, m + r, m + r), outline=colour, width=int(3 * ss))
        return fn
    strip.alpha_composite(frame(ring((255, 220, 40, 255))), (0, box * FR_HOVER))
    strip.alpha_composite(frame(ring((60, 230, 255, 255))), (0, box * FR_SEL))
    return strip, box

def dot(dia, colour, alpha=255):
    ss = 4
    im = Image.new("RGBA", (int(dia * ss) + 4, int(dia * ss) + 4), (0, 0, 0, 0))
    d = ImageDraw.Draw(im)
    m = im.width / 2
    for i in range(int(dia * ss / 2), 0, -1):
        t = i / (dia * ss / 2)
        k = 0.5 + 0.5 * (1 - t) ** 0.5
        d.ellipse((m - i, m - i, m + i, m + i), fill=tuple(int(v * k) for v in colour) + (alpha,))
    return im.resize((int(dia) + 1, int(dia) + 1), Image.LANCZOS)

def button_img(text, w, h, on):
    im = Image.new("RGBA", (w, h), (0, 0, 0, 0))
    d = ImageDraw.Draw(im)
    d.rounded_rectangle((1, 1, w - 2, h - 2), 6, fill=(230, 120, 30, 255) if on else (58, 58, 62, 255), outline=(200, 200, 200, 255))
    f = font(int(h * 0.42))
    tw = d.textlength(text, font=f)
    d.text(((w - tw) / 2, h * 0.24), text, font=f, fill=(0, 0, 0, 255) if on else (230, 230, 230, 255))
    return im

# ---- TUI.json helpers (shape as in the SDK's ui-reference, key order matters) --------------------------------------------
def B(x, y, w, h):
    return "%d %d %d %d" % (round(x), round(y), round(w), round(h))

def entry(name, typ, data, b, ind=None, focus="No"):
    bd = {"version": 2 if ind else 1, "acceptsHWFocus": focus, "showWhenDataModelInvalid": "Show", "whenVisible": "Always",
          "boundsType": "Absolute", "bounds": b}
    if ind:
        bd["additionalInvalidatingHandles"] = ind
    return {"version": 2, "componentData": {"version": 1, "name": name, "type": typ, "data": data},
            "handle remapping": {"version": 1, "map": []}, "bounds": bd}

def bg(colour="0"):
    return {"version": 1, "focussed": {"version": 1, "colour": colour, "image": ""}, "unfocussed": {"version": 1, "colour": colour, "image": ""}}

def component(children, actions=None, background=None):
    return {"version": 2, "actions": actions or [], "backgroundData": background or bg(), "ignoreMousePresses": False,
            "disableCoarseDataWheel": False, "componentsData": children}

def act(on, handler, extra=""):
    return {"version": 1, "onAction": on, "handler": handler, "handleName": "Data", "additionalData": extra}

def image(name, file, b, handle=None, frames=None, ind=None):
    if handle:
        data = {"version": 2, "imageType": "FilmStrip", "colour": "0", "image": file, "numFrames": frames, "handleName": handle}
    else:
        data = {"version": 2, "imageType": "Regular", "colour": "0", "image": file}
    return entry(name, "Image", data, b, ind)

def xypad(name, hx, hy, puck, b, ind=None):
    return entry(name, "XYPad", {"version": 1, "xPositionHandle": hx, "yPositionHandle": hy, "image": puck}, b, ind)

def button(name, on, off, handle, b, bid=1, n=1, gesture="Instant"):
    return entry(name, "Button", {"version": 2, "onImage": on, "offImage": off, "buttonId": bid, "numButtonsInGroup": n,
                                  "handleName": handle, "gestureBehaviour": gesture}, b)

def label(handle, b, h=15.0, colour="ffffd84a"):
    style = {"version": 1, "font": {"version": 1, "name": "Titillium Web", "style": "SemiBold", "height": h}, "colour": colour,
             "justification": "horizontallyLeft verticallyCentred", "case": "Original"}
    return entry("status", "Label", {"version": 1, "textStyle": style, "type": "Value", "handleName": handle}, b)

DEFS = {}
def fader_def(strip, w, h, frames, orient):
    key = "ctl_" + os.path.splitext(strip)[0]
    focus = entry("focus", "Focus", {"version": 1, "backgroundColour": "00000000", "outlineColour": "ffee7824", "backgroundInset": 2.0,
                                     "outlineThickness": 2.0}, B(-3, -3, w + 6, h + 6))
    focus["bounds"]["whenVisible"] = "WhenFocussed"
    DEFS[key] = component([focus, entry("strip", "Knob", {"version": 3, "knobType": "FilmStrip", "filmStrip": strip, "numFrames": frames,
                                                         "invert": False, "dragOrientation": orient, "handleName": "Data"}, B(0, 0, w, h))],
                          actions=[act("Mouse Down", "Q-Link"), act("Double Click", "Show Overlay", "knob overlay")])
    return key

def control(key_def, param, b):
    e = entry(param, key_def, {"version": 1, "handleName": "Data"}, b, focus="Yes")
    e["handle remapping"]["map"] = [{"key": "Data", "value": param}]
    return e

def save(im, name):
    im.save(os.path.join(OUT, name), optimize=True)
    return name

# ---- build ----------------------------------------------------------------------------------------------------------------
def main():
    os.makedirs(OUT, exist_ok=True)
    for f in os.listdir(OUT):
        os.remove(os.path.join(OUT, f))
    photo = Image.open(PHOTO).convert("RGB")
    jacks = find_jacks()
    nj = len(jacks)
    ids = param_ids(nj)
    P = {k: "Parameter %d" % i for i, k in enumerate(ids)}
    print(nj, "jacks,", len(ids), "parameters")

    # backgrounds
    a = Image.new("RGB", (W, H), (34, 30, 28))
    a.paste(photo.crop(A_SRC).resize((round((A_SRC[2] - A_SRC[0]) * A_SC), H), Image.LANCZOS), (A_X, 0))
    b = Image.new("RGB", (W, H), (24, 24, 26))
    b.paste(photo.crop(B_SRC).resize((W, round((B_SRC[3] - B_SRC[1]) * B_SC)), Image.LANCZOS), (0, B_Y))
    z = Image.new("RGB", (W, H), (24, 24, 26))
    x0, y0, x1, y1 = Z_SRC
    mid = (y0 + y1) // 2
    for half, (sy0, sy1), xo in ((0, (y0, mid), Z_X[0]), (1, (mid, y1), Z_X[1])):
        z.paste(photo.crop((x0, sy0, x1, sy1)).resize((round((x1 - x0) * Z_SC), round((sy1 - sy0) * Z_SC)), Image.LANCZOS), (xo, Z_TOP))
    bgs = {"A": save(a, "bg_a.jpg".replace(".jpg", ".png")), "B": save(b, "bg_b.png"), "Z": save(z, "bg_z.png")}

    # geometry.h
    geo = ["// generated by tools/make_spike.py: jack positions per page (page pixels), -1 = not on that page", "#pragma once",
           "namespace geo {", "constexpr int kJacksPerCase = %d;" % nj, "constexpr int kNumJacks = %d;" % (2 * nj), "constexpr int kNumPages = 5;", "constexpr int kNumBeads = %d;" % N_BEADS,
           "constexpr int kNumStress = %d;" % N_STRESS, "constexpr int kNumParams = %d;" % len(ids),
           "constexpr int kFrSingle = %d, kFrStack = %d, kFrHover = %d, kFrSel = %d, kNumFrames = %d, kNumColours = %d;" % (FR_SINGLE, FR_STACK, FR_HOVER, FR_SEL, N_FRAMES, len(COLOURS)),
           "constexpr float kHitR[kNumPages] = {%s};" % ", ".join("%d.f" % r for r in [p[5] for p in PAGES] + [c[4] for c in CASE_PAGES]),
           "struct Jack { const char *module; int caseNo; float x[kNumPages], y[kNumPages]; };", "constexpr Jack kJacks[kNumJacks] = {"]
    for case in range(2):
        for x, y in jacks:
            tfs = [p[2] for p in PAGES] + [pb, None] if case == 0 else [None, None, None, None, pc2]
            xs, ys = [], []
            for tf in tfs:
                p = tf(x, y) if tf else None
                xs.append("%.1ff" % p[0] if p else "-1.f")
                ys.append("%.1ff" % p[1] if p else "-1.f")
            geo.append('  {"%s", %d, {%s}, {%s}},' % (jack_name(x, y), case, ", ".join(xs), ", ".join(ys)))
    geo += ["};", "constexpr const char *kParamIds[kNumParams] = {"]
    geo += ['  "%s",' % i for i in ids]
    geo += ["};", "} // namespace geo", ""]
    open(os.path.join(ROOT, "src", "geometry.h"), "w").write("\n".join(geo))

    # shared images
    bon, boff = {}, {}
    def btn(text, w=110, h=34):
        k = text.lower().replace(" ", "_").replace("/", "_")
        if k not in bon:
            bon[k] = save(button_img(text, w, h, True), "btn_%s_on.png" % k)
            boff[k] = save(button_img(text, w, h, False), "btn_%s_off.png" % k)
        return bon[k], boff[k]
    touch_puck = Image.new("RGBA", (6, 6), (255, 255, 255, 3))
    save(touch_puck, "touch_puck.png")

    replacements = [{"key": P["mode"], "value": ["Both", "Drag", "Tap"]}, {"key": P["case_view"], "value": ["Case 1", "Case 2"]}, {"key": P["cal_inset"], "value": ["0", "8", "16", "24"]},
                    {"key": P["anim_rate"], "value": ["1 Hz", "2 Hz", "5 Hz", "10 Hz"]}]
    for k in ("beads_on", "clear", "cal_yinv", "anim", "rename", "drag_vis", "beads_vis", "lift"):
        replacements.append({"key": P[k], "value": ["Off", "On"]})

    def toolbar(kids, x, y, vertical):
        items = [("BOTH", "mode", 0, 3), ("DRAG", "mode", 1, 3), ("TAP", "mode", 2, 3), ("LIFT", "lift", 1, 1), ("BEADS", "beads_on", 1, 1),
                 ("CLEAR", "clear", 1, 1), ("Y INV", "cal_yinv", 1, 1)]
        for i, (t, k, bid, n) in enumerate(items):
            on, off = btn(t, 50 if vertical else 70, 30)
            bx, by = (x, y + i * 38) if vertical else (x + i * 76, y)
            g = "Hold" if k == "clear" else "Instant"
            kids.append(button("%s %d" % (k, bid), on, off, ("ResetOnGestureEnd/" + P[k]) if k == "clear" else P[k], B(bx, by, 50 if vertical else 70, 30), bid, n, g))
        for i, t in enumerate(["0", "8", "16", "24"]):
            on, off = btn("I" + t, 50 if vertical else 40, 30)
            bx, by = (x, y + (len(items) + i) * 38) if vertical else (x + len(items) * 76 + i * 46, y)
            kids.append(button("inset %d" % i, on, off, P["cal_inset"], B(bx, by, 50 if vertical else 40, 30), i, 4))

    tabs, qmap = [], []
    for name, fn, tf, dia, tail, hr in PAGES:
        kids = [image("bg", bgs[name], B(0, 0, W, H))]
        # beads (the cable being dragged / the last cable), under everything that is touched
        bead = save(dot(dia * 0.34, (214, 40, 40)), "bead_%s.png" % name.lower())
        for i in range(N_BEADS):
            kids.append(xypad("bead %d" % i, P["bx%02d" % i], P["by%02d" % i], bead, B(0, 0, W, H), ind=["IndexedEnabling/1/2/" + P["beads_vis"]]))
        # jacks
        strip, box = jack_strip(dia, tail)
        sname = save(strip, "jack_%s.png" % name.lower())
        for j, (x, y) in enumerate(jacks):
            p = tf(x, y)
            if p:
                kids.append(image("jack %d" % j, sname, B(p[0] - box / 2, p[1] - box / 2, box, box), P["j%03d" % j], N_FRAMES))
        # the plug in the finger
        pk = Image.new("RGBA", (int(dia * 3), int(dia * 3)), (0, 0, 0, 0))
        big = Image.new("RGBA", (pk.width * 4, pk.height * 4), (0, 0, 0, 0))
        d = ImageDraw.Draw(big)
        m = big.width / 2
        cable(d, m, m, m, big.height, dia * 0.32, (214, 40, 40))
        plug(d, m, m, dia * 1.15, (214, 40, 40))
        pk = big.resize(pk.size, Image.LANCZOS)
        kids.append(xypad("drag plug", P["drag_x"], P["drag_y"], save(pk, "drag_%s.png" % name.lower()), B(0, 0, W, H),
                          ind=["IndexedEnabling/1/2/" + P["drag_vis"]]))
        # the touch pad: over the art, under the controls
        kids.append(xypad("touch", "ResetOnGestureEnd/" + P["t%sx" % name.lower()], "ResetOnGestureEnd/" + P["t%sy" % name.lower()],
                          "touch_puck.png", B(0, 0, W, H)))
        # controls on top
        if name == "B":
            fw, fh = 26, 84
            fstrip = Image.new("RGBA", (fw, fh * 64), (0, 0, 0, 0))
            cap = photo.crop((698, 310, 722, 330)).resize((fw - 2, 18), Image.LANCZOS)
            for f in range(64):
                im = Image.new("RGBA", (fw, fh), (88, 88, 88, 255))
                d = ImageDraw.Draw(im)
                d.rectangle((fw / 2 - 3, 6, fw / 2 + 3, fh - 6), fill=(12, 12, 12, 255))
                yy = (fh - 18) * (1 - f / 63)
                im.alpha_composite(cap.convert("RGBA"), (1, int(yy)))
                fstrip.alpha_composite(im, (0, f * fh))
            key = fader_def(save(fstrip, "fader.png"), fw, fh, 64, "Vertical")
            for i, px in enumerate((710, 748, 784)):
                q = pb(px, 300)
                kids.append(control(key, P["sl%d" % (i + 1)], B(q[0] - fw / 2, q[1] - fh / 2, fw, fh)))
            kr = 24
            kn = photo.crop((728 - kr, 505 - kr, 728 + kr, 505 + kr)).convert("RGBA")
            mask = Image.new("L", kn.size, 0)
            ImageDraw.Draw(mask).ellipse((1, 1, kn.width - 2, kn.height - 2), fill=255)
            kn.putalpha(mask)
            ks = int(kr * 2 * B_SC)
            kstrip = Image.new("RGBA", (ks, ks * 64), (0, 0, 0, 0))
            for f in range(64):
                kstrip.alpha_composite(kn.rotate(135 - 270 * f / 63, Image.BICUBIC).resize((ks, ks), Image.LANCZOS), (0, f * ks))
            kkey = fader_def(save(kstrip, "knob.png"), ks, ks, 64, "Vertical")
            for i, px in enumerate((728, 843)):
                q = pb(px, 505)
                kids.append(control(kkey, P["kn%d" % (i + 1)], B(q[0] - ks / 2, q[1] - ks / 2, ks, ks)))
        if name == "A":
            toolbar(kids, 5, 24, True)
            kids.append(label(P["status"], B(70, 0, 1140, 15), h=13.0))
        elif name == "B":
            toolbar(kids, 6, 8, False)
            kids.append(label(P["status"], B(724, 6, 552, 34), h=13.0))
        else:
            toolbar(kids, 6, 6, False)
            kids.append(label(P["status"], B(724, 4, 552, 14), h=12.0))
        tabs.append({"version": 1, "tabName": "RACK " + name if name != "Z" else "ZOOM", "fnKeyIndex": fn, "fnKeySubIndex": 0,
                     "componentDefinition": component(kids, background=bg("ff181818")), "qlinkBoundsData": []})
        ql = {"Q-Link %d" % (i + 1): -1 for i in range(16)}
        for i, k in enumerate(["sl1", "sl2", "sl3", "kn1", "kn2"]):
            ql["Q-Link %d" % (i + 1)] = ids.index(k)
        qmap.append({"Tab": len(tabs), "SubTab": 1, "Bank Direction": "RowTopDown", "Q-Links": ql})

    # CASES: one tab, two cases; the plugin shows one (case_view) and can flip it during a drag (hold the plug at the edge)
    kids = []
    c2 = Image.new("RGB", (W, H), (24, 24, 26))
    comp = Image.new("RGB", (1350, B_SRC[3] - B_SRC[1]))
    st = c2_start()
    for n, x0, x1 in MODULES:
        comp.paste(photo.crop((x0, B_SRC[1], x1, B_SRC[3])), (st[n] - C2_X0, 0))
    c2.paste(comp.resize((W, round(comp.height * C2_SC)), Image.LANCZOS), (0, B_Y))
    d2 = ImageDraw.Draw(c2)
    bg_c2 = save(c2, "bg_c2.png")
    for ci, file in enumerate([bgs["B"], bg_c2]):
        kids.append(image("case bg %d" % ci, file, B(0, 0, W, H), ind=["IndexedEnabling/%d/2/%s" % (ci, P["case_view"])]))
    for ci, (cname, tf, dia, tail, hr) in enumerate(CASE_PAGES):
        strip, box = jack_strip(dia, tail)
        sname = save(strip, "jack_%s.png" % cname.lower())
        for j, (x, y) in enumerate(jacks):
            p = tf(x, y)
            if p:
                kids.append(image("case %d jack %d" % (ci, j), sname, B(p[0] - box / 2, p[1] - box / 2, box, box), P["vj%03d" % j], N_FRAMES,
                                  ind=["IndexedEnabling/%d/2/%s" % (ci, P["case_view"])]))
    # edge zones: hold a dragged plug here to go to the other case
    for side, xx in (("l", 0), ("r", W - 34)):
        ez = Image.new("RGBA", (34, 576), (255, 210, 60, 40))
        de = ImageDraw.Draw(ez)
        cx = 17
        for yy in (200, 288, 376):
            de.polygon([(cx + (8 if side == "l" else -8), yy - 12), (cx + (-8 if side == "l" else 8), yy), (cx + (8 if side == "l" else -8), yy + 12)], fill=(255, 220, 80, 200))
        kids.append(image("edge " + side, save(ez, "edge_%s.png" % side), B(xx, B_Y, 34, 576)))
    pk = Image.open(os.path.join(OUT, "drag_b.png"))
    kids.append(xypad("drag plug", P["drag_x"], P["drag_y"], "drag_b.png", B(0, 0, W, H), ind=["IndexedEnabling/1/2/" + P["drag_vis"]]))
    kids.append(xypad("touch", "ResetOnGestureEnd/" + P["tcx"], "ResetOnGestureEnd/" + P["tcy"], "touch_puck.png", B(0, 0, W, H)))
    for i, (t, k, bid, n) in enumerate([("BOTH", "mode", 0, 3), ("DRAG", "mode", 1, 3), ("TAP", "mode", 2, 3), ("LIFT", "lift", 1, 1), ("CLEAR", "clear", 1, 1),
                                        ("CASE 1", "case_view", 0, 2), ("CASE 2", "case_view", 1, 2)]):
        on, off = btn(t, 70, 30)
        g = "Hold" if k == "clear" else "Instant"
        kids.append(button("%s %d" % (k, bid), on, off, ("ResetOnGestureEnd/" + P[k]) if k == "clear" else P[k], B(6 + i * 76, 8, 70, 30), bid, n, g))
    kids.append(label(P["status"], B(544, 6, 732, 34), h=13.0))
    tabs.append({"version": 1, "tabName": "CASES", "fnKeyIndex": 4, "fnKeySubIndex": 0,
                 "componentDefinition": component(kids, background=bg("ff181818")), "qlinkBoundsData": []})
    qmap.append({"Tab": 5, "SubTab": 1, "Bank Direction": "RowTopDown", "Q-Links": {"Q-Link %d" % (i + 1): -1 for i in range(16)}})

    # STRESS
    kids = []
    strip, box = jack_strip(18, 12)
    sname = save(strip, "jack_s.png")
    cols = 25
    for i in range(N_STRESS):
        x, y = 20 + (i % cols) * 50, 60 + (i // cols) * 46
        kids.append(image("st %d" % i, sname, B(x, y, box, box), P["st%03d" % i], N_FRAMES))
    for i, (t, k, bid, n) in enumerate([("ANIM", "anim", 1, 1), ("RENAME", "rename", 1, 1)]):
        on, off = btn(t)
        kids.append(button(k, on, off, P[k], B(10 + i * 120, 8, 110, 34), bid, n))
    for i, t in enumerate(["1 Hz", "2 Hz", "5 Hz", "10 Hz"]):
        on, off = btn(t, 70)
        kids.append(button("rate %d" % i, on, off, P["anim_rate"], B(260 + i * 78, 8, 70, 34), i, 4))
    kids.append(label(P["status"], B(660, 6, 616, 34)))
    tabs.append({"version": 1, "tabName": "STRESS", "fnKeyIndex": 3, "fnKeySubIndex": 0,
                 "componentDefinition": component(kids, background=bg("ff202022")), "qlinkBoundsData": []})
    fill0 = ids.index("f000")
    qmap.insert(3, {"Tab": 4, "SubTab": 1, "Bank Direction": "RowTopDown", "Q-Links": {"Q-Link %d" % (i + 1): fill0 + i for i in range(16)}})

    tabs.sort(key=lambda t: t["fnKeyIndex"])
    # the knob overlay used by the controls' double tap
    DEFS["knob overlay"] = component([entry("overlay", "KnobOverlay", None, "0 0 1280 800", focus="Yes")])
    ov = DEFS["knob overlay"]["componentsData"][0]
    ov["componentData"]["data"] = "__OVERLAY__"
    tui = {"pageData": {"version": 1, "componentDefinitions": {"version": 2, "importFiles": [],
                                                                 "localComponentDefinitions": [{"key": k, "value": v} for k, v in DEFS.items()]},
                        "replacementStrings": replacements, "info": {"version": 1, "type": "CompleteDescription"}, "tabs": tabs}}
    text = json.dumps(tui, indent=1)
    # the overlay's data has a duplicate "version" key (ui-reference 1.8), which a Python dict cannot hold
    text = text.replace('"__OVERLAY__"', '{"version": 2, "version": 1, "actions": [{"version": 1, "onAction": "Focus Lost", "handler": "Focus Lost", '
                        '"handleName": "Focus Lost", "additionalData": ""}], "overlayType": "Knob With Header", "scaleType": "Linear", '
                        '"polarityType": "Unipolar", "showMinusSign": true, "handleName": "Data"}')
    open(os.path.join(OUT, "TUI.json"), "w").write(text)
    q = {"version": 4, "info": {"version": 1, "type": "CompleteDescription"}, "Screen Mode Q-Links": {"version": 4, "map": qmap},
         "Program Mode Q-Links": {"Q-Link %d" % (i + 1): -1 for i in range(16)}}
    json.dump(q, open(os.path.join(OUT, "Q-Links.json"), "w"), indent=1)
    print("skins/ written:", len(os.listdir(OUT)), "files")

if __name__ == "__main__":
    main()
