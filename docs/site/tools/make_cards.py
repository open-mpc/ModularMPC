#!/usr/bin/env python3
"""The website's card pictures: each module on its own, as the plugin shows it, with its knobs, faders, switches and jacks.
    python3 docs/site/tools/make_cards.py [type ...]      -> docs/site/cards/<slug>.jpg
Loads the PC build of ModularMPC (modular/build.sh makes it) with one module in the first place, dumps every parameter (tools/card_dump.cpp),
and has core/tools/preview_skin.py draw the page from the skin the build wrote (modular/skins). A card wider than the screen's eight columns is
filled out from its artwork (the screen shows eight columns). Offline: nothing here touches a device."""
import glob, json, os, shutil, subprocess, sys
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

def defaults_of():
    """type -> the starting place of each control (0..1): from the packs' module files, and the plugin's own modules' dump."""
    out = {}
    for f in glob.glob(os.path.join(MOD, "build", "packs", "*", "folder", "Packs", "*.module.json")):
        e = json.load(open(f))
        out[e["type"]] = e.get("defaults", [])
    cur = None
    for line in open(os.path.join(MOD, "build", "modules.txt")):
        if line.startswith("MODULE "):
            cur = out.setdefault(line[7:].strip(), [])
            cur.clear()
        elif line.startswith("C ") and cur is not None:
            _, steps, value = line[2:].strip().split("|")
            cur.append(float(value) / (int(steps) - 1) if int(steps) > 1 else float(value))
    return out

def plugin_folder():
    """A copy of the plugin's folder with every pack of the build over it (build/packs/*/folder), its skin composed with them all, and the store
    the same: so any module, bundled or only downloadable, can be put in the first place."""
    folder, whole = os.path.join(WORK, "folder"), os.path.join(WORK, "wholestore")
    shutil.rmtree(folder, ignore_errors=True)
    shutil.copytree(FOLDER, folder, ignore=shutil.ignore_patterns("skin.checked", "rackset.txt", "*.failed", "*.log"))
    packs = sorted(glob.glob(os.path.join(MOD, "build", "packs", "*", "folder")))
    if not packs:
        sys.exit("no packs built: run modular/build.sh")
    for p in packs:
        shutil.copytree(p, folder, dirs_exist_ok=True)
    for f in glob.glob(os.path.join(folder, "Packs", "*-native.so")):
        os.remove(f)                         # (the PC build loads the libraries of the plugin's own compiler: not these)
    for f in glob.glob(os.path.join(MOD, "build", "packs", "*", "folder", "Packs", "*-native.so")):
        shutil.copy(f, os.path.join(folder, "Packs"))
    os.remove(os.path.join(folder, "skin.set"))
    run([os.path.join(MOD, "build", "compose_set"), folder])
    shutil.rmtree(whole, ignore_errors=True)
    shutil.copytree(os.path.join(folder, "Store"), whole)
    run([os.path.join(MOD, "build", "compose_set"), folder, "--merged", whole])
    store = json.load(open(os.path.join(whole, "store.json")))
    ids = [store["modules"][t]["id"] for t in store["order"]]      # every module installed (there is room: under 64), so any can be put in a place
    open(os.path.join(folder, "rackset.txt"), "w").write("".join(i + "\n" for i in ids))
    run([os.path.join(MOD, "build", "compose_set"), folder])
    return folder, store

def main():
    if not os.path.exists(SO):
        sys.exit("no PC build of the plugin at %s: run modular/build.sh first" % SO)
    os.makedirs(WORK, exist_ok=True)
    os.makedirs(OUT, exist_ok=True)
    tool = os.path.join(SITE, "build", "card_dump")
    run(["g++", "-std=c++17", "-O1", "-I", os.path.join(SDK, "framework"), "-I", os.path.join(MOD, "src"), os.path.join(HERE, "card_dump.cpp"), "-o", tool, "-ldl"])
    folder, S = plugin_folder()
    skins = os.path.join(folder, "Plugin Skins")
    mods = S["picker"]["modules"]
    start = defaults_of()
    want = sys.argv[1:] or S["order"]
    for t in want:
        m = mods[t]
        slug = m["id"].replace(".", "-")
        halves = int(round(m["units"] * 2))
        state = "modmpc1;f-1,0;i1;m0=%s:%d;" % (m["id"], halves)
        dump = os.path.join(WORK, "%s.txt" % slug)
        png = os.path.join(WORK, "%s.png" % slug)
        # (a control's value stays in its place when a module is put there: set each to the module's own start, as a user adding it would see)
        sets = [x for n, v in enumerate(start.get(t, [])) for x in ("s00_c%02d" % (n + 1), repr(v))]
        run([tool, SO, folder, state, dump] + sets)
        run([sys.executable, os.path.join(ROOT, "core", "tools", "preview_skin.py"), dump, png, "0"], env=dict(os.environ, PACK=MOD, SKINS=skins), cwd=MOD)
        page = Image.open(png).convert("RGB")
        width = int(round(m["units"] * UNIT_PX))
        card = Image.new("RGB", (width, CARD_H))
        card.paste(page.crop((0, 0, min(width, PAGE_W), CARD_H)), (0, 0))
        if width > PAGE_W:      # the screen shows eight columns: the rest of a wider card is panel edge, taken from the card's own artwork
            art = Image.open(os.path.join(skins, "card_%s.png" % t.lower().replace("-", "").replace(" ", ""))).convert("RGB")
            card.paste(art.crop((PAGE_W, 0, width, CARD_H)), (PAGE_W, 0))
        k = min(1.0, 900 / card.width)
        card = card.resize((int(card.width * k), int(card.height * k)), Image.LANCZOS) if k < 1 else card
        card.save(os.path.join(OUT, slug + ".jpg"), quality=90, optimize=True)
        print("%-8s %dx%d  %d KB" % (t, card.width, card.height, os.path.getsize(os.path.join(OUT, slug + ".jpg")) // 1024))

if __name__ == "__main__":
    main()
