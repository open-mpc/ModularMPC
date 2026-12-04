#!/usr/bin/env python3
"""Patch Lab (device test for the modular plugin): skins/ + src/geometry.h from the case photo.

LOCAL TEST ONLY: the pages use a photo of a real case (Roland marks visible), so skins/ and the built package must never be
committed or published (spike/.gitignore). The real plugin draws its own panels.

One RACK tab (two cases, the planned layout) to compare cable looks: TAILS (32-direction drooping tails), FULL (cables as dot
chains, redrawn only on patch/case changes) and MAP (the panel dimmed behind all cables).
    python3 tools/make_spike.py <photo 1.jpg>
"""
import json, math, os, subprocess, sys
from PIL import Image, ImageDraw, ImageFilter, ImageFont

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
OUT = os.path.join(ROOT, "skins")
W, H = 1280, 628
PHOTO = sys.argv[1] if len(sys.argv) > 1 else os.path.expanduser("~/roms/roland/100m/1.jpg")
FONT = "/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf"
N_POOL = 112                       # chain pucks per colour, shared by that colour's cables
N_HELD = 32                        # pucks of the cable in the finger, per colour
COLOURS = [(214, 40, 40), (240, 200, 30), (40, 110, 220), (40, 170, 70)]
NC = len(COLOURS)
N_DIR = 32
BOX = 86                           # jack film strip frame: 143 frames x 86 = 12298 px (MPC drifts above 16384)
FR_SINGLE = 1                      # 1 + colour*32 + dir: plug with a tail
FR_PLAIN = FR_SINGLE + NC * N_DIR  # + colour: plug alone (its cable is drawn as a chain)
FR_STACK = FR_PLAIN + NC           # + colour: stacked plugs with a tail down
FR_STACKP = FR_STACK + NC          # + colour: stacked plugs alone
FR_HOVER = FR_STACKP + NC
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
B_SRC, B_SC, B_Y = (130, 140, 1475, 745), 1280 / 1345, 46
def pb(x, y):
    if not (B_SRC[0] <= x < B_SRC[2] and B_SRC[1] <= y < B_SRC[3]):
        return None
    return (x - B_SRC[0]) * B_SC, (y - B_SRC[1]) * B_SC + B_Y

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

# case 1 and case 2: name, transform, plug diameter, hit radius
CASE_PAGES = [("C1", pb, 25, 19), ("C2", pc2, 24, 18)]

# ---- parameters (must match src/PatchLab.cpp) -------------------------------------------------------------------------------
def param_ids(nj):
    ids = ["status", "mode", "lift", "clear", "demo", "cables", "map", "case_view", "tcx", "tcy", "drag_x", "drag_y", "drag_col"]
    ids += ["pv%d" % c for c in range(NC)]
    ids += ["hv%d" % c for c in range(NC)]
    ids += ["vj%03d" % i for i in range(nj)]
    for c in range(NC):
        for i in range(N_POOL):
            ids += ["p%d_%03dx" % (c, i), "p%d_%03dy" % (c, i)]
    for c in range(NC):
        for i in range(N_HELD):
            ids += ["h%d_%02dx" % (c, i), "h%d_%02dy" % (c, i)]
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

def tail(d, m, angle, dia, colour, ss=4):
    """A short drooping cable end: leaves the plug exactly towards `angle`, then sags a little."""
    reach = BOX / 2 - 7                     # from the jack centre; leaves room for the droop and the cable's width
    ux, uy = math.cos(angle), math.sin(angle)
    droop = 5.0 * (1 - max(0.0, -uy) * 0.5)
    c = (m + ux * reach * 0.62 * ss, m + uy * reach * 0.62 * ss)
    e = (m + ux * reach * ss, min(m + (BOX / 2 - 4) * ss, m + (uy * reach + droop) * ss))
    pts = []
    for i in range(25):
        t = i / 24
        pts.append(((1 - t) ** 2 * m + 2 * t * (1 - t) * c[0] + t * t * e[0], (1 - t) ** 2 * m + 2 * t * (1 - t) * c[1] + t * t * e[1]))
    w = dia * 0.30
    for col, k in ((tuple(int(v * 0.45) for v in colour), 1.0), (colour, 0.6), (tuple(min(255, v + 60) for v in colour), 0.18)):
        rr = w * k * ss / 2
        d.line(pts, fill=col + (255,), width=max(1, int(2 * rr)), joint="curve")
        d.ellipse((e[0] - rr, e[1] - rr, e[0] + rr, e[1] + rr), fill=col + (255,))

