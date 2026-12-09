#!/usr/bin/env python3
"""Builds the packs of packs/registry.json into one download catalog.
    python3 core/tools/build_registry.py <out folder> [--community-only] [--only PACK,...]
For each entry: the source is fetched (this repository's folder, or another repository at its exact commit), checked by sdk/tools/modcheck.py,
and built by core/tools/make_pack.py. Then core/tools/make_catalog.py writes <out>/<abi>-<screen>/catalog.json with each pack's .mpk.
--community-only skips the entries that are in this repository (the CI builds those that come from others; the series that ship with the
plugin need its Blender art and are built on the maintainers' computer: modular/build.sh). Needs modular/build.sh prepare first.
The source's own Python and C++ run during the build: run this only where that is safe (CI with no secrets, a container)."""
import json, os, re, shutil, subprocess, sys

REPO = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
CORE = os.path.join(REPO, "core", "tools")

def run(cmd, **kw):
    r = subprocess.run(cmd, **kw)
    if r.returncode:
        sys.exit("failed: " + " ".join(map(str, cmd)))

def fetch(entry, into):
    url, commit = entry["repo"], entry["commit"]
    if not re.fullmatch(r"https://github\.com/[A-Za-z0-9_.\-]+/[A-Za-z0-9_.\-]+", url) or not re.fullmatch(r"[0-9a-f]{40}", commit):
        sys.exit("%s: `repo` must be a GitHub https URL and `commit` a full 40-character hash" % entry["pack"])
    os.makedirs(into)
    run(["git", "init", "-q", into])
    run(["git", "-C", into, "fetch", "-q", "--depth", "1", url, commit])
    run(["git", "-C", into, "checkout", "-q", "FETCH_HEAD"])
    shutil.rmtree(os.path.join(into, ".git"), ignore_errors=True)
    return os.path.join(into, entry.get("path", "."))

def main():
    args = sys.argv[1:]
    only = None
    if "--only" in args:
        only = args[args.index("--only") + 1].split(",")
        del args[args.index("--only"):args.index("--only") + 2]
    community = "--community-only" in args
    args = [a for a in args if not a.startswith("--")]
    if len(args) != 1:
        sys.exit(__doc__)
    out = os.path.abspath(args[0])
    reg = json.load(open(os.environ.get("REGISTRY") or os.path.join(REPO, "packs", "registry.json")))   # (REGISTRY: another file, for trying a source before it is listed)
    names = [e["pack"] for e in reg["packs"]]
    if len(set(names)) != len(names):
        sys.exit("a pack name is used twice")
    tmp = os.environ.get("PACK_TMP", "/var/tmp")
    shutil.rmtree(out, ignore_errors=True)
    built = []
    for e in reg["packs"]:
        if (only and e["pack"] not in only) or (community and e.get("source") == "this"):
            continue
        print("== %s" % e["pack"], flush=True)
        if e.get("source") == "this":
            folder = os.path.join(REPO, e["path"])
        else:
            folder = fetch(e, os.path.join(tmp, "registry-%s-%d" % (e["pack"], os.getpid())))
        if json.load(open(os.path.join(folder, "pack.json")))["pack"] != e["pack"]:
            sys.exit("%s: its pack.json names another pack" % e["pack"])
        if e.get("source") != "this":
            run([sys.executable, os.path.join(REPO, "sdk", "tools", "modcheck.py"), folder, "--skip-run"])
        dest = os.path.join(out, "packs", e["pack"])
        run([sys.executable, os.path.join(CORE, "make_pack.py"), folder, dest] + (["--default"] if e.get("bundled") else []))
        built.append(dest)
    if built:
        run([sys.executable, os.path.join(CORE, "make_catalog.py"), os.path.join(out, "catalog")] + built)

if __name__ == "__main__":
    try:
        main()
    finally:
        for d in __import__("glob").glob(os.path.join(os.environ.get("PACK_TMP", "/var/tmp"), "registry-*-%d" % os.getpid())):
            shutil.rmtree(d, ignore_errors=True)
