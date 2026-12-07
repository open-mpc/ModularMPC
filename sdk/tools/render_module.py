#!/usr/bin/env python3
"""Hear a module without an MPC: render it to a WAV file.

    python3 sdk/tools/render_module.py <pack folder> <module id> <out.wav> [--seconds 4] [--out-jack NAME]
                                       [--set CONTROL=VALUE ...] [--in JACK=SOURCE ...]
    python3 sdk/tools/render_module.py sdk/template template.atten out.wav --in IN=saw:220 --set LEVEL=0.5

SOURCE patches an input: saw:HZ, sine:HZ, square:HZ, noise, gate:SECONDS, const:VOLTS, note:MIDI (1 V per octave, 0 V at C4). An input left out is
unplugged (it reads its normal), so an oscillator needs no input and a filter needs `--in SIG=saw:110` or similar. The output is mono, 48 kHz, 16 bit,
10 V full scale. It runs the same module code the plugin does, at the module's own sample rate (decimated to 48 kHz). Build as modcheck does; the pack
needs `pack.json` (or pass --add and --entries as modcheck's docstring shows)."""
import json, os, subprocess, sys

HERE = os.path.dirname(os.path.abspath(__file__))
CORE = os.path.join(os.path.dirname(os.path.dirname(HERE)), "core")

def main():
    a = sys.argv[1:]
    if len(a) < 3 or a[0] in ("-h", "--help"):
        print(__doc__)
        return 2
    pack, rest = os.path.abspath(a[0]), a[1:]
    add = entries = None
    while rest and rest[0] in ("--add", "--entries"):
        if rest[0] == "--add": add = rest[1]
        else: entries = rest[1]
        rest = rest[2:]
    pj = os.path.join(pack, "pack.json")
    if add is None:
        if not os.path.exists(pj):
            print("no pack.json in %s: pass --add <registry function> --entries <header>, as modcheck's docstring shows" % pack)
            return 2
        m = json.load(open(pj))
        add, entries = m["add"], m["entries"]
    out = os.path.join(pack, "build", "render")
    os.makedirs(out, exist_ok=True)
    exe = os.path.join(out, "render")
    cmd = ["g++", "-std=c++17", "-O2", "-I", os.path.join(CORE, "src"), "-I", os.path.join(CORE, "src", "cm"), "-I", os.path.join(pack, "src"),
           "-DPACK_ADD=%s" % add, '-DPACK_ENTRIES="%s"' % entries, os.path.join(HERE, "render.cpp"), "-o", exe]
    r = subprocess.run(cmd, capture_output=True, text=True)
    if r.returncode:
        print("the pack does not compile:\n" + "\n".join(r.stderr.splitlines()[:25]))
        return 1
    return subprocess.run([exe] + rest).returncode

if __name__ == "__main__":
    sys.exit(main())