def jack_strip(dia):
    """Film strip for one jack: empty, plug with tail (colour x direction), plug alone, stacked plugs (with tail / alone), rings."""
    ss = 4
    strip = Image.new("RGBA", (BOX, BOX * N_FRAMES), (0, 0, 0, 0))
    def put(index, draw_fn):
        im = Image.new("RGBA", (BOX * ss, BOX * ss), (0, 0, 0, 0))
        draw_fn(ImageDraw.Draw(im), BOX * ss / 2)
        strip.alpha_composite(im.resize((BOX, BOX), Image.LANCZOS), (0, BOX * index))
    for c, col in enumerate(COLOURS):
        for k in range(N_DIR):
            def fn(d, m, a=2 * math.pi * k / N_DIR, col=col):
                tail(d, m, a, dia, col)
                plug(d, m, m, dia, col)
            put(FR_SINGLE + c * N_DIR + k, fn)
        put(FR_PLAIN + c, lambda d, m, col=col: plug(d, m, m, dia, col))
        def stack(d, m, col=col, with_tail=True):
            if with_tail:
                tail(d, m, math.pi / 2, dia, col)
            plug(d, m + dia * 0.12 * ss, m + dia * 0.12 * ss, dia, (60, 60, 64))
            plug(d, m - dia * 0.05 * ss, m - dia * 0.05 * ss, dia * 0.9, col)
        put(FR_STACK + c, stack)
        put(FR_STACKP + c, lambda d, m, col=col: stack(d, m, col, False))
    def ring(colour):
        def fn(d, m):
            r = dia * 0.62 * ss
            d.ellipse((m - r, m - r, m + r, m + r), outline=colour, width=int(3 * ss))
        return fn
    put(FR_HOVER, ring((255, 220, 40, 255)))
    put(FR_SEL, ring((60, 230, 255, 255)))
    return strip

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

    # geometry.h
    geo = ["// generated by tools/make_spike.py: jack positions per case (page pixels), -1 = not shown", "#pragma once",
           "namespace geo {", "constexpr int kJacksPerCase = %d;" % nj, "constexpr int kNumJacks = %d;" % (2 * nj),
           "constexpr int kPool = %d, kHeld = %d;" % (N_POOL, N_HELD), "constexpr int kNumParams = %d;" % len(ids),
           "constexpr int kNumColours = %d, kNumDirs = %d;" % (NC, N_DIR),
           "constexpr int kFrSingle = %d, kFrPlain = %d, kFrStack = %d, kFrStackPlain = %d, kFrHover = %d, kFrSel = %d, kNumFrames = %d;"
           % (FR_SINGLE, FR_PLAIN, FR_STACK, FR_STACKP, FR_HOVER, FR_SEL, N_FRAMES),
           "constexpr float kHitR[2] = {%s};" % ", ".join("%d.f" % c[3] for c in CASE_PAGES),
           "struct Jack { const char *module; int caseNo; float x, y; };", "constexpr Jack kJacks[kNumJacks] = {"]
    for case in range(2):
        for x, y in jacks:
            p = CASE_PAGES[case][1](x, y)
            geo.append('  {"%s", %d, %s, %s},' % (jack_name(x, y), case, "%.1ff" % p[0] if p else "-1.f", "%.1ff" % p[1] if p else "-1.f"))
    geo += ["};", "constexpr const char *kParamIds[kNumParams] = {"]
    geo += ['  "%s",' % i for i in ids]
    geo += ["};", "} // namespace geo", ""]
    open(os.path.join(ROOT, "src", "geometry.h"), "w").write("\n".join(geo))

    bon, boff = {}, {}
    def btn(text, w, h=30):
        k = text.lower().replace(" ", "_")
        if k not in bon:
            bon[k] = save(button_img(text, w, h, True), "btn_%s_on.png" % k)
            boff[k] = save(button_img(text, w, h, False), "btn_%s_off.png" % k)
        return bon[k], boff[k]
    save(Image.new("RGBA", (6, 6), (255, 255, 255, 3)), "touch_puck.png")

    replacements = [{"key": P["mode"], "value": ["Both", "Drag", "Tap"]}, {"key": P["case_view"], "value": ["Case 1", "Case 2"]},
                    {"key": P["cables"], "value": ["Tails", "Full"]}, {"key": P["drag_col"], "value": ["Off", "Red", "Yellow", "Blue", "Green"]}]
    for k in ["lift", "clear", "demo", "map"] + ["pv%d" % c for c in range(NC)] + ["hv%d" % c for c in range(NC)]:
        replacements.append({"key": P[k], "value": ["Off", "On"]})

    def when(index, count, key):
        return ["IndexedEnabling/%d/%d/%s" % (index, count, P[key])]

    # draw order: panels, the MAP dimmer, cable chains, plugs (over the chain ends), the held cable and plug, the touch pad, buttons
    kids = []
    b = Image.new("RGB", (W, H), (24, 24, 26))
    b.paste(photo.crop(B_SRC).resize((W, round((B_SRC[3] - B_SRC[1]) * B_SC)), Image.LANCZOS), (0, B_Y))
    c2 = Image.new("RGB", (W, H), (24, 24, 26))
    comp = Image.new("RGB", (1350, B_SRC[3] - B_SRC[1]))
    st = c2_start()
    for n, x0, x1 in MODULES:
        comp.paste(photo.crop((x0, B_SRC[1], x1, B_SRC[3])), (st[n] - C2_X0, 0))
    c2.paste(comp.resize((W, round(comp.height * C2_SC)), Image.LANCZOS), (0, B_Y))
    for ci, file in enumerate([save(b, "bg_c1.png"), save(c2, "bg_c2.png")]):
        kids.append(image("case bg %d" % ci, file, B(0, 0, W, H), ind=when(ci, 2, "case_view")))
    kids.append(image("dim", save(Image.new("RGBA", (W, H - B_Y), (0, 0, 0, 165)), "dim.png"), B(0, B_Y, W, H - B_Y), ind=when(1, 2, "map")))
    beads = [save(dot(11, col), "bead_%d.png" % c) for c, col in enumerate(COLOURS)]
    for c in range(NC):
        for i in range(N_POOL):
            kids.append(xypad("chain %d %d" % (c, i), P["p%d_%03dx" % (c, i)], P["p%d_%03dy" % (c, i)], beads[c], B(0, 0, W, H),
                              ind=when(1, 2, "pv%d" % c)))
    for ci, (cname, tf, dia, hr) in enumerate(CASE_PAGES):
        sname = save(jack_strip(dia), "jack_%s.png" % cname.lower())
        for j, (x, y) in enumerate(jacks):
            p = tf(x, y)
            if p:
                kids.append(image("case %d jack %d" % (ci, j), sname, B(p[0] - BOX / 2, p[1] - BOX / 2, BOX, BOX), P["vj%03d" % j], N_FRAMES,
                                  ind=when(ci, 2, "case_view")))
    # edge zones: hold a dragged plug here to go to the other case
    for side, xx in (("l", 0), ("r", W - 34)):
        ez = Image.new("RGBA", (34, 576), (255, 210, 60, 40))
        de = ImageDraw.Draw(ez)
        cx = 17
        for yy in (200, 288, 376):
            k = 8 if side == "l" else -8
            de.polygon([(cx + k, yy - 12), (cx - k, yy), (cx + k, yy + 12)], fill=(255, 220, 80, 200))
        kids.append(image("edge " + side, save(ez, "edge_%s.png" % side), B(xx, B_Y, 34, 576)))
    for c in range(NC):
        for i in range(N_HELD):
            kids.append(xypad("held %d %d" % (c, i), P["h%d_%02dx" % (c, i)], P["h%d_%02dy" % (c, i)], beads[c], B(0, 0, W, H),
                              ind=when(1, 2, "hv%d" % c)))
    for c, col in enumerate(COLOURS):
        big = Image.new("RGBA", (36 * 4, 36 * 4), (0, 0, 0, 0))
        plug(ImageDraw.Draw(big), 72, 72, 30, col)
        kids.append(xypad("drag plug %d" % c, P["drag_x"], P["drag_y"], save(big.resize((36, 36), Image.LANCZOS), "drag_%d.png" % c), B(0, 0, W, H),
                          ind=when(c + 1, 5, "drag_col")))
    kids.append(xypad("touch", "ResetOnGestureEnd/" + P["tcx"], "ResetOnGestureEnd/" + P["tcy"], "touch_puck.png", B(0, 0, W, H)))
    row = [("BOTH", "mode", 0, 3), ("DRAG", "mode", 1, 3), ("TAP", "mode", 2, 3), ("TAILS", "cables", 0, 2), ("FULL", "cables", 1, 2),
           ("MAP", "map", 1, 1), ("LIFT", "lift", 1, 1), ("DEMO", "demo", 1, 1), ("CLEAR", "clear", 1, 1), ("CASE 1", "case_view", 0, 2),
           ("CASE 2", "case_view", 1, 2)]
    x = 4
    for t, k, bid, n in row:
        on, off = btn(t, 66)
        hold = k in ("clear", "demo")
        kids.append(button("%s %d" % (k, bid), on, off, ("ResetOnGestureEnd/" + P[k]) if hold else P[k], B(x, 8, 66, 30), bid, n,
                           "Hold" if hold else "Instant"))
        x += 69
        if t in ("TAP", "LIFT", "CLEAR"):
            x += 8
    kids.append(label(P["status"], B(x + 6, 6, W - x - 10, 34), h=12.0))
    tabs = [{"version": 1, "tabName": "RACK", "fnKeyIndex": 0, "fnKeySubIndex": 0,
             "componentDefinition": component(kids, background=bg("ff181818")), "qlinkBoundsData": []}]
    qmap = [{"Tab": 1, "SubTab": 1, "Bank Direction": "RowTopDown", "Q-Links": {"Q-Link %d" % (i + 1): -1 for i in range(16)}}]
    tui = {"pageData": {"version": 1, "componentDefinitions": {"version": 2, "importFiles": [], "localComponentDefinitions": []},
                        "replacementStrings": replacements, "info": {"version": 1, "type": "CompleteDescription"}, "tabs": tabs}}
    open(os.path.join(OUT, "TUI.json"), "w").write(json.dumps(tui, indent=1))
    q = {"version": 4, "info": {"version": 1, "type": "CompleteDescription"}, "Screen Mode Q-Links": {"version": 4, "map": qmap},
         "Program Mode Q-Links": {"Q-Link %d" % (i + 1): -1 for i in range(16)}}
    json.dump(q, open(os.path.join(OUT, "Q-Links.json"), "w"), indent=1)
    print("skins/ written:", len(os.listdir(OUT)), "files,", len(kids), "widgets")

if __name__ == "__main__":
    main()
