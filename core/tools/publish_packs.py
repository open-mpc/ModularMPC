#!/usr/bin/env python3
"""Puts packs on the site: what .github/workflows/publish.yml and docs/site/publish.sh use. It never runs a pack's code.

    publish_packs.py plan  --release TAG --site DIR [--only PACK]
        which community packs of packs/registry.json the released plugin's catalog lacks or has at another commit. Prints GitHub outputs:
        ref (the commit to build with), stamp (the plugin's <abi>-<screen>), packs (a JSON list of {"pack", "commit"}).
    publish_packs.py merge --site DIR --new DIR [--pack NAME --stamp STAMP --commit HASH]
        adds the packs of a catalog folder (core/tools/make_catalog.py's output: <new>/<stamp>/catalog.json and its .mpk files) to the site's,
        keeping every other pack. With --pack, only that pack and only for that stamp: anything else in it is an error.
    publish_packs.py verify --release TAG --stamp STAMP --site DIR [--wait SECONDS]
        downloads the catalog and every pack from the address in core/src/pack_download.h and compares them with the site's files (a difference is an
        error); then says if the released plugin has another address built in, and whether that one works (a warning: only a new plugin can fix it).

The site's packs/<stamp>/sources.json holds the commit each community pack was built from."""
import argparse, hashlib, json, os, re, shutil, subprocess, sys, time, urllib.request

REPO = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
STAMP = re.compile(r"[0-9a-f]{12}-[0-9a-f]{12}")
PACK = re.compile(r"[a-z0-9][a-z0-9-]{0,39}")
MAX_PACK = 64 << 20

def git(*a):
    return subprocess.run(["git", "-C", REPO] + list(a), check=True, capture_output=True).stdout

def show(ref, path):
    return git("show", "%s:%s" % (ref, path))

def stamp_of(ref):
    """The two stamps of the plugin at a commit, from its files (the ABI headers are listed in its own core/tools/stamps.py)."""
    names = re.search(r"ABI_HEADERS = \(([^)]*)\)", show(ref, "core/tools/stamps.py").decode()).group(1)
    h = hashlib.sha256(b"")
    for n in re.findall(r'"([^"]+)"', names):
        h.update(show(ref, "core/src/cm/" + n))
    return "%s-%s" % (h.hexdigest()[:12], show(ref, "modular/store/screen.txt").decode().strip())

def load(path, default):
    return json.load(open(path)) if os.path.exists(path) else default

def write(path, value):
    with open(path + ".new", "w") as f:
        json.dump(value, f, separators=(",", ":"))
    os.replace(path + ".new", path)

def plan(a):
    stamp = stamp_of(a.release)
    # today's sources if they make the same plugin (they may hold fixes to the build itself), else the release's own
    same = stamp_of("HEAD") == stamp and show("HEAD", "modular/ZIG_VERSION") == show(a.release, "modular/ZIG_VERSION")
    ref = git("rev-parse", ("HEAD" if same else a.release) + "^{commit}").decode().strip()
    where = os.path.join(a.site, "packs", stamp)
    have = load(os.path.join(where, "sources.json"), {})
    listed = {p["pack"] for p in load(os.path.join(where, "catalog.json"), {"packs": []})["packs"]}
    todo = []
    for e in json.load(open(os.path.join(REPO, "packs", "registry.json")))["packs"]:
        if e.get("source") == "this" or (a.only and e["pack"] != a.only):
            continue
        if not PACK.fullmatch(e["pack"]) or not re.fullmatch(r"[0-9a-f]{40}", e["commit"]):
            sys.exit("registry: a bad pack name or commit: %r" % e["pack"])
        if a.only or e["pack"] not in listed or have.get(e["pack"]) != e["commit"]:
            todo.append({"pack": e["pack"], "commit": e["commit"]})
    print("ref=%s\nstamp=%s\npacks=%s" % (ref, stamp, json.dumps(todo)))

