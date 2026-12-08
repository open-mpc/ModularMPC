"""The SETTINGS tab in the plugins' own look (core/tools/uikit.py): the rack's settings on the left (Patch Mode, Patching, Q-Link numbers,
Case) and the presets on the right. A pack opts in with UI_KIT = True; the others keep the older page. The naming keyboard that opens over it is
make_skin.py's. Parameters are the ones the older page uses (cables, patching, qnums, clear, pr_*), so the plugin needs no change."""
from PIL import Image, ImageDraw

import studio
from compose_skin import B_, image, button, label
from uikit import (chip_images, lh, SS, rr, tx, hair, fin, dim, button_images, row_images, toggle_images, segment_images, hexcol)

LEFT = (32, 80, 568, 524)
RIGHT = (624, 80, 624, 524)
ROWS = 8
ROW = dict(x=640, y=140, w=592, h=42, pitch=46)
ITEMS = [("Patching", "Drag a plug, tap two jacks, or both", "segment"),
         ("Cable colours", "The colour of each new cable", "colours"),
         ("Q-Link numbers", "Numbers on the controls", "toggle"),
         ("Clear", "Pull out every cable, or empty the rack", "ghost")]
ITEM_Y, ITEM_H = 128, 110
SEG = (("Drag", 1), ("Tap", 2), ("Both", 0))              # the patching choice's values: Both 0, Drag 1, Tap 2
SEG_W, SEG_H = 86, 40
COL = (("In turn", 0), ("Random", 1), ("By function", 2))      # the cable_col choice
COL_W = (96, 100, 128)
# "By function" key: what each colour carries, written in that colour (make_skin.py COLOURS, lifted a little to read on the panel;
# rack_plugin.h colourByFunction picks them)
KEY = (("Audio", (90, 155, 245)), ("CV", (66, 196, 100)), ("Gate / trigger", (236, 76, 76)), ("Pitch", (240, 200, 30)))

def colour_key(w, h):
    from uikit import font
    im = Image.new("RGBA", (w * SS, h * SS), (0, 0, 0, 0))
    d = ImageDraw.Draw(im)
    f = font("SemiBold", 16)
    widths = [d.textlength(t, font=f) / SS for t, _ in KEY]
    gap = (w - sum(widths)) / (len(KEY) - 1)
    x = 0
    for (text, col), tw in zip(KEY, widths):
        tx(d, x, h / 2, text, "SemiBold", 16, col)
        x += tw + gap
    return im.resize((w, h), Image.LANCZOS)

def confirm_hint(w, h):
    im = Image.new("RGBA", (w * SS, h * SS), (0, 0, 0, 0))
    tx(ImageDraw.Draw(im), w, h / 2, "Tap Modules again to empty the rack", "SemiBold", 16, (236, 76, 76), "r")
    return im.resize((w, h), Image.LANCZOS)

