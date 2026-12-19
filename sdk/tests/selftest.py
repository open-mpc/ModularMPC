#!/usr/bin/env python3
"""Does modcheck catch what it says it catches? Plants one defect at a time in a copy of sdk/template and requires the check to fail with
the expected finding; the untouched template must pass with no failure. Run after any change to sdk/tools/.
    python3 sdk/tests/selftest.py"""
import os, shutil, subprocess, sys, tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
SDK = os.path.dirname(HERE)
TEMPLATE = os.path.join(SDK, "template")
MODCHECK = os.path.join(SDK, "tools", "modcheck.py")

# (name, file, old, new, expected text in the output, lock first)
CASES = [
    ("a divide by zero gives non-finite output", "src/cm/atten.h",
     "std::clamp(jacks[kIn].readVoice(v) * gain + offset, -15.0, 15.0)", "jacks[kIn].readVoice(v) / (c(cGain) - 1.0)", "every input patched to +-5 V audio: finite", False),
    ("an output past 30 V", "src/cm/atten.h",
     "std::clamp(jacks[kIn].readVoice(v) * gain + offset, -15.0, 15.0)", "(jacks[kIn].readVoice(v) * gain + offset) * 1000.0", "within +-30 V", False),
    ("a phase that prepare() does not reset", "src/cm/lfo.h",
     "m_fs = fs;\n\t\tm_phase = 0;", "m_fs = fs;", "prepare() resets everything", False),
    ("two controls of one name", "src/cm/atten.h",
     'addControl("OFFSET", 0.5);', 'addControl("GAIN", 0.5);', "control names are unique", False),
    ("output that differs between two identical modules", "src/cm/atten.h",
     "const double gain = (c(cGain) - 0.5) * 2,", "static unsigned cnt = 0; const double gain = (c(cGain) - 0.5) * 2 + 1e-9 * double(++cnt % 7),", "give the same signal", False),
    ("a module far over the CPU budget", "src/cm/atten.h",
     "jacks[kOut].setVoltage(v, x);", "double y = x; for (int k = 0; k < 400; ++k) y += 1e-12 * std::sin(y + k); jacks[kOut].setVoltage(v, y);", "CPU within the budget", False),
    ("a card that lacks a control", "tools/cards.py",
     ', K("OFFSET", U / 4, 80, 12, "OFFSET", marks=["-", "0", "+"])', "", "control missing: OFFSET", False),
    ("a card with a jack the engine does not have", "tools/cards.py",
     'jacks(BOTJ, ("IN", U / 4)))', 'jacks(BOTJ, ("IN", U / 4), ("GHOST", U / 4 + 20)))', "jack not in engine: GHOST", False),
    ("two jacks 5 mm apart", "tools/cards.py",
     '("INV", W05[1])', '("INV", W05[0] + 5)', "mm apart (15 mm or more)", False),
    ("a knob in the Q-Link strip", "tools/cards.py",
     'K("GAIN", U / 4, 52, 15,', 'K("GAIN", U / 4, 15, 15,', "Q-Link strip", False),
    ("a Q-Link for a control that does not exist", "tools/pack.py",
     'one("ATTEN", ["GAIN", "OFFSET"])', 'one("ATTEN", ["GAIN", "OFFSET", "NOPE"])', "not a control of the module", False),
    ("a control reordered after the lock", "src/cm/atten.h",
     'addControl("GAIN", 1.0);   // unity when a patch is new: the knob at the top\n\t\taddControl("OFFSET", 0.5); // 0 V: the knob\'s middle',
     'addControl("OFFSET", 0.5);\n\t\taddControl("GAIN", 1.0);', "controls changed, reordered or resized", True),
    ("a card's width changed after the lock", "tools/cards.py",
     '"ATTEN": (0.5, head("ATTEN", 0.5)', '"ATTEN": (1, head("ATTEN", 1)', "the card's width changed", True),
    ("a jack removed after the lock", "src/cm/atten.h",
     'addOut("INV");', "", "jacks changed or reordered", True),
    ("an id that is already the catalogue's", "src/cm/entries.h",
     '"example.atten"', '"basics.vco"', "already", False),
    ("a licence the project cannot take", "pack.json",
     '"licence": "AGPL-3.0-only"', '"licence": "GPL-2.0-only"', "is not one this AGPL-3.0 project can take", False),
    ("an unknown category", "src/cm/entries.h",
     '"utilities", "ATTENUVERTER', '"synths", "ATTENUVERTER', "categories are from the fixed list", False),
    ("a description over 31 characters", "src/cm/entries.h",
     '"ATTENUVERTER AND OFFSET"', '"AN ATTENUVERTER WITH AN OFFSET AND AN INVERTED OUTPUT"', "description is 1-31 characters", False),
    ("two panels that touch", "tools/cards.py",
     'K("OFFSET", U / 4, 80, 12, "OFFSET", marks=["-", "0", "+"])]', 'K("OFFSET", U / 4, 80, 12, "OFFSET", marks=["-", "0", "+"]), dict(T(" ", 10, 40, 2.0), panel=(4, 14, 30, 60)), dict(T(" ", 40, 40, 2.0), panel=(30, 14, 56, 60))]', "touch (0.0 mm apart)", False),
    ("panels with different gaps", "tools/cards.py",
     'K("OFFSET", U / 4, 80, 12, "OFFSET", marks=["-", "0", "+"])]', 'K("OFFSET", U / 4, 80, 12, "OFFSET", marks=["-", "0", "+"]), dict(T(" ", 10, 40, 2.0), panel=(4, 14, 14, 60)), dict(T(" ", 20, 40, 2.0), panel=(16, 14, 26, 60)), dict(T(" ", 40, 40, 2.0), panel=(29, 14, 39, 60))]', "the others are", False),
    ("a knob whose touch box covers a jack", "tools/cards.py",
     'K("GAIN", U / 4, 52, 15,', 'K("GAIN", U / 4, 52, 60,', "touch box covers jack", False),
    ("a normal that is not an output of the module", "tools/cards.py",
     '+ jacks(BOTJ, ("IN", U / 4))),', '+ [dict(j, normal="GHOST") for j in jacks(BOTJ, ("IN", U / 4))]),', "is not an output jack of the module", False),
    ("a manifest without an author", "pack.json",
     '"author": "Your name or handle",', "", "lacks 'author'", False),
]

