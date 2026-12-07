#!/usr/bin/env python3
"""build/shots/dump/*.txt -> docs/img/*.jpg (tools/screenshots.sh)."""
import os, subprocess, sys
from PIL import Image
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
DUMP, IMG = os.path.join(ROOT, "build", "shots", "dump"), os.path.join(ROOT, "docs", "img")

def page(name, tab=0):
    png = os.path.join(DUMP, name + ".png")
    subprocess.check_call(cwd=ROOT, args=[sys.executable, os.path.join(ROOT, "..", "core", "tools", "preview_skin.py"), os.path.join(DUMP, name + ".txt"), png, str(tab)])
    return Image.open(png).convert("RGB")

def save(im, name):
    im.save(os.path.join(IMG, name + ".jpg"), quality=88, optimize=True)

for n in ("rack", "picker", "tails", "cables", "map", "sequencer", "experimental"):
    save(page(n), n)
for n in ("settings", "keyboard"):
    save(page(n, 1), n)
for line in open(os.path.join(DUMP, "modules.list")):
    t, halves = line.strip().split("|")
    save(page("mod_" + t).crop((0, 0, min(1280, int(halves) * 160), 562)), "module_" + t.lower().replace(" ", "_"))
