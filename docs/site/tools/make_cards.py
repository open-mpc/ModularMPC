#!/usr/bin/env python3
"""The website's card pictures: each module on its own, as the plugin shows it, with its knobs, faders, switches and jacks.
    python3 docs/site/tools/make_cards.py [type ...]      -> docs/site/cards/<slug>.jpg
Loads the PC build of ModularMPC (modular/build.sh makes it) with one module in the first place, dumps every parameter (tools/card_dump.cpp),
and has core/tools/preview_skin.py draw the page from the skin the build wrote (modular/skins). A card wider than the screen's eight columns is
filled out from its artwork (the screen shows eight columns). Offline: nothing here touches a device."""
import filecmp, json, os, subprocess, sys
from PIL import Image

HERE = os.path.dirname(os.path.abspath(__file__))
SITE = os.path.dirname(HERE)
ROOT = os.path.dirname(os.path.dirname(SITE))
MOD = os.path.join(ROOT, "modular")
STAGE = os.path.join(MOD, "build", "stage", "pack", "build")
SO = os.path.join(STAGE, "native", "modularmpc.so")
FOLDER = os.path.join(STAGE, "OpenMPC - VST - ModularMPC")
SDK = os.environ.get("SDK", os.path.expanduser("~/mpc-plugin-builder-sdk-next"))
WORK = os.path.join(SITE, "build", "cards")
OUT = os.path.join(SITE, "cards")
UNIT_PX, CARD_H, COL_PX, PAGE_W = 320, 562, 160, 1280

def run(cmd, **kw):
    return subprocess.run(cmd, check=True, capture_output=True, text=True, **kw)

def main():
    if not os.path.exists(SO):
        sys.exit("no PC build of the plugin at %s: run modular/build.sh first" % SO)
    built = os.path.join(FOLDER, "Plugin Skins", "TUI.json")     # a plugin and a skin from two builds draw the neighbouring module's card
    if not os.path.exists(built) or not filecmp.cmp(built, os.path.join(MOD, "skins", "TUI.json"), shallow=False) \
            or os.path.getmtime(SO) < os.path.getmtime(built):
        sys.exit("modular/skins and the PC build are not from the same run: run modular/build.sh, then this")
    os.makedirs(WORK, exist_ok=True)
    os.makedirs(OUT, exist_ok=True)
    tool = os.path.join(SITE, "build", "card_dump")
    run(["g++", "-std=c++17", "-O1", "-I", os.path.join(SDK, "framework"), "-I", os.path.join(MOD, "src"), os.path.join(HERE, "card_dump.cpp"), "-o", tool, "-ldl"])
    S = json.load(open(os.path.join(MOD, "store", "store.json")))
    mods = S["picker"]["modules"]
    want = sys.argv[1:] or S["order"]
    for t in want:
        m = mods[t]
        slug = m["id"].replace(".", "-")
        halves = int(round(m["units"] * 2))
        state = "modmpc1;f-1,0;i1;m0=%s:%d;" % (m["id"], halves)
        dump = os.path.join(WORK, "%s.txt" % slug)
        png = os.path.join(WORK, "%s.png" % slug)
        run([tool, SO, FOLDER, state, dump])
        run([sys.executable, os.path.join(ROOT, "core", "tools", "preview_skin.py"), dump, png, "0"], env=dict(os.environ, PACK=MOD), cwd=MOD)
        page = Image.open(png).convert("RGB")
        width = int(round(m["units"] * UNIT_PX))
        card = Image.new("RGB", (width, CARD_H))
        card.paste(page.crop((0, 0, min(width, PAGE_W), CARD_H)), (0, 0))
        if width > PAGE_W:      # the screen shows eight columns: the rest of a wider card is panel edge, taken from the card's own artwork
            art = Image.open(os.path.join(MOD, "skins", "card_%s.png" % t.lower().replace("-", "").replace(" ", ""))).convert("RGB")
            card.paste(art.crop((PAGE_W, 0, width, CARD_H)), (PAGE_W, 0))
        k = min(1.0, 900 / card.width)
        card = card.resize((int(card.width * k), int(card.height * k)), Image.LANCZOS) if k < 1 else card
        card.save(os.path.join(OUT, slug + ".jpg"), quality=90, optimize=True)
        print("%-8s %dx%d  %d KB" % (t, card.width, card.height, os.path.getsize(os.path.join(OUT, slug + ".jpg")) // 1024))

if __name__ == "__main__":
    main()
