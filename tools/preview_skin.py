#!/usr/bin/env python3
"""Compose the RACK page from skins/TUI.json with some modules in the slots, controls at their defaults.
    python3 tools/preview_skin.py out.png 110 140 121 150 OUTPUT"""
import json, sys, os
from PIL import Image
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from make_skin import read_modules, full_params

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
mods = read_modules(os.path.join(ROOT, "build", "modules.txt"))
types = [m["type"] for m in mods]
params = full_params(types)
pid = {p[0]: n for n, p in enumerate(params)}
vals = [0.0] * len(params)
menu = len(types) + 1
from cards import CARDS
vmenu = len(types) + 2          # Empty, the types, Covered
k = 0
for t in sys.argv[2:]:
    if k >= 4:
        break
    if t == "-":
        k += 1
        continue
    ti = types.index(t) + 1
    vals[pid["v%d_module" % k]] = ti / (vmenu - 1)
    for cn, (name, steps, default) in enumerate(mods[ti - 1]["controls"]):
        vals[pid["v%d_c%02d" % (k, cn + 1)]] = default / (steps - 1) if steps > 1 else default
    for c in range(1, CARDS[t][0]):
        if k + c < 4:
            vals[pid["v%d_module" % (k + c)]] = 1.0
    k += CARDS[t][0]
if os.environ.get("PICK"):
    vals[pid["ui_open"]] = int(os.environ["PICK"]) / 4.0
tui = json.load(open(os.path.join(ROOT, "skins", "TUI.json")))["pageData"]
defs = {d["key"]: d["value"] for d in tui["componentDefinitions"]["localComponentDefinitions"]}
def val(h):
    return vals[int(h.split("Parameter ")[1])]
page = Image.new("RGBA", (1280, 628), (20, 20, 20, 255))
cache = {}
def img(f):
    if f not in cache:
        cache[f] = Image.open(os.path.join(ROOT, "skins", f)).convert("RGBA")
    return cache[f]
for w in tui["tabs"][0]["componentDefinition"]["componentsData"]:
    x, y, bw, bh = map(int, w["bounds"]["bounds"].split())
    hidden = False
    for h in w["bounds"].get("additionalInvalidatingHandles", []):
        _, i, n, _p = h.split("/", 3)
        hidden |= round(val(h) * (int(n) - 1)) != int(i)
    if hidden:
        continue
    cd = w["componentData"]
    d = cd["data"]
    typ = cd["type"]
    if typ in defs and typ.startswith("ctl_"):
        k = defs[typ]["componentsData"][0]["componentData"]["data"]
        s = img(k["filmStrip"])
        n = k["numFrames"]
        fh = s.height // n
        f = round(val(w["handle remapping"]["map"][0]["value"]) * (n - 1))
        fr = s.crop((0, f * fh, s.width, (f + 1) * fh))
        page.alpha_composite(fr, (x, y))
    elif typ == "Image":
        if d["imageType"] == "FilmStrip":
            s = img(d["image"]); n = d["numFrames"]; fh = s.height // n
            f = round(val(d["handleName"]) * (n - 1))
            page.alpha_composite(s.crop((0, f * fh, s.width, (f + 1) * fh)), (x, y))
        else:
            page.alpha_composite(img(d["image"]), (x, y))
    elif typ == "Button":
        page.alpha_composite(img(d["offImage"]), (x, y))
page.convert("RGB").save(sys.argv[1])
