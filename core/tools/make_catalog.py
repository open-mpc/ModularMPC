#!/usr/bin/env python3
"""The download catalog of a plugin build, from packs core/tools/make_pack.py made:
    python3 core/tools/make_catalog.py <out folder> <pack out folder> ...
Writes <out folder>/<abi>-<screen>/catalog.json and copies each .mpk beside it: that folder is what goes on the web (the plugin asks for the
one of its own two stamps). All packs must be of the same build."""
import glob, hashlib, json, os, shutil, sys

def main():
    if len(sys.argv) < 3:
        sys.exit(__doc__)
    out, packs, ids = sys.argv[1], [], {}
    for d in sys.argv[2:]:
        for f in sorted(glob.glob(os.path.join(d, "*.json"))):
            p = json.load(open(f))
            mpk = os.path.join(d, p["file"])
            data = open(mpk, "rb").read()
            if len(data) != p["size"] or hashlib.sha256(data).hexdigest() != p["sha256"]:
                sys.exit("%s does not match its entry" % mpk)
            for m in p["modules"]:
                for key in (m["id"], m["type"]):
                    if ids.setdefault(key, p["pack"]) != p["pack"]:
                        sys.exit("%s is in two packs: %s and %s" % (key, ids[key], p["pack"]))
            packs.append((p, mpk))
    if not packs:
        sys.exit("no packs there")
    stamps = {(p["abi"], p["screen"]) for p, _ in packs}
    if len(stamps) != 1:
        sys.exit("packs of different builds: %s" % sorted(stamps))
    where = os.path.join(out, "%s-%s" % stamps.pop())
    os.makedirs(where, exist_ok=True)
    for p, mpk in packs:
        shutil.copy(mpk, where)
    json.dump({"packs": [p for p, _ in packs]}, open(os.path.join(where, "catalog.json"), "w"), separators=(",", ":"))
    print("catalog: %d pack(s), %d modules -> %s" % (len(packs), sum(len(p["modules"]) for p, _ in packs), where))

if __name__ == "__main__":
    main()
