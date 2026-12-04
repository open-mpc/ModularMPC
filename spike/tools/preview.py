#!/usr/bin/env python3
"""Compose the RACK tab from skins/TUI.json and a parameter dump (build/view_*.txt from the gesture test)."""
import json, sys
from PIL import Image, ImageDraw

vals = [float(l.split()[1]) for l in open(sys.argv[1])]
tui = json.load(open("skins/TUI.json"))["pageData"]
count = {r["key"]: len(r["value"]) for r in tui["replacementStrings"]}
def val(h):
    return vals[int(h.split("Parameter ")[1])]
page = Image.new("RGBA", (1280, 628), (24, 24, 26, 255))
cache = {}
def img(f):
    if f not in cache:
        cache[f] = Image.open("skins/" + f).convert("RGBA")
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
    if cd["type"] == "Image":
        if d["imageType"] == "FilmStrip":
            s = img(d["image"])
            fh = s.height // d["numFrames"]
            f = round(val(d["handleName"]) * (d["numFrames"] - 1))
            page.alpha_composite(s.crop((0, f * fh, s.width, (f + 1) * fh)), (0, 0), ) if False else page.paste(
                s.crop((0, f * fh, s.width, (f + 1) * fh)), (x, y), s.crop((0, f * fh, s.width, (f + 1) * fh)))
        else:
            page.paste(img(d["image"]), (x, y), img(d["image"]))
    elif cd["type"] == "XYPad" and w["componentData"]["name"] != "touch":
        p = img(d["image"])
        px, py = val(d["xPositionHandle"]) * 1280, (1 - val(d["yPositionHandle"])) * 628
        page.paste(p, (round(px - p.width / 2), round(py - p.height / 2)), p)
page.convert("RGB").save(sys.argv[2])
