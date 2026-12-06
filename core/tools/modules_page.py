"""The MODULES tab of the combined rack (ModularMPC): browse the modules, see what each is, queue installs and removals, and re-skin.
Design: option C of the 2026-12-07 mock-ups (list and detail pane, a filter panel, Apply and re-skin at the top).

    parameters()          the page's parameters, in table order (appended after the picker's)
    tab(P, ctx)           the tab's widgets
    The plugin side is core/src/modules_ui.h; every id here is an md_* parameter it reads or writes.

Dynamic text is a label on an int parameter whose display string the plugin supplies (as the preset list); state is a film strip on an int
parameter (frame = value); a button sets an int, or is a momentary bool the plugin counts."""
import os
from PIL import Image, ImageDraw, ImageFont

import studio
from compose_skin import B_, image, button, label

ROWS = 8                       # modules per page
NFAM = 6                       # family rows (All + up to five)
NTYPE = 9                      # type rows (All + the eight types)
SHOW = ("All", "Installed", "Available", "In my rack", "Queued")
NSHOW = len(SHOW)
STATES = 4                     # a row's dot: none, installed, to install, to remove
BAR_FRAMES = 65                # the allowance bar: 0 .. 64 types
MAXMODS = 64                   # the thumbnails' parameter range (module order index + 1)
TYPES = ("oscillators", "filters", "amplifiers", "envelopes", "modulators", "utilities", "sequencers", "effects")
BUTTONS = ("prev", "next", "act", "apply", "clear")          # momentary
TEXTS = ("allow", "note", "apply_txt", "act_txt", "page", "title", "title2", "sub", "text0", "text1", "text2", "text3", "ctl", "in", "out", "rack", "cost", "state")
SS = 2

# ---- geometry (px of the 1280 x 628 page) ------------------------------------------------------------------------------------------
HEAD_H = 66
FILTER = (32, 80, 236, 524)
LIST = (280, 80, 440, 524)
DETAIL = (732, 80, 516, 524)
ROW = dict(x=292, y=100, w=416, h=48, pitch=52)
APPLY = (888, 16, 360, 38)
CLEARQ = (776, 18, 100, 34)
BAR = (190, 46, 256, 12)
PREV = (296, 566, 64, 28)
NEXT = (640, 566, 64, 28)
THUMB = (752, 104, 180, 300)
ACT = (1108, 534, 120, 38)

FAMILY_COLOURS = {"SYS-M100": (214, 40, 40), "SYS-55": (236, 96, 40), "BASICS": (160, 160, 166)}
def family_colour(name):
    return FAMILY_COLOURS.get(name, (150, 150, 156))

def font(weight, px):
    return ImageFont.truetype(os.path.join(studio.FONTS, studio.FACE % weight), int(px * SS))

def parameters():
    P = [("md_sel", "int", (0, ROWS, 0)), ("md_show", "int", (0, NSHOW - 1, 0)), ("md_fam", "int", (0, NFAM - 1, 0)), ("md_type", "int", (0, NTYPE - 1, 0))]
    P += [("md_b_" + b, "bool", 0) for b in BUTTONS]
    P += [("md_t_" + t, "int", (0, 1023, 0)) for t in TEXTS]
    P += [("md_name%d" % r, "int", (0, 1023, 0)) for r in range(ROWS)]
    P += [("md_meta%d" % r, "int", (0, 1023, 0)) for r in range(ROWS)]
    P += [("md_state%d" % r, "int", (0, STATES - 1, 0)) for r in range(ROWS)]
    P += [("md_tcol%d" % r, "int", (0, len(TYPES), 0)) for r in range(ROWS)]
    P += [("md_fname%d" % r, "int", (0, 1023, 0)) for r in range(NFAM)]
    P += [("md_fcnt%d" % r, "int", (0, 1023, 0)) for r in range(NFAM)]
    P += [("md_fcol%d" % r, "int", (0, 8, 0)) for r in range(NFAM)]
    P += [("md_tcnt%d" % r, "int", (0, 1023, 0)) for r in range(NTYPE)]
    P += [("md_bar", "int", (0, BAR_FRAMES - 1, 0)), ("md_thumb", "int", (0, MAXMODS, 0)), ("md_pending", "int", (0, 1, 0))]
    return P

