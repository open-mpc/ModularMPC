#!/usr/bin/env python3
"""Draws a pack's cards without Blender, in the plugin's own studio look (or the pack's card_art), to see what you are making.
    python3 sdk/tools/preview_cards.py <pack folder> [card ...]      -> <pack>/build/sdk/cards/<card>.png and cards.png (all, side by side)
    python3 sdk/tools/preview_cards.py <pack folder> --touch [card ...]   -> the same with what the device adds drawn on top (see below)
Needs Pillow and the pack's build/modules.txt (sdk/tools/modcheck.py writes it). The plugin's final art is the same layout rendered
by the maintainers (Blender), so positions and print are exactly what you see here; the knobs, switches, faders, LEDs and buttons, which are
rendered parts, show as outlines at their real size (and the jacks are drawn); only the finish differs.
--touch lays the device's behaviour over the card: each control's touch box (cyan: a touch inside it goes to the control; the controls' layer lies
above the jacks'), where each Q-Link number will sit (orange, red when it has no clear place), and the panels the pack says it draws (magenta
dashes, with the gap between neighbours in mm)."""
import os, sys

HERE = os.path.dirname(os.path.abspath(__file__))
CORE = os.path.join(os.path.dirname(os.path.dirname(HERE)), "core", "tools")

def overlay(im, t, items, units, M, k):
    """The touch boxes, the Q-Link numbers and the panels with their gaps, over the card."""
    import touchcheck, panel_layout, cards as pack_cards                  # noqa: E402
    from PIL import Image, ImageDraw
    lay = Image.new("RGBA", im.size, (0, 0, 0, 0)); d = ImageDraw.Draw(lay)
    for i, b, exact in touchcheck.touch_boxes(t, items):
        d.rectangle([v * k for v in b], outline=(0, 200, 230, 255 if exact else 150), fill=(0, 200, 230, 40), width=2)
    for name, (x, y, n) in M.badge_places(t).items():
        w, h = M.BADGE_W * k, M.BADGE_H * k
        col = (230, 40, 40, 255) if n > touchcheck.BADGE_CLASH else (255, 150, 20, 255)
        d.rounded_rectangle((x * k - w / 2, y * k - h / 2, x * k + w / 2, y * k + h / 2), radius=3, fill=col)
    width = units * M.UNIT / M.PX
    boxes = (getattr(pack_cards, "panels", None) or (lambda its, w: panel_layout.panels_of(its)))(items, width)
    for b in boxes:
        x0, y0, x1, y1 = (v * k for v in b)
        for xx in range(int(x0), int(x1), 10):
            d.line((xx, y0, min(xx + 5, x1), y0), fill=(220, 40, 200, 255), width=2); d.line((xx, y1, min(xx + 5, x1), y1), fill=(220, 40, 200, 255), width=2)
        for yy in range(int(y0), int(y1), 10):
            d.line((x0, yy, x0, min(yy + 5, y1)), fill=(220, 40, 200, 255), width=2); d.line((x1, yy, x1, min(yy + 5, y1)), fill=(220, 40, 200, 255), width=2)
    for a in range(len(boxes)):                      # the gap between neighbours, written in the middle of it
        for c in range(a + 1, len(boxes)):
            A, C = boxes[a], boxes[c]
            ox, oy = min(A[2], C[2]) - max(A[0], C[0]), min(A[3], C[3]) - max(A[1], C[1])
            if oy > 1 and 0 < C[0] - A[2] < 8: d.text(((A[2] + C[0]) / 2 * k - 8, (max(A[1], C[1]) + 3) * k), "%.1f" % (C[0] - A[2]), fill=(220, 40, 200, 255))
            elif oy > 1 and 0 < A[0] - C[2] < 8: d.text(((C[2] + A[0]) / 2 * k - 8, (max(A[1], C[1]) + 3) * k), "%.1f" % (A[0] - C[2]), fill=(220, 40, 200, 255))
            elif ox > 1 and 0 < C[1] - A[3] < 8: d.text(((max(A[0], C[0]) + 3) * k, (A[3] + C[1]) / 2 * k - 5), "%.1f" % (C[1] - A[3]), fill=(220, 40, 200, 255))
            elif ox > 1 and 0 < A[1] - C[3] < 8: d.text(((max(A[0], C[0]) + 3) * k, (C[3] + A[1]) / 2 * k - 5), "%.1f" % (A[1] - C[3]), fill=(220, 40, 200, 255))
    im.paste(Image.alpha_composite(im.convert("RGBA"), lay).convert("RGB"))

