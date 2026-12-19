#!/usr/bin/env python3
"""The two version stamps a module pack must match.
  abi     what a pack's code is compiled against: the module headers. Written to core/src/cm/abi_stamp.h (build.sh and make_pack.py run this);
          the compiler is added to it by cm/pack_abi.h.
  screen  what a pack's screen parts are made by: the SCREEN FORMAT (screen_format.json) and the plugin's parameter table (screen(), used by make_skin.py).

The format is a number somebody decides on, not a hash of the skin tools: a downloaded pack stays good through every change to the tools that
leaves its parts working (a new optional flag, a new helper, a fix to a card the pack does not use). When any file of SCREEN_TOOLS changes, the
build stops until it is said which kind of change it was:
    python3 core/tools/stamps.py --accept    compatible: a pack built before still loads and looks right (the stamp stays)
    python3 core/tools/stamps.py --bump      not compatible: positions, handles, picture sizes or the skin's layout of a control changed (the stamp changes:
                                             downloaded packs are built again and users download them again)
When unsure, ask whether a pack built before this change would show every control in the right place and touch it the right way with the new tools."""
import hashlib, json, os, sys

CORE = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
ABI_HEADERS = ("module.h", "registry.h", "output.h", "midicv.h", "midipoly.h", "cvout.h", "pack_abi.h")
SCREEN_TOOLS = ("make_skin.py", "compose_skin.py", "modules_page.py", "studio.py", "uikit.py", "cardlib.py", "items.py", "draw.py", "cardparts.py")

def digest(paths, more=b""):
    h = hashlib.sha256(more)
    for p in paths:
        h.update(open(p, "rb").read())
    return h.hexdigest()[:12]

def abi():
    return digest([os.path.join(CORE, "src", "cm", n) for n in ABI_HEADERS])

FORMAT_FILE = os.path.join(CORE, "tools", "screen_format.json")

def tools_digest():
    return digest([os.path.join(CORE, "tools", n) for n in SCREEN_TOOLS])

def load_format():
    return json.load(open(FORMAT_FILE))

def check_tools():
    """Stops (exit 1) when the skin tools are not the ones the recorded format was decided for."""
    rec = load_format()
    if rec["tools"] != tools_digest():
        sys.exit("the skin tools (%s) changed since screen format %d was recorded.\nSay what kind of change it is: python3 core/tools/stamps.py --accept (a pack "
                 "built before still works: the stamp stays) or --bump (it does not: downloaded packs are built and downloaded again). See the top of core/tools/stamps.py."
                 % (", ".join(SCREEN_TOOLS), rec["format"]))

def screen(params):
    check_tools()
    return digest([], b"screen-format-%d|" % load_format()["format"] + repr(params).encode())

def record(bump):
    rec = load_format() if os.path.exists(FORMAT_FILE) else {"format": 0}
    rec = {"format": rec["format"] + (1 if bump else 0), "tools": tools_digest()}
    with open(FORMAT_FILE, "w") as f:
        json.dump(rec, f, indent=1); f.write("\n")
    return rec

def write_abi():
    path = os.path.join(CORE, "src", "cm", "abi_stamp.h")
    text = "// written by core/tools/stamps.py: the module headers a pack is built against\n#define CM_ABI_HASH \"%s\"\n" % abi()
    if not os.path.exists(path) or open(path).read() != text:
        open(path, "w").write(text)
    return abi()

if __name__ == "__main__":
    if "--accept" in sys.argv or "--bump" in sys.argv:
        print("screen format", record("--bump" in sys.argv))
    else:
        print("abi", write_abi())
        check_tools()