# ---- the filter panel's layout (shared by the background and the widgets) ----------------------------------------------------------
def show_chips():
    """[(label, x, y, w, h)]: the quick filters as chips, wrapped inside the panel."""
    x0, y0, w, _ = FILTER
    out, x, y = [], x0 + 20, y0 + 46
    f = font("SemiBold", 13)
    for k in SHOW:
        cw = int(f.getlength(k) / SS) + 26
        if x + cw > x0 + w - 12:
            x, y = x0 + 20, y + 34
        out.append((k, x, y - 14, cw, 28))
        x += cw + 6
    return out

def fam_y():
    chips = show_chips()
    return chips[-1][2] + 28 + 18            # the FAMILY heading's y
def fam_rows():
    y = fam_y() + 26
    return [(FILTER[0] + 10, y + r * 28 - 14, FILTER[2] - 20, 28) for r in range(NFAM)]
def type_y():
    return fam_rows()[-1][1] + 28 + 22
def type_rows():
    y = type_y() + 24
    return [(FILTER[0] + 10, y + r * 24 - 12, FILTER[2] - 20, 24) for r in range(NTYPE)]

# ---- drawing --------------------------------------------------------------------------------------------------------------------------
def _rr(d, box, r, fill=None, line=None, wd=1):
    x0, y0, x1, y1 = [v * SS for v in box]
    d.rounded_rectangle((x0, y0, x1, y1), r * SS, fill=fill, outline=line, width=wd * SS)

def _tx(d, x, y, s, weight="Regular", px=14, colour=None, anchor="l"):
    d.text((x * SS, y * SS), s, font=font(weight, px), fill=colour or studio.TEXT, anchor={"l": "lm", "r": "rm", "c": "mm"}[anchor])

def _hair(d, x0, y, x1):
    d.line((x0 * SS, y * SS, x1 * SS, y * SS), fill=studio.LINE, width=SS)

def _fin(im, w, h, alpha=False):
    return im.resize((w, h), Image.LANCZOS)

def _dim(c, k):
    return tuple(int(v * k) for v in c)

def background(w=1280, h=628):
    """The page: title, hairlines, the three cards and the printed words that never change."""
    im = Image.new("RGB", (w * SS, h * SS), studio.BG)
    d = ImageDraw.Draw(im)
    d.rounded_rectangle((32 * SS, 22 * SS, 36 * SS, 46 * SS), 2 * SS, fill=studio.ACCENT)
    _tx(d, 48, 34, "Modules", "SemiBold", 26)
    _hair(d, 32, HEAD_H, 1248)
    for box in (FILTER, LIST, DETAIL):
        _rr(d, (box[0], box[1], box[0] + box[2], box[1] + box[3]), 10, fill=studio.PANEL, line=studio.LINE)
    x0 = FILTER[0] + 20
    _tx(d, x0, FILTER[1] + 22, "SHOW", "SemiBold", 12, studio.MUTED)
    chips = show_chips()
    _hair(d, x0, chips[-1][2] + 28 + 8, FILTER[0] + FILTER[2] - 20)
    _tx(d, x0, fam_y(), "FAMILY", "SemiBold", 12, studio.MUTED)
    ty = fam_rows()[-1][1] + 28 + 8
    _hair(d, x0, ty, FILTER[0] + FILTER[2] - 20)
    _tx(d, x0, type_y(), "TYPE", "SemiBold", 12, studio.MUTED)
    for (x, y, rw, rh), name in zip(type_rows(), ("All types",) + tuple(t.capitalize() for t in TYPES)):
        if name != "All types":
            d.rounded_rectangle(((x + 14) * SS, (y + rh / 2 - 5) * SS, (x + 24) * SS, (y + rh / 2 + 5) * SS), 2 * SS, fill=studio.TYPE[name.lower()])
        _tx(d, x + (38 if name != "All types" else 16), y + rh / 2, name, "Regular", 14, studio.TEXT)
    # the detail card's printed labels
    dx = DETAIL[0] + 20
    for i, k in enumerate(("Controls", "Inputs", "Outputs", "In your rack", "Size")):
        _tx(d, dx, 428 + i * 26, k, "SemiBold", 13, studio.MUTED)
    _hair(d, dx, 410, DETAIL[0] + DETAIL[2] - 20)
    _hair(d, dx, 524, DETAIL[0] + DETAIL[2] - 20)
    return _fin(im, w, h)

