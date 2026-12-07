#!/usr/bin/env python3
"""Two big test patches for ModularMPC, written as presets for the SETTINGS list. Names, slots and jacks come from the build's own files
(modular/build/modules.txt and modular/store/store.json), so they follow the modules. The rack has 24 places (slots), one module in each,
in order; a place left empty is drawn as a one-unit gap, so these fill places 1, 2, 3 ... with no gaps.

  A  "Stress A full rack":    24 small modules (SYS-M100, SYS-55 and open-source families), 24 cables; play a note: KEYS > VCO > VCF > VCA sounds
  B  "Stress B big cards":    12 dense cards (the big SYS-M100 ones and the sequencers), 48 cables (past the 24 numbers, so tags run out)

  python3 tests/stress/make_stress.py [out dir]      then copy the .xpl files to <drive>/MPC Documents/Plugin Presets/Instruments/<plugin folder>/
"""
import json, os, subprocess, sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(HERE))
MOD = os.path.join(ROOT, "modular")
NJ, NS = 48, 24
STRIP = NS   # the bottom row is slot 24

mods, cur = {}, None
for line in open(os.path.join(MOD, "build/modules.txt")):
    line = line.rstrip("\n")
    if line.startswith("MODULE "):
        cur = line[7:]; mods[cur] = {"jacks": [], "id": None}
    elif line.startswith("I "):
        mods[cur]["id"] = line[2:].split("|")[0]
    elif line.startswith("C "):
        mods[cur].setdefault("controls", []).append(line[2:].split("|")[0])
    elif line.startswith("J "):
        n, o = line[2:].rsplit("|", 1); mods[cur]["jacks"].append((n, int(o)))
store = json.load(open(os.path.join(MOD, "store/store.json")))
units = {t: store["picker"]["modules"][t]["units"] for t in store["picker"]["modules"]}

def halves(t): return int(round(units[t] * 2))

def jack(slot_of, ref):
    """'MIDI-CV.CV' -> global jack number: the slot's first column * 48 + the jack's place on the card."""
    t, name = ref.split(".", 1) if ref.split(".", 1)[0] in slot_of else ("STRIP", ref.split(".", 1)[1])
    js = mods[t]["jacks"]
    names = [n for n, _ in js]
    i = names.index(name)
    return (STRIP if t == "STRIP" else slot_of[t]) * NJ + i, js[i][1]

def knobs(order, settings):
    """[(type, control name, 0..1)] -> the text of a knob settings file: 's03_c01 0.9' a line (slot, control: both counted from 1 in the names)."""
    lines = []
    for t, c, v in settings:
        lines.append("s%02d_c%02d %s" % (order.index(t), mods[t]["controls"].index(c) + 1, v))
    return "\n".join(lines) + "\n"

def build(order, cables, name_hint):
    slot_of, at, parts = {}, 0, []
    for t in order:
        slot_of[t] = at
        parts.append("m%d=%s:%d;" % (at, mods[t]["id"], halves(t)))
        at += 1
    assert at <= NS, (name_hint, at)
    cab = []
    for k, (a, b) in enumerate(cables):
        ja, oa = jack(slot_of, a); jb, ob = jack(slot_of, b)
        assert oa == 1 and ob == 0, (a, b, "an output goes to an input")
        cab.append("%d,%d,%d;" % (ja, jb, k % 4))
    return "modmpc1;f-1,0;i1;" + "".join(parts) + "".join(cab), at, len(cab)

# ---- A: many small modules ---------------------------------------------------------------------------------------------------------
ORDER_A = ["MIDI-CV", "KEYS", "VCO", "VCF", "ADSR", "VCA", "903A", "921", "904A", "902", "911", "CP3A", "995", "905", "912",
           "112S", "121S", "130S", "140S", "132S", "165S", "961", "962", "911A"]