def background(name, w=1280, h=628):
    im = Image.new("RGB", (w * SS, h * SS), studio.BG)
    d = ImageDraw.Draw(im)
    d.rounded_rectangle((32 * SS, 22 * SS, 36 * SS, 46 * SS), 2 * SS, fill=studio.ACCENT)
    tx(d, 48, 34, "Settings", "SemiBold", 26)
    tx(d, 1248, 34, name, "SemiBold", 14, studio.MUTED, "r")
    hair(d, 32, 66, 1248)
    for box in (LEFT, RIGHT):
        rr(d, (box[0], box[1], box[0] + box[2], box[1] + box[3]), 10, fill=studio.PANEL, line=studio.LINE)
    tx(d, LEFT[0] + 20, LEFT[1] + 22, "RACK", "SemiBold", 12, studio.MUTED)
    hair(d, LEFT[0] + 20, LEFT[1] + 42, LEFT[0] + LEFT[2] - 20)
    tx(d, RIGHT[0] + 20, RIGHT[1] + 22, "PRESETS", "SemiBold", 12, studio.MUTED)
    hair(d, RIGHT[0] + 20, RIGHT[1] + 42, RIGHT[0] + RIGHT[2] - 20)
    for i, (title, cap, kind) in enumerate(ITEMS):
        y = ITEM_Y + i * ITEM_H
        tx(d, 52, y + 22, title, "SemiBold", 21)
        tx(d, 52, y + 50, cap, "Regular", 15, studio.MUTED)
        if i < len(ITEMS) - 1:
            hair(d, 52, y + ITEM_H - 12, LEFT[0] + LEFT[2] - 20)
        if kind == "segment":
            x = LEFT[0] + LEFT[2] - 20 - 3 * SEG_W - 6
            rr(d, (x, y + 36 - 24, x + 3 * SEG_W + 6, y + 36 + 24), 12, fill=studio.WELL, line=studio.LINE)
        elif kind == "colours":
            x = LEFT[0] + LEFT[2] - 20 - sum(COL_W) - 6
            rr(d, (x, y + 36 - 24, x + sum(COL_W) + 6, y + 36 + 24), 12, fill=studio.WELL, line=studio.LINE)
    return fin(im, w, h)