def chip_images(w, h):
    """(on, off): a quick-filter chip; off is the outline, on the accent-tinted one."""
    out = []
    for on in (True, False):
        im = Image.new("RGBA", (w * SS, h * SS), (0, 0, 0, 0))
        d = ImageDraw.Draw(im)
        _rr(d, (1, 1, w - 1, h - 1), h / 2, fill=_dim(studio.ACCENT, 0.28) + (255,) if on else None, line=studio.ACCENT if on else (96, 95, 100))
        out.append(_fin(im, w, h))
    return out

def row_images(w, h):
    """(on, off) for a list or filter row: a tinted, outlined row when picked; a clear touch area otherwise."""
    on = Image.new("RGBA", (w * SS, h * SS), (0, 0, 0, 0))
    _rr(ImageDraw.Draw(on), (1, 1, w - 1, h - 1), 8, fill=_dim(studio.ACCENT, 0.25) + (255,), line=studio.ACCENT)
    return _fin(on, w, h), Image.new("RGBA", (w, h), (255, 255, 255, 3))

def button_images(w, h, kind):
    """(on, off, (disabled)): ghost (outline) or primary (accent); pressed is lighter."""
    out = []
    for pressed in (True, False):
        im = Image.new("RGBA", (w * SS, h * SS), (0, 0, 0, 0))
        d = ImageDraw.Draw(im)
        if kind == "primary":
            c = studio.ACCENT
            _rr(d, (1, 1, w - 1, h - 1), 8, fill=tuple(min(255, int(v * (1.18 if pressed else 1.0))) for v in c) + (255,))
        else:
            _rr(d, (1, 1, w - 1, h - 1), 8, fill=studio.RAISED + (255,) if pressed else None, line=(96, 95, 100))
        out.append(_fin(im, w, h))
    dis = Image.new("RGBA", (w * SS, h * SS), (0, 0, 0, 0))
    _rr(ImageDraw.Draw(dis), (1, 1, w - 1, h - 1), 8, fill=_dim(studio.PANEL, 1.0) + (225,), line=studio.LINE)
    out.append(_fin(dis, w, h))
    return out

def strip(frames, w, h, draw_frame):
    im = Image.new("RGBA", (w, h * len(frames)), (0, 0, 0, 0))
    for n, f in enumerate(frames):
        fr = Image.new("RGBA", (w * SS, h * SS), (0, 0, 0, 0))
        draw_frame(ImageDraw.Draw(fr), f, w, h)
        im.alpha_composite(_fin(fr, w, h), (0, n * h))
    return im

def state_strip():
    """A row's state dot: nothing, installed (green), to install (accent ring with a plus), to remove (grey ring with a dash)."""
    def one(d, f, w, h):
        c = (w / 2, h / 2)
        if f == 1:
            d.ellipse(((c[0] - 4) * SS, (c[1] - 4) * SS, (c[0] + 4) * SS, (c[1] + 4) * SS), fill=(79, 195, 107))
        elif f in (2, 3):
            col = studio.ACCENT if f == 2 else studio.MUTED
            d.ellipse(((c[0] - 7) * SS, (c[1] - 7) * SS, (c[0] + 7) * SS, (c[1] + 7) * SS), outline=col, width=2 * SS)
            d.line(((c[0] - 3.5) * SS, c[1] * SS, (c[0] + 3.5) * SS, c[1] * SS), fill=col, width=2 * SS)
            if f == 2:
                d.line((c[0] * SS, (c[1] - 3.5) * SS, c[0] * SS, (c[1] + 3.5) * SS), fill=col, width=2 * SS)
    return strip(range(STATES), 24, 24, one)

def colour_strip(palette, w, h, radius=3):
    """Frame 0 empty, then a rounded square per colour."""
    def one(d, f, w, h):
        if f:
            d.rounded_rectangle((2 * SS, 2 * SS, (w - 2) * SS, (h - 2) * SS), radius * SS, fill=palette[f - 1])
    return strip(range(len(palette) + 1), w, h, one)

def bar_strip(w, h):
    def one(d, n, w, h):
        _rr(d, (0, 0, w, h), h / 2, fill=studio.WELL)
        if n:
            _rr(d, (0, 0, max(h, int(w * n / (BAR_FRAMES - 1))), h), h / 2, fill=studio.ACCENT)
    return strip(range(BAR_FRAMES), w, h, one)

