#!/usr/bin/env python3
"""What your modules cost, and proof that an optimisation did not change the sound.

    python3 sdk/tools/perf.py <pack folder> cost                  ns a tick and % of a core at 96 kHz, per module
    python3 sdk/tools/perf.py <pack folder> save before.txt       a checksum of every module's output, bit for bit
    python3 sdk/tools/perf.py <pack folder> check before.txt      the same again: says which modules changed (none: the sound is identical)
    python3 sdk/tools/perf.py <pack folder> cost --arm64 DIR      also build an aarch64 program into DIR (run it on the device, see sdk/docs/PERFORMANCE.md)

Work on a module in three steps: `save` the checksums, change the code, `check`. A module that was only made cheaper has the same checksum; one whose
checksum changed sounds different (a new id, CONTRACT section 2). The pack needs pack.json, as modcheck does."""
import json, os, shutil, subprocess, sys

HERE = os.path.dirname(os.path.abspath(__file__))
CORE = os.path.join(os.path.dirname(os.path.dirname(HERE)), "core")

def build(pack, exe, zig=None):
    meta = json.load(open(os.path.join(pack, "pack.json")))
    flags = ["-std=c++17", "-O2", "-D_USE_MATH_DEFINES", "-I", os.path.join(CORE, "src"), "-I", os.path.join(CORE, "src", "cm"), "-I", os.path.join(pack, "src"),
             "-DPACK_ADD=%s" % meta["add"], '-DPACK_ENTRIES="%s"' % meta["entries"], os.path.join(HERE, "perf.cpp"), "-o", exe]
    cmd = (zig + ["c++", "-target", "aarch64-linux-gnu.2.31", "-mcpu=cortex_a55", "-s"] if zig else ["g++"]) + flags
    r = subprocess.run(cmd, capture_output=True, text=True)
    if r.returncode:
        sys.exit("the pack does not compile:\n" + "\n".join(r.stderr.splitlines()[:25]))

def main():
    a = sys.argv[1:]
    if len(a) < 2 or a[1] not in ("cost", "save", "check") or (a[1] != "cost" and len(a) < 3):
        print(__doc__)
        return 2
    pack, what = os.path.abspath(a[0]), a[1]
    work = os.path.join(pack, "build", "perf")
    os.makedirs(work, exist_ok=True)
    exe = os.path.join(work, "perf")
    build(pack, exe)
    if "--arm64" in a:
        z = shutil.which("zig")
        if not z:
            sys.exit("--arm64 needs zig on the PATH (pip install ziglang)")
        out = os.path.abspath(a[a.index("--arm64") + 1])
        os.makedirs(out, exist_ok=True)
        build(pack, os.path.join(out, "perf"), [z])
        print("device program: %s/perf  (run: taskset 20 ./perf cost  for a fast core, taskset 02 for a slow one)" % out)
    mode = "cost" if what == "cost" else "fingerprint"
    out = subprocess.run([exe, mode], capture_output=True, text=True, check=True).stdout
    if what == "cost":
        print(out, end="")
    elif what == "save":
        open(a[2], "w").write(out)
        print("saved %d checksums to %s" % (len(out.splitlines()), a[2]))
    else:
        before = dict(l.split() for l in open(a[2]) if l.strip())
        now = dict(l.split() for l in out.splitlines() if l.strip())
        changed = sorted(k for k in now if before.get(k) not in (None, now[k]))
        new = sorted(k for k in now if k not in before)
        gone = sorted(k for k in before if k not in now)
        for k in changed: print("CHANGED  ", k)
        for k in new: print("new      ", k)
        for k in gone: print("gone     ", k)
        print("%d modules: %d identical, %d changed" % (len(now), len(now) - len(changed) - len(new), len(changed)))
        return 1 if changed or gone else 0
    return 0

if __name__ == "__main__":
    sys.exit(main())