def tab(P, save, name, hide, kb_name="settings"):
    """The settings widgets (all hidden while the naming keyboard is open: `hide`)."""
    out = [image("settings", save(background(name).convert("RGB"), "settings.png"), B_(0, 0, 1280, 628))]
    right = LEFT[0] + LEFT[2] - 20
    for i, (title, cap, kind) in enumerate(ITEMS):
        y = ITEM_Y + i * ITEM_H
        if kind == "toggle":
            on, off = toggle_images(LEFT[2] - 40, ITEM_H - 14, LEFT[2] - 40 - 36, 36)
            key = "qnums"
            out.append(button("set " + key, save(on, "st_toggle_on.png"), save(off, "st_toggle_off.png"), P[key], B_(52, y, LEFT[2] - 40, ITEM_H - 14), 1, 1, ind=hide))
        elif kind == "segment":
            x0 = right - 3 * SEG_W - 3
            for n, (text, value) in enumerate(SEG):
                on, off = segment_images(SEG_W, SEG_H, text)
                out.append(button("set patching %s" % text.lower(), save(on, "st_seg_%s_on.png" % text.lower()), save(off, "st_seg_%s_off.png" % text.lower()),
                                  P["patching"], B_(x0 + n * SEG_W, y + 36 - SEG_H // 2, SEG_W, SEG_H), value, 3, ind=hide))
        elif kind == "colours":
            x0 = right - sum(COL_W) - 3
            for n, (text, value) in enumerate(COL):
                on, off = segment_images(COL_W[n], SEG_H, text)
                out.append(button("set colours %s" % text.lower().replace(" ", "_"), save(on, "st_col_%d_on.png" % n), save(off, "st_col_%d_off.png" % n),
                                  P["cable_col"], B_(x0 + sum(COL_W[:n]), y + 36 - SEG_H // 2, COL_W[n], SEG_H), value, 3, ind=hide))
            kw = sum(COL_W) - 16        # under the selector, only while "By function" is chosen
            out.append(image("colour key", save(colour_key(kw, 24), "st_col_key.png"), B_(x0 + 8, y + 66, kw, 24),
                             ind=hide + ["IndexedEnabling/2/3/" + P["cable_col"]]))
        else:
            for n, (text, key) in enumerate((("Cables", "clear"), ("Modules", "clear_mods"))):
                gon, goff, _ = button_images(112, 46, "ghost", text)
                out.append(button("set " + key, save(gon, "st_%s_on.png" % key), save(goff, "st_%s.png" % key), "ResetOnGestureEnd/" + P[key],
                                  B_(right - 112 * (2 - n) - 8 * (1 - n), y + 14, 112, 46), 1, 1, "Hold", ind=hide))
            out.append(image("clear confirm", save(confirm_hint(340, 24), "st_clear_confirm.png"), B_(right - 340, y + 66, 340, 24),
                             ind=hide + ["IndexedEnabling/1/2/" + P["clear_arm"]]))
    # presets
    rx = RIGHT[0] + RIGHT[2] - 20
    out.append(label(P["pr_info"], B_(rx - 270, RIGHT[1] + 6, 270, 30), lh(16), hexcol((200, 200, 206)), ind=hide, just="horizontallyRight", weight="Regular"))
    for n, text in enumerate(("User", "Factory")):       # which list: your own presets, or the ones the plugin ships
        w, h, x, y = 84 if n == 0 else 96, 32, RIGHT[0] + 112 + (0 if n == 0 else 88), RIGHT[1] + 5
        con, coff = chip_images(w, h, text)
        out.append(image("source %s off" % text.lower(), save(coff, "st_src_%d_off.png" % n), B_(x, y, w, h), ind=hide))
        out.append(button("source %s" % text.lower(), save(con, "st_src_%d_on.png" % n), save(Image.new("RGBA", (w, h), (255, 255, 255, 3)), "st_src_touch_%d.png" % n),
                          P["pr_src"], B_(x, y, w, h), n, 2, ind=hide))
    on, off = row_images(ROW["w"], ROW["h"])
    for r in range(ROWS):
        y = ROW["y"] + r * ROW["pitch"]
        out.append(label(P["pr_row%d" % r], B_(ROW["x"] + 20, y, ROW["w"] - 40, ROW["h"]), lh(18), hexcol((236, 236, 240)), ind=hide, weight="Regular"))
        # (the button goes last, on top: a label bound to a value takes the touch from whatever lies under it)
        out.append(button("pr row %d" % r, save(on, "pr_row_on.png"), save(off, "pr_row_off.png"), P["pr_sel"], B_(ROW["x"], y, ROW["w"], ROW["h"]), r + 1, ROWS + 1, ind=hide))
    by = RIGHT[1] + RIGHT[3] - 58
    for n, (text, key, kind) in enumerate((("Prev", "pr_prev", "ghost"), ("Next", "pr_next", "ghost"), ("Load", "pr_load", "ghost"), ("Delete", "pr_del", "ghost"),
                                           ("Fav", "pr_fav", "ghost"), ("Save preset", "pr_save", "primary"))):
        w = 156 if kind == "primary" else 80
        x = rx - w if kind == "primary" else RIGHT[0] + 16 + n * 86
        bon, boff, _ = button_images(w, 46, kind, text)
        out.append(button(key, save(bon, "st_%s_on.png" % key), save(boff, "st_%s.png" % key), "ResetOnGestureEnd/" + P[key], B_(x, by, w, 46), 1, 1, "Hold", ind=hide))
    return out


def panel(name, w, h, brand):
    """The naming keyboard's page (full size) and the module picker's panel, in the kit."""
    im = Image.new("RGB", (w * SS, h * SS), studio.BG)
    d = ImageDraw.Draw(im)
    if name == "ui_keyboard":
        d.rounded_rectangle((32 * SS, 22 * SS, 36 * SS, 46 * SS), 2 * SS, fill=studio.ACCENT)
        tx(d, 48, 34, "Name the preset", "SemiBold", 26)
        tx(d, w - 32, 34, brand, "SemiBold", 14, studio.MUTED, "r")
        hair(d, 32, 66, w - 32)
        rr(d, (40, 76, w - 40, 134), 10, fill=studio.WELL, line=studio.LINE)
    else:
        rr(d, (0, 0, w, h), 14, fill=studio.PANEL, line=studio.LINE, wd=2)
        d.rounded_rectangle((24 * SS, 16 * SS, 28 * SS, 40 * SS), 2 * SS, fill=studio.ACCENT)
        tx(d, 40, 28, "Choose a module", "SemiBold", 24)
        hair(d, 24, 50, w - 24)
    return fin(im, w, h)