def merge(a):
    if bool(a.pack) != bool(a.stamp) or bool(a.pack) != bool(a.commit):
        sys.exit("--pack, --stamp and --commit go together")
    stamps = sorted(d for d in os.listdir(a.new) if os.path.isdir(os.path.join(a.new, d)))
    if not stamps or not all(STAMP.fullmatch(s) for s in stamps):
        sys.exit("no <abi>-<screen> folders in %s: %s" % (a.new, stamps))
    if a.pack and stamps != [a.stamp]:
        sys.exit("%s was built for %s, not for the released plugin (%s)" % (a.pack, stamps, a.stamp))
    for stamp in stamps:
        src, dst = os.path.join(a.new, stamp), os.path.join(a.site, "packs", stamp)
        fresh = json.load(open(os.path.join(src, "catalog.json")))["packs"]
        if a.pack and [p.get("pack") for p in fresh] != [a.pack]:
            sys.exit("the build of %s holds other packs: %s" % (a.pack, [p.get("pack") for p in fresh]))
        packs = load(os.path.join(dst, "catalog.json"), {"packs": []})["packs"]
        for p in fresh:
            name = p["pack"]
            if not PACK.fullmatch(name) or p["file"] != name + ".mpk" or "%s-%s" % (p["abi"], p["screen"]) != stamp:
                sys.exit("a bad catalog entry: %r" % name)
            path = os.path.join(src, p["file"])
            if os.path.islink(path) or not 0 < os.path.getsize(path) <= MAX_PACK:
                sys.exit("%s: not a pack file of a fair size" % p["file"])
            data = open(path, "rb").read()
            if not data.startswith(b"MPK1\n") or len(data) != p["size"] or hashlib.sha256(data).hexdigest() != p["sha256"]:
                sys.exit("%s does not match its entry" % p["file"])
            taken = {v: o["pack"] for o in packs if o["pack"] != name for m in o["modules"] for v in (m["id"], m["type"])}
            for m in p["modules"]:
                for v in (m["id"], m["type"]):
                    if v in taken:
                        sys.exit("%s: %s is already in %s" % (name, v, taken[v]))
            os.makedirs(dst, exist_ok=True)
            shutil.copyfile(path, os.path.join(dst, p["file"] + ".new"))
            os.replace(os.path.join(dst, p["file"] + ".new"), os.path.join(dst, p["file"]))
            at = [i for i, o in enumerate(packs) if o["pack"] == name]
            if at: packs[at[0]] = p
            else: packs.append(p)
            print("%s: %s %s (%d modules)" % (stamp, name, "updated" if at else "added", len(p["modules"])))
        write(os.path.join(dst, "catalog.json"), {"packs": packs})
        if a.pack:
            src_file = os.path.join(dst, "sources.json")
            write(src_file, dict(load(src_file, {}), **{a.pack: a.commit}))

def base_of(ref):
    return re.search(r'kBase = "([^"]+)"', show(ref, "core/src/pack_download.h").decode()).group(1)

def fetched(url):
    """The SHA-256 of what is at `url`, or why there is none."""
    try:
        q = urllib.request.Request(url + "?t=%d" % time.time(), headers={"User-Agent": "ModularMPC"})
        return hashlib.sha256(urllib.request.urlopen(q, timeout=60).read()).hexdigest(), ""
    except Exception as e:
        return None, str(e)

def verify(a):
    base, old = base_of("HEAD") + a.stamp + "/", base_of(a.release) + a.stamp + "/"
    folder = os.path.join(a.site, "packs", a.stamp)
    files = ["catalog.json"] + [p["file"] for p in json.load(open(os.path.join(folder, "catalog.json")))["packs"]]
    end = time.time() + a.wait
    for f in files:
        want = hashlib.sha256(open(os.path.join(folder, f), "rb").read()).hexdigest()
        while True:
            got, why = fetched(base + f)
            if got == want:
                print("ok   " + base + f); break
            if time.time() > end:
                sys.exit("FAIL %s%s: %s" % (base, f, why or "an older or other file"))
            time.sleep(10)
    if old != base:
        why = fetched(old + "catalog.json")[1]
        print("::warning::%s looks for packs at %s: %s" % (a.release, old, "users of it cannot download (%s); they need a newer plugin" % why if why else "works"))

if __name__ == "__main__":
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    sub = ap.add_subparsers(dest="cmd", required=True)
    p = sub.add_parser("plan"); p.add_argument("--release", required=True); p.add_argument("--site", required=True); p.add_argument("--only")
    p = sub.add_parser("merge"); p.add_argument("--site", required=True); p.add_argument("--new", required=True)
    for o in ("--pack", "--stamp", "--commit"): p.add_argument(o)
    p = sub.add_parser("verify"); p.add_argument("--release", required=True); p.add_argument("--stamp", required=True); p.add_argument("--site", required=True)
    p.add_argument("--wait", type=int, default=0)
    a = ap.parse_args()
    {"plan": plan, "merge": merge, "verify": verify}[a.cmd](a)
