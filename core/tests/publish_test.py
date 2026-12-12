#!/usr/bin/env python3
"""core/tools/publish_packs.py merge: what may get onto the site.   python3 core/tests/publish_test.py"""
import hashlib, json, os, subprocess, sys, tempfile

TOOL = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "tools", "publish_packs.py")
S, HASH = "a" * 12 + "-" + "b" * 12, "c" * 40
bad = 0

def catalog(root, packs, stamp=S, damage=None):
    d = os.path.join(root, stamp); os.makedirs(d)
    out = []
    for name, ids in packs.items():
        data = b"MPK1\n" + name.encode() * 50
        e = dict(pack=name, series=name.upper(), file=name + ".mpk", size=len(data), sha256=hashlib.sha256(data).hexdigest(), abi=stamp[:12], screen=stamp[13:],
                 modules=[dict(id=i, type=i.upper()) for i in ids])
        if damage: data = damage(e, data) or data
        open(os.path.join(d, name + ".mpk"), "wb").write(data)
        out.append(e)
    json.dump({"packs": out}, open(os.path.join(d, "catalog.json"), "w"))
    return root

def case(what, packs, ok, pack="new", stamp=S, build=S, damage=None):
    global bad
    with tempfile.TemporaryDirectory() as t:
        site = os.path.join(t, "site")
        catalog(os.path.join(site, "packs"), {"own": ["own.a"], "other": ["other.a"]})
        before = {f: open(os.path.join(site, "packs", S, f), "rb").read() for f in ("own.mpk", "other.mpk", "catalog.json")}
        new = catalog(os.path.join(t, "new"), packs, build, damage)
        r = subprocess.run([sys.executable, TOOL, "merge", "--site", site, "--new", new] + (["--pack", pack, "--stamp", stamp, "--commit", HASH] if pack else []), capture_output=True, text=True)
        now = {f: open(os.path.join(site, "packs", S, f), "rb").read() for f in before}
        names = [p["pack"] for p in json.loads(now["catalog.json"])["packs"]]
        good = (r.returncode == 0) == ok and now["other.mpk"] == before["other.mpk"]
        if ok: good = good and names[:2] == ["own", "other"] and set(packs) <= set(names)
        else: good = good and now == before
        if ok and pack: good = good and json.load(open(os.path.join(site, "packs", S, "sources.json")))[pack] == HASH
        print("PASS" if good else "FAIL", what, "" if good else r.stdout + r.stderr); bad += not good

case("a new pack is added, the others stay", {"new": ["new.a"]}, True)
case("a build of one pack given as another", {"other": ["other.a"]}, False, pack="new")
case("the project's own packs (no --pack)", {"own": ["own.a", "own.b"]}, True, pack=None)
case("a build that brings another pack along", {"new": ["new.a"], "own": ["own.a"]}, False)
case("a module id of another pack", {"new": ["own.a"]}, False)
case("built for another plugin", {"new": ["new.a"]}, False, build="d" * 12 + "-" + "e" * 12)
case("a file that does not match its hash", {"new": ["new.a"]}, False, damage=lambda e, d: d[:-1] + b"?")
case("not a pack file", {"new": ["new.a"]}, False, damage=lambda e, d: (e.update(sha256=hashlib.sha256(b"x" * len(d)).hexdigest()), b"x" * len(d))[1])
case("a file name that leaves the folder", {"new": ["new.a"]}, False, damage=lambda e, d: e.update(file="../new.mpk"))
sys.exit(1 if bad else 0)
