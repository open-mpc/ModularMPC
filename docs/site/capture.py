#!/usr/bin/env python3
"""Captures the website's screenshots from a device running ModularMPC: the plugin page only (the screen's x 0-1280, y 110-738), nothing of the
MPC's own screen. Needs the remote server of the mpc-addin-remote addin reachable on 127.0.0.1:6721 (ssh -L 6721:127.0.0.1:6720 <device>), the plugin
open on its page and its RACK tab showing a patch with KEYS, VCO, VCF (the factory preset "Basics - Init").
  python3 docs/site/capture.py [name ...]        all of them, or just the named ones
Coordinates are screen pixels; the page sits 110 px down."""
import base64, io, json, os, sys, time, urllib.request
from PIL import Image

OUT = os.path.join(os.path.dirname(os.path.abspath(__file__)), "shots")
URL = "http://127.0.0.1:6721/mcp"

def call(tool, args=None):
    body = json.dumps({"jsonrpc": "2.0", "id": 1, "method": "tools/call", "params": {"name": tool, "arguments": args or {}}}).encode()
    req = urllib.request.Request(URL, body, {"Content-Type": "application/json", "Accept": "application/json, text/event-stream"})
    raw = urllib.request.urlopen(req, timeout=60).read().decode()
    if "data:" in raw[:20]:
        raw = [l[5:].strip() for l in raw.splitlines() if l.startswith("data:")][-1]
    return json.loads(raw)["result"]["content"]

def tap(x, y, wait=1.2):
    call("tap", {"x": x, "y": y, "screenshot": False}); time.sleep(wait)

def shot(name, box=None):
    """The plugin page (or a part of it: box = x, y, w, h in page pixels) as <name>.png"""
    x, y, w, h = box or (0, 0, 1280, 628)
    for c in call("screenshot", {"x": x, "y": y + 110, "width": w, "height": h, "zoom": 1}):
        if c.get("type") == "image":
            Image.open(io.BytesIO(base64.b64decode(c["data"]))).convert("RGB").save(os.path.join(OUT, name + ".png"))
            print("saved", name)
            return
    raise RuntimeError("no image for " + name)

TAB = {"rack": (90, 770), "settings": (320, 770), "modules": (560, 770)}
ACTIONS = (1221, 705)

def s_rack():       tap(*TAB["rack"], 2.5); shot("rack")
def s_picked():     # a jack picked: the free jacks of the other direction ring in the new cable's colour
    tap(356, 242); shot("patching-picked"); tap(356, 242)
def s_probe():      # KEYS CV picked: the probe panel
    tap(44, 520); time.sleep(1.2); shot("probe", (400, 0, 480, 100)); tap(44, 520)
def s_actions():
    tap(*ACTIONS, 1.5); shot("actions", (860, 250, 420, 378)); tap(*ACTIONS)
def s_settings():   tap(*TAB["settings"], 2.0); tap(778, 211, 1.5); shot("settings")
def s_factory():    tap(*TAB["settings"], 1.5); tap(868, 211, 1.5); shot("settings-factory"); tap(778, 211)
def s_modules():    tap(*TAB["modules"], 2.5); shot("modules")
def s_filtered():   tap(*TAB["modules"], 1.5); tap(140, 319, 1.5); tap(500, 330, 1.5); shot("modules-filtered"); tap(140, 233, 1.0)

# ---- the demo GIFs: a scripted sequence of taps, a frame after each (half size), held for a moment --------------------------------------------
def frame(box=None):
    x, y, w, h = box or (0, 0, 1280, 628)
    for c in call("screenshot", {"x": x, "y": y + 110, "width": w, "height": h, "zoom": 1}):
        if c.get("type") == "image":
            im = Image.open(io.BytesIO(base64.b64decode(c["data"]))).convert("RGB")
            return im.resize((im.width * 3 // 5, im.height * 3 // 5), Image.LANCZOS)
    raise RuntimeError("no frame")

def gif(name, steps):
    """steps: [(action, hold_ms)]; action is None (a frame as it is now) or a function that taps; the frame is taken after it."""
    frames, holds = [], []
    for act, hold in steps:
        if act: act()
        time.sleep(0.5)
        frames.append(frame()); holds.append(hold)
    pal = [f.convert("P", palette=Image.ADAPTIVE, colors=128) for f in frames]
    pal[0].save(os.path.join(OUT, name + ".gif"), save_all=True, append_images=pal[1:], duration=holds, loop=0, optimize=True)
    print("saved", name + ".gif", "%d frames, %d KB" % (len(frames), os.path.getsize(os.path.join(OUT, name + ".gif")) // 1024))

def g_tabs():       # RACK, SETTINGS, MODULES and back
    gif("tour", [(lambda: tap(*TAB["rack"], 1.5), 1300), (lambda: tap(*TAB["settings"], 1.5), 1300), (lambda: tap(868, 211, 1.2), 1300),
                 (lambda: tap(*TAB["modules"], 1.5), 1500), (lambda: tap(140, 319, 1.0), 1500), (lambda: tap(*TAB["rack"], 1.5), 1300)])

def g_patch():      # pick VCO SQR, see where it can go, drop it on the VCF's DRIVE, see the cable, take it back with Undo
    A, B = (434, 242), (756, 620)
    gif("patching", [(lambda: tap(*TAB["rack"], 1.5), 900), (lambda: tap(*A, 1.0), 1600), (lambda: tap(*B, 1.5), 1800),
                     (lambda: (tap(*ACTIONS, 1.0)), 1400), (lambda: tap(1111, 512, 1.5), 1500), (None, 600)])

ALL = [("rack", s_rack), ("patching-picked", s_picked), ("probe", s_probe), ("actions", s_actions), ("settings", s_settings),
       ("settings-factory", s_factory), ("modules", s_modules), ("modules-filtered", s_filtered), ("tour", g_tabs), ("patching", g_patch)]

if __name__ == "__main__":
    want = sys.argv[1:]
    for name, fn in ALL:
        if not want or name in want:
            fn()