CABLES_A = [
    ("KEYS.CV", "VCO.V/OCT"), ("KEYS.GATE", "ADSR.GATE"), ("VCO.SAW", "VCF.IN"), ("VCF.LPF", "VCA.IN"), ("ADSR.ENV", "VCA.CV"),
    ("ADSR.ENV", "VCF.FREQ IN"), ("VCA.OUT", "CP3A.INPUT 1"), ("MIDI-CV.CV", "921.FREQ IN 1"), ("MIDI-CV.GATE", "911.TRIGGER IN"),
    ("921.SAWTOOTH", "904A.SIGNAL IN"), ("911.OUTPUT", "904A.CONTROL IN 1"), ("904A.LOW PASS OUT", "902.SIGNAL IN 1"),
    ("911.OUTPUT", "902.CONTROL IN 1"), ("902.OUTPUT", "CP3A.INPUT 2"), ("903A.WHITE NOISE", "995.INPUT 1"), ("995.OUTPUT 1", "CP3A.INPUT 3"),
    ("921.PULSE", "995.INPUT 2"), ("995.OUTPUT 2", "902.SIGNAL IN 2"), ("CP3A.OUTPUT +", "905.SIGNAL IN"), ("VCA.OUT", "STRIP.L"),
    ("VCA.OUT", "STRIP.R"), ("902.OUTPUT", "912.SIGNAL IN"), ("912.ENVELOPE OUT", "995.INPUT 3"), ("KEYS.VELOCITY", "VCF.RES IN"),
]
# Play a note: KEYS > VCO > VCF > VCA, straight to the bottom row (the SYS-55 chain in the same rack is wired but quiet: its mixer and filter
# take about 30 dB each at their default settings). Knobs set so the voice is loud: filter open, a quick envelope at full sustain, VCA up.
KNOBS_A = knobs(ORDER_A, [("VCF", "CUTOFF", 0.9), ("ADSR", "ATTACK", 0.05), ("ADSR", "SUSTAIN", 1.0), ("VCA", "LEVEL", 1.0)]) + "out_level 1.0\n"

# ---- B: the four big cards, wired forward (110 -> 112 -> 121 -> 130 -> the bottom row), every output used, then doubled up ------------------
ORDER_B = ["110", "112", "121", "130", "140", "150", "172", "182", "132", "131", "165", "173"]
def forward():
    outs = {t: [n for n, o in mods[t]["jacks"] if o] for t in ORDER_B}
    ins = {t: [n for n, o in mods[t]["jacks"] if not o] for t in ORDER_B}
    out = []
    for m, t in enumerate(ORDER_B):
        for k, o in enumerate(outs[t]):
            if m + 1 < len(ORDER_B):
                nxt = ORDER_B[m + 1 + k % (len(ORDER_B) - m - 1)]
                out.append((t + "." + o, nxt + "." + ins[nxt][k % len(ins[nxt])]))
            else:
                out.append((t + "." + o, "STRIP." + ["L", "R", "MONO"][k % 3]))
    return out
CABLES_B = forward()
# more cables into other inputs of the next card: every output of cards 1-3 to every input of the card after it, until there are 48
for t, nxt in zip(ORDER_B, ORDER_B[1:]):
    for o in [n for n, x in mods[t]["jacks"] if x]:
        for i in [n for n, x in mods[nxt]["jacks"] if not x]:
            c = (t + "." + o, nxt + "." + i)
            if len(CABLES_B) < 48 and c not in CABLES_B: CABLES_B.append(c)
CABLES_B = [CABLES_B[i * len(CABLES_B) // 48] for i in range(48)] if len(CABLES_B) > 48 else CABLES_B   # (spread evenly: some of every card)
assert len(CABLES_B) == 48, len(CABLES_B)

if __name__ == "__main__":
    out = sys.argv[1] if len(sys.argv) > 1 else os.path.join(HERE, "out")
    os.makedirs(out, exist_ok=True)
    so = os.path.join(MOD, "build/stage/pack/build/native/modularmpc.so")        # the PC build (modular/build.sh makes it)
    folder = os.path.join(MOD, "build/stage/pack/build/OpenMPC - VST - ModularMPC")
    if not os.path.exists(so):
        print("no PC build of the plugin at", so, "- run modular/build.sh first"); sys.exit(1)
    tool = os.path.join(HERE, "make_preset")
    subprocess.check_call(["g++", "-std=c++17", "-O1", "-I", os.path.expanduser("~/mpc-plugin-builder-sdk-next/framework"), "-I", os.path.join(ROOT, "core/src"), "-I", os.path.join(MOD, "src"),
                           os.path.join(HERE, "make_preset.cpp"), "-o", tool, "-ldl"])
    lib = "/nvme/VST2 Plugins/OpenMPC - VST - ModularMPC/VST/modularmpc-arm64.so"
    for name, order, cables, kn in (("Stress A full rack", ORDER_A, CABLES_A, KNOBS_A), ("Stress B big cards", ORDER_B, CABLES_B, "out_level 1.0\n")):
        text, w, nc = build(order, cables, name)
        spec = os.path.join(out, name.replace(" ", "_") + ".txt")
        open(spec, "w").write(text)
        kfile = os.path.join(out, name.replace(" ", "_") + ".knobs")
        open(kfile, "w").write(kn)
        print("%s: %d modules in %d of 24 places, %d cables" % (name, len(order), w, nc))
        subprocess.check_call([tool, so, folder, spec, name, out, lib, kfile])
