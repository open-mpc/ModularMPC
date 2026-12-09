#!/usr/bin/env python3
"""Builds a module pack for ModularMPC from one module of an SDK pack folder.
    python3 core/tools/make_pack.py <pack folder> <type> <out folder> [--native]
The skin is built once with that module added to ModularMPC's, its parts are lifted out, and its code is compiled into a library of its own.
<out folder> then holds what goes over the plugin folder: Packs/, Plugin Skins/, Store/cells/. Needs modular/build.sh run first.
--native also builds the library for this computer (the tests). See docs/PACKS.md."""
import json, os, shutil, subprocess, sys

REPO = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
CORE, MOD = os.path.join(REPO, "core"), os.path.join(REPO, "modular")
SDK = os.environ.get("SDK", os.path.expanduser("~/mpc-plugin-builder-sdk-next"))
TMP = os.environ.get("PACK_TMP", "/var/tmp")

def blocks(path):
    out = []
    for line in open(path):
        if line.startswith("MODULE "):
            out.append([line])
        elif out:
            out[-1].append(line)
    return out

def pngs(v, found):
    if isinstance(v, dict):
        for x in v.values(): pngs(x, found)
    elif isinstance(v, list):
        for x in v: pngs(x, found)
    elif isinstance(v, str):
        import re
        found.update(re.findall(r"[A-Za-z0-9_\-.]+\.png", v))

