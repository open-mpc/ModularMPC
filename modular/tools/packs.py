"""The series ModularMPC knows by name, and their Python files loaded under names of their own (each calls its own cards and pack).
BASICS is built into the plugin; SYS-100M and the 900 Series are module packs (core/tools/make_pack.py) that ship with it."""
import importlib.util, os, re, sys

PACKS = ("sys-100m", "basics", "sys-55")       # in the lists' order (a module name two series share is the first's: MIDI-CV is SYS-100M's)
# core/tools/make_pack.py builds the skin once with a community pack's own folder added, to lift its modules' parts out of it
PACKS += tuple(p for p in os.environ.get("EXTRA_PACKS", "").split(os.pathsep) if p)
REPO = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))

# A module two series list (SYS-100M's own plugin needs a keyboard too) that is this one's in ModularMPC.
MOVED = {"MIDI-CV": "basics"}

def theirs(pack, table):
    """`table` (by module type) without what is another series' here."""
    return {t: v for t, v in table.items() if MOVED.get(t, pack) == pack}

def types_in_order(pack):
    """The module types of a series, in the order its entries.h lists them (append only, so places in the lists never move)."""
    f = os.path.join(REPO, pack, "src", "cm", "entries.h")
    return re.findall(r'\{"[a-z0-9_\-]+\.[a-z0-9_\-]+",\s*"([^"]+)"', open(f).read())

def ranks():
    """type -> its place in the Modules page and the picker: the series in PACKS' order, then each series' own. Community packs go last."""
    out = {}
    for n, p in enumerate(PACKS):
        for i, t in enumerate(types_in_order(p)):
            if MOVED.get(t, p) == p:
                out.setdefault(t, (n + 1) * 1000 + i)
    return out

def load(pack, name):
    key = "%s_%s" % (pack.replace("-", "").replace("/", "_"), name)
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