def thumb(card_png, box):
    """A card's picture fitted in `box` (w, h), its own proportions, on a transparent ground."""
    bw, bh = box
    im = Image.open(card_png).convert("RGBA")
    k = min(bw / im.width, bh / im.height)
    im = im.resize((max(1, int(im.width * k)), max(1, int(im.height * k))), Image.LANCZOS)
    out = Image.new("RGBA", (bw, bh), (0, 0, 0, 0))
    out.alpha_composite(im, ((bw - im.width) // 2, (bh - im.height) // 2))
    return out

# ---- the tab ------------------------------------------------------------------------------------------------------------------------
def hexcol(c, a=255):
    return "%02x%02x%02x%02x" % (a, c[0], c[1], c[2])

def tab(P, save, order, card_file, families, ind=None):
    """The tab's widgets. P: parameter name -> handle; save(img, name) -> file name; order: the store's module types in order;
    card_file(t) -> a path to the module's card picture; families: [(name, colour)] to give the family rows their squares."""
    out = [image("modules", save(background().convert("RGB"), "modules.png"), B_(0, 0, 1280, 628))]
    txt, text2 = hexcol(studio.TEXT), hexcol(studio.MUTED)
    soft = hexcol((214, 214, 218))
    # header
    out.append(label(P["md_t_allow"], B_(190, 14, 420, 24), 15.0, txt))
    out.append(image("allowance bar", save(bar_strip(BAR[2], BAR[3]), "md_bar.png"), B_(*BAR), P["md_bar"], BAR_FRAMES))
    out.append(label(P["md_t_note"], B_(470, 20, 290, 26), 14.0, hexcol(studio.ACCENT), just="horizontallyRight"))
    gi = button_images(*CLEARQ[2:], "ghost")
    out.append(button("md clear", save(gi[0], "md_ghost_clear_on.png"), save(gi[1], "md_ghost_clear.png"), "ResetOnGestureEnd/" + P["md_b_clear"],
                      B_(*CLEARQ), 1, 1, "Hold"))
    pi = button_images(*APPLY[2:], "primary")
    out.append(button("md apply", save(pi[0], "md_apply_on.png"), save(pi[1], "md_apply.png"), "ResetOnGestureEnd/" + P["md_b_apply"], B_(*APPLY), 1, 1, "Hold"))
    out.append(image("apply disabled", save(pi[2], "md_apply_off.png"), B_(*APPLY), ind=["IndexedEnabling/0/2/" + P["md_pending"]]))
    out.append(label(P["md_t_apply_txt"], B_(*APPLY), 16.0, hexcol((255, 255, 255)), just="horizontallyCentred"))
    # filter panel: quick filters, families, types
    for n, (k, x, y, w, h) in enumerate(show_chips()):
        on, off = chip_images(w, h)
        out.append(image("show %s off" % k, save(off, "md_chip_%d_off.png" % n), B_(x, y, w, h)))
        out.append(button("show %d" % n, save(on, "md_chip_%d_on.png" % n), save(Image.new("RGBA", (w, h), (255, 255, 255, 3)), "md_chip_touch.png"),
                          P["md_show"], B_(x, y, w, h), n, NSHOW))
    ron, roff = row_images(FILTER[2] - 20, 28)
    fcol = [c for _, c in families]
    for n, (x, y, w, h) in enumerate(fam_rows()):
        on, off = row_images(w, h)
        out.append(button("family %d" % n, save(on, "md_frow_on.png"), save(off, "md_frow_off.png"), P["md_fam"], B_(x, y, w, h), n, NFAM))
        out.append(image("family colour %d" % n, save(colour_strip(fcol + [studio.MUTED] * (8 - len(fcol)), 16, 16), "md_fcol.png"), B_(x + 14, y + 6, 16, 16),
                         P["md_fcol%d" % n], 9))
        out.append(label(P["md_fname%d" % n], B_(x + 38, y, w - 90, h), 15.0, soft))
        out.append(label(P["md_fcnt%d" % n], B_(x + w - 52, y, 42, h), 12.0, text2, just="horizontallyRight", weight="Regular"))
    for n, (x, y, w, h) in enumerate(type_rows()):
        on, off = row_images(w, h)
        out.append(button("type %d" % n, save(on, "md_trow_on.png"), save(off, "md_trow_off.png"), P["md_type"], B_(x, y, w, h), n, NTYPE))
        out.append(label(P["md_tcnt%d" % n], B_(x + w - 52, y, 42, h), 12.0, text2, just="horizontallyRight", weight="Regular"))
    # the list
    lon, loff = row_images(ROW["w"], ROW["h"])
    pal = [studio.TYPE[t] for t in TYPES]
    for r in range(ROWS):
        y = ROW["y"] + r * ROW["pitch"]
        out.append(button("module row %d" % r, save(lon, "md_row_on.png"), save(loff, "md_row_off.png"), P["md_sel"], B_(ROW["x"], y, ROW["w"], ROW["h"]),
                          r + 1, ROWS + 1))
        out.append(image("type colour %d" % r, save(colour_strip(pal, 16, 28), "md_tcol.png"), B_(ROW["x"] + 14, y + 10, 16, 28), P["md_tcol%d" % r], len(pal) + 1))
        out.append(label(P["md_name%d" % r], B_(ROW["x"] + 42, y + 4, ROW["w"] - 90, 22), 16.0, txt))
        out.append(label(P["md_meta%d" % r], B_(ROW["x"] + 42, y + 25, ROW["w"] - 90, 18), 12.0, text2, weight="Regular"))
        out.append(image("state %d" % r, save(state_strip(), "md_state.png"), B_(ROW["x"] + ROW["w"] - 38, y + 12, 24, 24), P["md_state%d" % r], STATES))
    gp = button_images(PREV[2], PREV[3], "ghost")
    for key, box, text in (("prev", PREV, "Prev"), ("next", NEXT, "Next")):
        out.append(button("md " + key, save(gp[0], "md_pg_on.png"), save(gp[1], "md_pg.png"), "ResetOnGestureEnd/" + P["md_b_" + key], B_(*box), 1, 1, "Hold"))
        out.append(label_static(text, box, save))
    out.append(label(P["md_t_page"], B_(PREV[0] + 80, PREV[1], NEXT[0] - PREV[0] - 96, PREV[3]), 13.0, text2, just="horizontallyCentred", weight="Regular"))
    # the detail pane
    n = len(order)
    for k, t in enumerate(order):
        f = save(thumb(card_file(t), THUMB[2:]), "md_thumb_%d.png" % k)
        out.append(image("thumb %s" % t, f, B_(*THUMB), ind=["IndexedEnabling/%d/%d/%s" % (k + 1, MAXMODS + 1, P["md_thumb"])]))
    tx = THUMB[0] + THUMB[2] + 18
    tw = DETAIL[0] + DETAIL[2] - 20 - tx
    out.append(label(P["md_t_title"], B_(tx, 104, tw, 26), 17.0, txt))
    out.append(label(P["md_t_title2"], B_(tx, 128, tw, 26), 17.0, txt))
    out.append(label(P["md_t_sub"], B_(tx, 160, tw, 20), 13.0, text2, weight="Regular"))
    for i in range(4):
        out.append(label(P["md_t_text%d" % i], B_(tx, 192 + i * 22, tw, 22), 13.0, soft, weight="Regular"))
    vx = DETAIL[0] + 140
    for i, key in enumerate(("ctl", "in", "out", "rack", "cost")):
        out.append(label(P["md_t_" + key], B_(vx, 428 + i * 26 - 11, DETAIL[0] + DETAIL[2] - 20 - vx, 22), 13.0, soft, weight="Regular"))
    out.append(label(P["md_t_state"], B_(DETAIL[0] + 20, 534, 300, 38), 15.0, soft))
    ai = button_images(ACT[2], ACT[3], "ghost")
    out.append(button("md act", save(ai[0], "md_act_on.png"), save(ai[1], "md_act.png"), "ResetOnGestureEnd/" + P["md_b_act"], B_(*ACT), 1, 1, "Hold"))
    out.append(label(P["md_t_act_txt"], B_(*ACT), 15.0, txt, just="horizontallyCentred"))
    return [w for w in out if w]

def label_static(text, box, save):
    """A button's printed caption, as a picture (Prev, Next)."""
    w, h = box[2], box[3]
    im = Image.new("RGBA", (w * SS, h * SS), (0, 0, 0, 0))
    _tx(ImageDraw.Draw(im), w / 2, h / 2, text, "SemiBold", 14, studio.TEXT, "c")
    return image("caption " + text, save(_fin(im, w, h), "md_cap_%s.png" % text.lower()), B_(*box))
