#!/usr/bin/env python3
"""The two version stamps a module pack must match.
  abi     what a pack's code is compiled against: the module headers. Written to core/src/cm/abi_stamp.h (build.sh and make_pack.py run this);
          the compiler is added to it by cm/pack_abi.h.
  screen  what a pack's screen parts are made by: the skin tools and the plugin's parameter table (screen(), used by make_skin.py)."""
import hashlib, os

CORE = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
ABI_HEADERS = ("module.h", "registry.h", "output.h", "midicv.h", "midipoly.h", "cvout.h", "pack_abi.h")
SCREEN_TOOLS = ("make_skin.py", "compose_skin.py", "modules_page.py", "studio.py", "uikit.py", "cardlib.py", "items.py", "draw.py")

def digest(paths, more=b""):
    h = hashlib.sha256(more)
    for p in paths:
        h.update(open(p, "rb").read())
    return h.hexdigest()[:12]

def abi():
    return digest([os.path.join(CORE, "src", "cm", n) for n in ABI_HEADERS])

def screen(params):
    return digest([os.path.join(CORE, "tools", n) for n in SCREEN_TOOLS], repr(params).encode())

def write_abi():
    path = os.path.join(CORE, "src", "cm", "abi_stamp.h")
    text = "// written by core/tools/stamps.py: the module headers a pack is built against\n#define CM_ABI_HASH \"%s\"\n" % abi()
    if not os.path.exists(path) or open(path).read() != text:
        open(path, "w").write(text)
    return abi()

if __name__ == "__main__":
    print("abi", write_abi())