def main():
    args = [a for a in sys.argv[1:] if a != "--native"]
    if len(args) != 3:
        sys.exit(__doc__)
    pack, mtype, out = os.path.abspath(args[0]), args[1], os.path.abspath(args[2])
    meta = json.load(open(os.path.join(pack, "pack.json")))
    work = os.path.join(TMP, "modularmpc-pack-" + str(os.getpid()))
    shutil.rmtree(work, ignore_errors=True)
    os.makedirs(os.path.join(work, "src"))
    # the module list: ModularMPC's, then this module, then the bottom row
    subprocess.run([sys.executable, os.path.join(REPO, "sdk", "tools", "modcheck.py"), pack, "--skip-run"], check=False, capture_output=True)
    mine = [b for b in blocks(os.path.join(pack, "build", "modules.txt")) if b[0] == "MODULE %s\n" % mtype]
    if not mine:
        sys.exit("no module %s in %s (does sdk/tools/modcheck.py pass?)" % (mtype, pack))
    mid = next(l[2:].split("|")[0] for l in mine[0] if l.startswith("I "))
    base = blocks(os.path.join(MOD, "build", "modules.txt"))
    listing = os.path.join(work, "modules.txt")
    open(listing, "w").write("".join("".join(b) for b in base[:-1] + mine + base[-1:]))
    env = dict(os.environ, PACK=MOD, GEN=work, MODULES_TXT=listing, EXTRA_PACKS=os.path.relpath(pack, REPO))
    subprocess.run([sys.executable, os.path.join(CORE, "tools", "make_skin.py")], cwd=MOD, env=env, check=True, capture_output=True, text=True)
    if open(os.path.join(work, "src", "params.h")).read() != open(os.path.join(MOD, "src", "params.h")).read():
        sys.exit("the pack would change the plugin's parameters: not built")
    S = json.load(open(os.path.join(work, "store", "store.json")))
    B = json.load(open(os.path.join(MOD, "store", "store.json")))
    info = S["picker"]["modules"][mtype]
    images = {k: {mtype: S["picker"]["images"][k][mtype]} for k in ("tile", "sub", "plate") if mtype in S["picker"]["images"].get(k, {})}
    fam = info["family"]
    if fam not in B["picker"]["images"]["chip"]:
        images["chip"] = {fam: S["picker"]["images"]["chip"][fam]}
    entry = {"type": mtype, "id": mid, "author": meta.get("author"), "licence": meta.get("licence"), "frags": S["frags"][mtype],
             "info": info, "cell": S["cells"][mtype], "images": images, "layout": json.load(open(os.path.join(work, "store", "layout.json")))[mtype]}
    # a control of a size no built-in module has needs its definition too
    def definitions(store):
        text = store["template"]
        at = text.index('"localComponentDefinitions":[') + len('"localComponentDefinitions":')
        return {d["key"]: d for d in json.JSONDecoder().raw_decode(text, at)[0]}
    have, all_defs = definitions(B), definitions(S)
    import re
    entry["definitions"] = [all_defs[k] for k in sorted(set(re.findall(r'"type":"(ctl_[A-Za-z0-9_]+)"', json.dumps(entry["frags"], separators=(",", ":")).replace('\\"', '"'))))
                            if k not in have]
    shutil.rmtree(out, ignore_errors=True)
    for d in ("Packs", "Plugin Skins", os.path.join("Store", "cells")):
        os.makedirs(os.path.join(out, d))
    name = mid.replace(".", "-")
    shutil.copy(os.path.join(work, "store", "cells", S["cells"][mtype] + ".rgba"), os.path.join(out, "Store", "cells"))
    used = set()
    pngs([entry["frags"], entry["images"], entry["definitions"]], used)
    used.add("card_%s.png" % mtype.lower().replace("-", "").replace(" ", ""))
    copied = 0
    for f in sorted(used):
        src, have = os.path.join(work, "skins", f), os.path.join(MOD, "skins", f)
        if not os.path.exists(src):
            continue
        if os.path.exists(have):
            if open(have, "rb").read() != open(src, "rb").read():
                sys.exit("the pack's picture %s differs from the plugin's of the same name: not built" % f)
            continue
        shutil.copy(src, os.path.join(out, "Plugin Skins", f))
        copied += 1
    json.dump(entry, open(os.path.join(out, "Packs", name + ".module.json"), "w"), separators=(",", ":"))
    # the code
    cpp = os.path.join(work, "pack.cpp")
    open(cpp, "w").write('''#include "pack_export.h"
#include "%s"
static const cm::Entry &entry()
{
	static std::vector<cm::Entry> &r = *new std::vector<cm::Entry>([] { std::vector<cm::Entry> v; cm::%s(v); return v; }());
	for (const cm::Entry &e : r)
		if (std::string(e.id) == "%s") return e;
	std::abort();
}
static std::unique_ptr<cm::Module> make() { return entry().make(); }
MPK_PACK({"%s", "%s", make})
''' % (os.path.join(pack, "src", meta["entries"]), meta["add"], mid, mid, mtype))
    flags = ["-std=c++17", "-O3", "-fPIC", "-shared", "-fvisibility=hidden", "-fvisibility-inlines-hidden", "-I", os.path.join(CORE, "src", "cm"),
             "-I", os.path.join(pack, "src", "cm"), cpp]
    zig = shutil.which("zig")
    zig = [zig] if zig else [os.path.join(SDK, ".sdk-tools", "zigenv", "bin", "python"), "-m", "ziglang"]
    for arch, target, cpu in (("arm64", "aarch64-linux-gnu.2.31", "cortex_a55"), ("arm32", "arm-linux-gnueabihf.2.31", "cortex_a17")):
        subprocess.run(zig + ["c++", "-target", target, "-mcpu=" + cpu, "-s"] + flags + ["-o", os.path.join(out, "Packs", "%s-%s.so" % (name, arch))], check=True)
    if "--native" in sys.argv:
        subprocess.run(["g++"] + flags + ["-o", os.path.join(out, "Packs", name + "-native.so")], check=True)
    shutil.rmtree(work, ignore_errors=True)
    size = sum(os.path.getsize(os.path.join(d, f)) for d, _, fs in os.walk(out) for f in fs)
    print("pack %s (%s, series %s): %d new pictures, %d KB in all -> %s" % (mid, mtype, fam, copied, size // 1024, out))

if __name__ == "__main__":
    main()