def main():
    if len(sys.argv) < 2:
        sys.exit(__doc__)
    touch = "--touch" in sys.argv
    sys.argv = [a for a in sys.argv if a != "--touch"]
    pack = os.path.abspath(sys.argv[1])
    os.environ["PACK"] = pack
    if not os.path.exists(os.path.join(pack, "build", "modules.txt")):
        sys.exit("run sdk/tools/modcheck.py on the pack first (it writes build/modules.txt)")
    sys.path[:0] = [CORE, os.path.join(pack, "tools")]
    import draw, make_skin as M            # noqa: E402 (they read PACK)
    from cards import CARDS                # noqa: E402
    from PIL import Image, ImageDraw       # noqa: E402
    draw.SS = 2
    out = os.path.join(pack, "build", "sdk", "cards")
    os.makedirs(out, exist_ok=True)
    ims = []
    for t in (sys.argv[2:] or list(CARDS)):
        units, items = CARDS[t]
        own = getattr(M.PACK, "card_art", None)                    # a pack that draws its own cards
        got = own(t, items, units, M.PX) if own else None
        im = (got if got is not None else M.panel_art(t, items, units=units)).convert("RGB")
        d = ImageDraw.Draw(im)
        k = M.PX                                                   # px per mm
        ink, red = (150, 150, 160), (210, 60, 60)
        for i in items:
            if i["kind"] == "knob":
                r = i["d"] / 2 * k
                d.ellipse((i["x"] * k - r, i["y"] * k - r, i["x"] * k + r, i["y"] * k + r), outline=ink, width=2)
                d.line((i["x"] * k, i["y"] * k, i["x"] * k, i["y"] * k - r), fill=ink, width=2)
            elif i["kind"] == "switch":
                n = len(i["values"])
                hw, hh = 3.5 * k, (2.2 + 2.2 * n) * k / 2 if i.get("orient", "v") == "v" else 3.5 * k
                if i.get("orient", "v") != "v":
                    hw, hh = (2.2 + 2.2 * n) * k / 2, 3.5 * k
                d.rounded_rectangle((i["x"] * k - hw, i["y"] * k - hh, i["x"] * k + hw, i["y"] * k + hh), 4, outline=ink, width=2)
            elif i["kind"] == "slider":
                d.rounded_rectangle((i["x"] * k - 2, i["y0"] * k, i["x"] * k + 2, i["y1"] * k), 2, outline=ink, width=2)
            elif i["kind"] == "led":
                r = 2.2 * k
                d.ellipse((i["x"] * k - r, i["y"] * k - r, i["x"] * k + r, i["y"] * k + r), outline=red, width=2)
            elif i["kind"] == "button":
                r = 4.0 * k
                d.ellipse((i["x"] * k - r, i["y"] * k - r, i["x"] * k + r, i["y"] * k + r), outline=red, width=2)
        if touch:
            overlay(im, t, items, units, M, k)
        im.save(os.path.join(out, t.replace(" ", "_") + ".png"))
        ims.append(im)
        print("wrote", os.path.join(out, t.replace(" ", "_") + ".png"))
    w = sum(i.width for i in ims) + 20 * (len(ims) + 1)
    sheet = Image.new("RGB", (w, max(i.height for i in ims) + 40), (30, 29, 30))
    x = 20
    for i in ims:
        sheet.paste(i, (x, 20))
        x += i.width + 20
    sheet.save(os.path.join(out, "cards.png"))
    print("wrote", os.path.join(out, "cards.png"))

if __name__ == "__main__":
    main()
