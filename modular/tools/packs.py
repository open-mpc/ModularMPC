"""The packs ModularMPC is made of, and their Python files loaded under names of their own (each calls its own cards and pack)."""
import importlib.util, os, sys

PACKS = ("sys-100m", "basics", "sys-55")       # (a module name two packs share is the first's: MIDI-CV is SYS-100M's)
# core/tools/make_pack.py builds the skin once with a module pack's own folder added, to lift that module's parts out of it
PACKS += tuple(p for p in os.environ.get("EXTRA_PACKS", "").split(os.pathsep) if p)
REPO = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))

def load(pack, name):
    key = "%s_%s" % (pack.replace("-", ""), name)
    if key not in sys.modules:
        folder = os.path.join(REPO, pack, "tools")
        sys.path.append(folder)                 # (for what its cards import beside them: after ours, so "cards" stays ours)
        spec = importlib.util.spec_from_file_location(key, os.path.join(folder, name + ".py"))
        sys.modules[key] = module = importlib.util.module_from_spec(spec)
        spec.loader.exec_module(module)
    return sys.modules[key]

def cards_of():
    return [load(p, "cards") for p in PACKS]

def pack_of():
    return [load(p, "pack") for p in PACKS]
