#!/usr/bin/env python3
"""Compose a page from skins/TUI.json with the parameter values the plugin held (tests/plugin_test.cpp writes them):
    ./build/plugin_test build/centum_asan.so build/dump && python3 tools/preview_skin.py build/dump/default.txt out.png [tab]"""
import json, sys, os
from PIL import Image
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import draw

ROOT = os.path.abspath(os.environ.get("PACK", os.getcwd()))     # the pack's folder
vals, status, texts = {}, "", {}
for line in open(sys.argv[1]):
    k, _, v = line.rstrip("\n").partition(" ")
    if k == "status": status = v
    elif k == "text":
        n, _, t = v.partition(" ")
        texts[int(n)] = t
    else: vals[int(k)] = float(v)
tab = int(sys.argv[3]) if len(sys.argv) > 3 else 0
SKINS = os.environ.get("SKINS") or os.path.join(ROOT, "skins")      # (SKINS: a plugin folder's "Plugin Skins")
tui = json.load(open(os.path.join(SKINS, "TUI.json")))["pageData"]
defs = {d["key"]: d["value"] for d in tui["componentDefinitions"]["localComponentDefinitions"]}
def val(h):
    return vals[int(h.split("Parameter ")[1])]
page = Image.new("RGBA", (1280, 628), (20, 20, 20, 255))
cache = {}
def img(f):
    if f not in cache:
        cache[f] = Image.open(os.path.join(SKINS, f)).convert("RGBA")
    return cache[f]
def put(im, x, y):          # clipped to the page, as the host does
    l, t = max(0, -x), max(0, -y)
    r, b = min(im.width, 1280 - x), min(im.height, 628 - y)
    if r > l and b > t:
        page.alpha_composite(im.crop((l, t, r, b)), (x + l, y + t))
for w in tui["tabs"][tab]["componentDefinition"]["componentsData"]:
    x, y, bw, bh = map(int, w["bounds"]["bounds"].split())
    hidden = False
    for h in w["bounds"].get("additionalInvalidatingHandles", []):
        _, i, n, _p = h.split("/", 3)
        hidden |= round(val(h) * (int(n) - 1)) != int(i)
    if hidden:
        continue
    cd = w["componentData"]
    d, typ = cd["data"], cd["type"]
    if typ.startswith("ctl_"):
        k = defs[typ]["componentsData"][0]["componentData"]["data"]
        s, n = img(k["filmStrip"]), k["numFrames"]
        fh = s.height // n
        f = round(val(w["handle remapping"]["map"][0]["value"]) * (n - 1))
        put(s.crop((0, f * fh, s.width, (f + 1) * fh)), x, y)
    elif typ == "Knob":          # a held button's strip: frame 0 (let go)
        s, n = img(d["filmStrip"]), d["numFrames"]
        put(s.crop((0, 0, s.width, s.height // n)), x, y)
    elif typ == "Image":
        if d["imageType"] == "FilmStrip":
            s, n = img(d["image"]), d["numFrames"]
            fh = s.height // n
            f = round(val(d["handleName"]) * (n - 1))
            put(s.crop((0, f * fh, s.width, (f + 1) * fh)), x, y)
        else:
            put(img(d["image"]), x, y)
    elif typ == "XYPad":
        if "ResetOnGestureEnd" not in d["xPositionHandle"]:
            p = img(d["image"])
            put(p, int(round(x + val(d["xPositionHandle"]) * bw - p.width / 2)), int(round(y + (1 - val(d["yPositionHandle"])) * bh - p.height / 2)))
    elif typ == "Button":
        on = False
        if "ResetOnGestureEnd" not in d["handleName"] and d["numButtonsInGroup"] >= 1:
            n = d["numButtonsInGroup"]
            on = round(val(d["handleName"]) * (n - 1 if n > 1 else 1)) == d["buttonId"]
        put(img(d["onImage" if on else "offImage"]), x, y) if img(d["offImage"]).width > 8 else None
    elif typ == "Label":
        st = d["textStyle"]
        c = st["colour"]
        draw.text(page, texts.get(int(d["handleName"].split("Parameter ")[1]), status) or " ", x, y + bh / 2, st["font"]["height"],
                  colour=tuple(int(c[i:i + 2], 16) for i in (2, 4, 6)), align="l", squeeze=1.0)
page.convert("RGB").save(sys.argv[2])