def run(pack, *extra):
    r = subprocess.run([sys.executable, MODCHECK, pack, *extra], capture_output=True, text=True)
    return r.returncode, r.stdout + r.stderr

def main():
    bad = 0
    work = tempfile.mkdtemp(prefix="sdk-selftest-")
    try:
        shutil.copytree(TEMPLATE, os.path.join(work, "clean"), ignore=shutil.ignore_patterns("build"))
        code, out = run(os.path.join(work, "clean"))
        good = code == 0 and "0 failure(s)" in out
        print("%s the untouched template passes" % ("PASS" if good else "FAIL"))
        if not good:
            print(out); bad += 1
        for name, f, old, new, expect, lock in CASES:
            d = os.path.join(work, "case")
            shutil.rmtree(d, ignore_errors=True)
            shutil.copytree(TEMPLATE, d, ignore=shutil.ignore_patterns("build"))
            if lock:
                run(d, "--update-lock")
            path = os.path.join(d, f)
            text = open(path).read()
            if old not in text:
                print("FAIL %s: selftest is out of date (text not found in %s)" % (name, f)); bad += 1; continue
            open(path, "w").write(text.replace(old, new, 1))
            code, out = run(d)
            caught = code != 0 and ("FAIL" in out) and expect in out
            print("%s catches: %s" % ("PASS" if caught else "FAIL", name))
            if not caught:
                bad += 1
                print("   wanted '%s'; exit %d; output:\n%s" % (expect, code, "\n".join("   " + l for l in out.splitlines()[-14:])))
    finally:
        shutil.rmtree(work, ignore_errors=True)
    print("\nselftest: %s" % ("PASSED" if not bad else "%d problem(s)" % bad))
    sys.exit(1 if bad else 0)

if __name__ == "__main__":
    main()
