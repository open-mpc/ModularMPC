#!/usr/bin/env python3
"""The 110's VCF (src/cm/vcf110.h) against ngspice: the schematic's resistors, capacitors and diodes as parts, the four BA662s as
tanh current sources, the followers ideal; driven by a sine at IC7A's output. RMS difference in dB under the signal.
    g++ -std=c++17 -O2 -I src tests/vcf_dump.cpp -o build/vcf_dump && python3 tools/spice/vcf110_check.py"""
import math, os, subprocess, tempfile

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
VT, C = 0.025693, 470e-12


def audio(x):
    k = 3.469
    return math.expm1(k * x) / math.expm1(k)


def deck(cut, res, amp, f, secs):
    beta = 1 / (1 / 560 + 1 / 33e3 + 1 / 68e3) / 68e3
    iabc = 2 * math.pi * cut * C * 2 * VT / beta
    a = 1 - audio(1 - res)
    L = ["* centum 110 vcf", "Vin in 0 SIN(0 %g %g)" % (amp, f)]
    prev = "in"
    for k, rin in enumerate((33e3, 68e3, 68e3, 33e3), 1):
        L += ["Ri%d %s n%d %g" % (k, prev, k, rin), "Rf%d o%d n%d 68k" % (k, k, k), "Rg%d n%d 0 560" % (k, k)]
        plus = "v(p)" if k == 1 else "0"
        L += ["Bota%d 0 c%d I=%.12g*tanh((%s-v(n%d))/%.12g)" % (k, k, iabc, plus, k, 2 * VT), "C%d c%d 0 470p" % (k, k),
              "Bbuf%d o%d 0 V=v(c%d)" % (k, k, k)]
        prev = "o%d" % k
    L += ["C9 o4 ac 10u", "Rdc ac 0 1meg",
          "R140 ac top 10k", "Rpa top w %g" % max((1 - a) * 100e3, 0.1), "Rpb w bot %g" % max(a * 100e3, 0.1), "R66 bot 0 100",
          "R139 w 0 10k", "D1 w 0 dm", "D2 0 w dm", "R94 w p 6.8k", "R71 p 0 560", ".model dm D(IS=2.52e-9 N=1.752)",
          ".options reltol=1e-6 abstol=1e-15 vntol=1e-9 method=gear", ".tran 50n %g 0 50n uic" % secs,
          ".control", "run", "wrdata OUT v(ac)", ".endc", ".end"]
    return "\n".join(L) + "\n"


def spice(text):
    d = tempfile.mkdtemp(dir=os.path.join(ROOT, "build"))
    out = os.path.join(d, "out.txt")
    p = os.path.join(d, "vcf.cir")
    open(p, "w").write(text.replace("wrdata OUT", "wrdata " + out))
    subprocess.run(["ngspice", "-b", p], capture_output=True, text=True, cwd=d)
    t, v = zip(*[(float(a), float(b)) for a, b in (l.split()[:2] for l in open(out))])
    return t, v


def interp(t, v, xs):
    j, out = 0, []
    for x in xs:
        while j < len(t) - 2 and t[j + 1] < x:
            j += 1
        a = (x - t[j]) / (t[j + 1] - t[j]) if t[j + 1] > t[j] else 0
        out.append(v[j] + a * (v[j + 1] - v[j]))
    return out


CASES = [  # cutoff Hz, RES slider, input V peak, signal Hz
    (1000, 0.0, 0.3, 300), (1000, 0.5, 0.3, 900), (2000, 0.6, 1.35, 440), (5000, 0.3, 1.35, 2000), (500, 0.65, 2.0, 500), (1000, 1.0, 0.3, 300)]


def main():
    secs, worst = 0.06, -999.0
    print("cutoff   res   amp  signal   error under signal (dB) at 96k / 192k")
    for cut, res, amp, f in CASES:
        t, v = spice(deck(cut, res, amp, f, secs))
        out = []
        for fs in (96000, 192000):
            r = subprocess.run([os.path.join(ROOT, "build", "vcf_dump"), str(fs), str(cut), str(res), str(amp), str(f), str(secs)],
                               capture_output=True, text=True)
            y = [float(x) for x in r.stdout.split()]
            n0 = int(len(y) * 0.6)
            ref = interp(t, v, [k / fs for k in range(n0, len(y))])
            ya = y[n0:]
            mr, my = sum(ref) / len(ref), sum(ya) / len(ya)   # (the coupling capacitor's residue differs by its start-up)
            ref = [x - mr for x in ref]
            ya = [x - my for x in ya]
            sig = math.sqrt(sum(x * x for x in ref) / len(ref))
            if res > 0.7:   # self-oscillating: the phases drift apart, so compare level instead
                lv = math.sqrt(sum(x * x for x in ya) / len(ya))
                out.append("level %+.2f dB" % (20 * math.log10(lv / sig)))
                continue
            e = math.sqrt(sum((a - b) ** 2 for a, b in zip(ya, ref)) / len(ref))
            db = 20 * math.log10(e / sig + 1e-12)
            if fs == 96000:
                worst = max(worst, db)
            out.append("%.1f" % db)
        print("%6d  %4.2f  %4.2f  %6d   %s" % (cut, res, amp, f, "  ".join(out)))
    print("worst at 96 kHz (not self-oscillating): %.1f dB" % worst)


if __name__ == "__main__":
    main()
