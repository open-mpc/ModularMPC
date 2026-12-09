// Offline checks of SYS-55's engine against the figures of the Technical Service Manual (see docs/circuit.md).
//   g++ -std=c++17 -O2 -Wall -Wextra -I src tests/engine_test.cpp -o build/engine_test && ./build/engine_test
#include <cmath>
#include <complex>
#include <cstdio>
#include <functional>
#include <memory>
#include <string>
#include <vector>

#include "cm/all.h"
#include "cm/rack.h"

using namespace cm;

static int fails = 0;
static void check(const char *what, double got, double lo, double hi)
{
	const bool ok = got >= lo && got <= hi;
	std::printf("%s %-58s %10.4f  (%g .. %g)\n", ok ? "PASS" : "FAIL", what, got, lo, hi);
	if (!ok) ++fails;
}
static constexpr double kFs = 96000; // the rack's rate

// A module on its own, its inputs driven by functions of the sample number.
struct Rig {
	Module &m;
	std::vector<std::unique_ptr<Jack>> src;
	std::vector<std::function<double(long)>> fn;
	std::vector<int> at;
	long n = 0;
	explicit Rig(Module &mod) : m(mod) { m.prepare(kFs); }
	void drive(const char *jack, std::function<double(long)> f)
	{
		const int j = m.jack(jack);
		if (j < 0) { std::printf("FAIL no jack %s\n", jack); ++fails; return; }
		src.push_back(std::make_unique<Jack>());
		src.back()->isOutput = true;
		m.jacks[size_t(j)].plugged = true;
		m.jacks[size_t(j)].net = {src.back().get()};
		fn.push_back(f);
		at.push_back(j);
	}
	void constant(const char *jack, double v) { drive(jack, [v](long) { return v; }); }
	void step()
	{
		for (size_t i = 0; i < src.size(); ++i) src[i]->out = fn[i](n);
		m.tick(Bus());
		++n;
	}
	std::vector<double> run(const char *out, double secs)
	{
		const int o = m.jack(out);
		std::vector<double> v;
		for (long i = 0, e = long(secs * kFs); i < e; ++i) { step(); v.push_back(m.jacks[size_t(o)].out); }
		return v;
	}
};
static double rms(const std::vector<double> &x, size_t from = 0)
{
	double s = 0, m = 0;
	for (size_t i = from; i < x.size(); ++i) m += x[i];
	m /= double(x.size() - from);
	for (size_t i = from; i < x.size(); ++i) s += (x[i] - m) * (x[i] - m);
	return std::sqrt(s / double(x.size() - from));
}
static double maxOf(const std::vector<double> &x) { double m = -1e9; for (double v : x) m = std::max(m, v); return m; }
static double minOf(const std::vector<double> &x) { double m = 1e9; for (double v : x) m = std::min(m, v); return m; }
static double hzOf(const std::vector<double> &x) // rising zero crossings of the signal about its mean
{
	double mean = 0;
	for (double v : x) mean += v;
	mean /= double(x.size());
	double first = -1, last = 0;
	int n = 0;
	for (size_t i = 1; i < x.size(); ++i)
		if (x[i - 1] < mean && x[i] >= mean) {
			const double t = double(i - 1) + (mean - x[i - 1]) / (x[i] - x[i - 1]);
			if (first < 0) first = t; else ++n;
			last = t;
		}
	return n ? n * kFs / (last - first) : 0;
}
static double toneAmp(const std::vector<double> &x, double hz, size_t from)
{
	double re = 0, im = 0;
	for (size_t i = from; i < x.size(); ++i) {
		re += x[i] * std::cos(2 * M_PI * hz * double(i) / kFs);
		im += x[i] * std::sin(2 * M_PI * hz * double(i) / kFs);
	}
	return 2 * std::hypot(re, im) / double(x.size() - from);
}
static double band(const std::vector<double> &x, double lo, double hi) // mean power density between lo and hi (naive DFT, bins 5 Hz apart)
{
	double p = 0;
	int n = 0;
	for (double f = lo; f < hi; f += 5.0, ++n) {
		const double a = toneAmp(x, f, 0);
		p += a * a;
	}
	return p / n;
}
static double gainAt(Module &m, const char *in, const char *out, double hz, double amp = 1.0)
{
	Rig r(m);
	r.drive(in, [=](long i) { return amp * std::sin(2 * M_PI * hz * double(i) / kFs); });
	const auto y = r.run(out, 0.5);
	return toneAmp(y, hz, y.size() / 2) / amp;
}

int main()
{
	std::printf("-- 921\n");
	{
		auto setup = [](G921 &o, int range, double knob) { o.controls[G921::cRange].value = range; o.controls[G921::cFreq].value = knob; };
		G921 o;
		Rig r(o);
		setup(o, 3, 0.5);
		auto y = r.run("SINE", 1.0);
		check("8', 0 V: C2, Hz", hzOf(y), 65.0, 65.8);
		check("sine: +-5 V peak", maxOf(y), 4.97, 5.0);
		const double base = hzOf(y);
		G921 o2; Rig r2(o2); setup(o2, 3, 0.5); r2.constant("FREQ IN 1", 1.0);
		check("+1 V: an octave up", hzOf(r2.run("SINE", 1.0)) / base, 1.99, 2.01);
		G921 o3; Rig r3(o3); setup(o3, 3, 0.5); r3.constant("FREQ IN 1", 1.0); r3.constant("FREQ IN 2", 0.5);
		check("two inputs add: +1.5 V", hzOf(r3.run("SINE", 1.0)) / base, 2.82, 2.84);
		G921 o4; Rig r4(o4); setup(o4, 3, 1.0);
		check("FREQUENCY at the top: +1 octave", hzOf(r4.run("SINE", 1.0)) / base, 1.99, 2.01);
		G921 o5; Rig r5(o5); setup(o5, 5, 0.5);
		check("2' is two octaves above 8'", hzOf(r5.run("SINE", 0.5)) / base, 3.98, 4.02);
		G921 o6; Rig r6(o6); setup(o6, 0, 0.5);
		check("LO: 5 Hz (the 921B measured 2 .. 13 Hz on its knob)", hzOf(r6.run("SINE", 4.0)), 4.9, 5.3);
		G921 o7; Rig r7(o7); setup(o7, 6, 0.5);
		check("1' is three octaves above 8'", hzOf(r7.run("SINE", 0.5)) / base, 7.96, 8.04);
		// waves
		G921 w; Rig rw(w); setup(w, 4, 0.5);
		rw.step();
		std::vector<double> saw, tri, pul;
		for (long i = 0; i < long(kFs); ++i) { rw.step(); saw.push_back(w.jacks[G921::kSaw].out); tri.push_back(w.jacks[G921::kTri].out); pul.push_back(w.jacks[G921::kPulse].out); }
		check("saw: rms 5 / sqrt 3", rms(saw), 2.85, 2.92);
		check("triangle: rms 5 / sqrt 3", rms(tri), 2.85, 2.92);
		check("pulse at 50 %: rms 5", rms(pul), 4.9, 5.05);
		check("saw swings the full 10 V", maxOf(saw) - minOf(saw), 9.85, 10.1);
		auto duty = [&](double width) {
			G921 d; Rig rd(d); setup(d, 4, 0.5); d.controls[G921::cWidth].value = width;
			long hi = 0, n = long(kFs);
			for (long i = 0; i < n; ++i) { rd.step(); hi += d.jacks[G921::kPulse].out > 0; }
			return double(hi) / double(n);
		};
		check("width knob at 0: a narrow pulse (5 %)", duty(0), 0.04, 0.07);
		check("width knob at 1: 95 %", duty(1), 0.93, 0.96);
		{ // PW IN: +5 V widens it
			G921 d; Rig rd(d); setup(d, 4, 0.5); rd.constant("PW IN", 5.0);
			long hi = 0, n = long(kFs);
			for (long i = 0; i < n; ++i) { rd.step(); hi += d.jacks[G921::kPulse].out > 0; }
			check("PW IN +5 V: wider", double(hi) / double(n), 0.9, 0.97);
		}
		{ // sync: a 100 Hz saw reset by a 150 Hz pulse runs at 150
			G921 d; Rig rd(d); setup(d, 4, 0.5);
			rd.drive("SYNC IN", [](long i) { return std::fmod(double(i), kFs / 150.0) < 40 ? 5.0 : 0.0; });
			check("hard sync: the master's Hz", hzOf(rd.run("SAWTOOTH", 1.0)), 149.0, 151.0);
		}
		{ // band limiting: the energy above the fundamental's harmonics (a 9 kHz saw: its first alias lands at 96 - 18 = ... )
			G921 d; Rig rd(d); setup(d, 5, 0.5); rd.constant("FREQ IN 1", std::log2(6000.0 / 261.626) - 0.0);
			const auto s = rd.run("SAWTOOTH", 0.25);
			const double f0 = toneAmp(s, hzOf(s), 0);
			double others = 0;
			for (double f : {1500.0, 2500.0, 3333.0, 4100.0}) others += std::pow(toneAmp(s, f, 0), 2);
			check("a 6 kHz saw: little at unrelated frequencies, dB re f0", 10 * std::log10(others / (f0 * f0)), -120, -35);
		}
	}

	std::printf("-- 904A / 904B\n");
	{
		auto lp = [](int range, double cv = 0, double reg = 0, bool hp = false) {
			auto f = std::make_unique<G904>(hp);
			f->controls[G904::cRange].value = range;
			f->controls[G904::cRegen].value = reg;
			(void)cv;
			return f;
		};
		for (int r = 0; r < 3; ++r) {
			auto f = lp(r);
			const double ref = G904::kRefHz[r];
			char name[96];
			std::snprintf(name, sizeof name, "range %d: gain at the -3 dB point (%g Hz)", r + 1, ref);
			check(name, gainAt(*f, "SIGNAL IN", "LOW PASS OUT", ref, 0.5), 0.68, 0.74);
		}
		auto f = lp(1);
		check("flat in the pass band: 20 Hz", gainAt(*f, "SIGNAL IN", "LOW PASS OUT", 30.0, 0.5), 0.98, 1.02);
		f = lp(1);
		check("24 dB per octave: 2400 Hz (8 x the -3 dB point), dB", 20 * std::log10(gainAt(*f, "SIGNAL IN", "LOW PASS OUT", 2400.0, 0.5)), -48, -41);
		{ // one octave per volt: the -3 dB point moves with CONTROL IN 1
			auto g = lp(1);
			Rig r(*g);
			r.constant("CONTROL IN 1", 1.0);
			r.drive("SIGNAL IN", [](long i) { return 0.5 * std::sin(2 * M_PI * 600.0 * double(i) / kFs); });
			const auto y = r.run("LOW PASS OUT", 0.5);
			check("+1 V: the -3 dB point is at 600 Hz", toneAmp(y, 600.0, y.size() / 2) / 0.5, 0.68, 0.74);
			auto g2 = lp(1); g2->controls[G904::cFixed].value = 0.5 - 1.0 / 12.0;
			Rig r2(*g2);
			r2.drive("SIGNAL IN", [](long i) { return 0.5 * std::sin(2 * M_PI * 150.0 * double(i) / kFs); });
			const auto y2 = r2.run("LOW PASS OUT", 0.5);
			check("FIXED CONTROL VOLTAGE at -1: 150 Hz", toneAmp(y2, 150.0, y2.size() / 2) / 0.5, 0.68, 0.74);
		}
		{ // regeneration: rings by itself from 8, at the pole frequency (the -3 dB point / 0.435)
			auto g = lp(1, 0, 9.0 / 10.0);
			g->controls[G904::cRegen].value = 0.9;
			Rig r(*g);
			r.drive("SIGNAL IN", [](long i) { return i < 200 ? 0.5 : 0.0; }); // a click
			const auto y = r.run("LOW PASS OUT", 1.5);
			std::vector<double> tail(y.begin() + long(kFs), y.end());
			check("regeneration 9: it rings with no input, V peak", maxOf(tail), 0.5, 5.5);
			check("at the pole frequency (300 / 0.435), Hz", hzOf(tail), 640, 740);
			auto q = lp(1, 0, 0.5);
			q->controls[G904::cRegen].value = 0.5;
			Rig rq(*q);
			rq.drive("SIGNAL IN", [](long i) { return i < 200 ? 0.5 : 0.0; });
			const auto z = rq.run("LOW PASS OUT", 1.5);
			std::vector<double> ztail(z.begin() + long(kFs), z.end());
			check("regeneration 5: it dies away, V", maxOf(ztail), -1e-3, 1e-3);
		}
		for (double reg : {0.6, 0.7}) {
			auto g = lp(1, 0, reg);
			g->controls[G904::cRegen].value = reg;
			const double k = 4.0 * reg * 10 / 7.5, want = 0.25 / (1 - k / 4);   // at the pole frequency a ladder gives 1/4, turned 180 degrees
			char name[96];
			std::snprintf(name, sizeof name, "regeneration %g: the peak at the pole frequency, gain (theory %.2f)", reg * 10, want);
			check(name, gainAt(*g, "SIGNAL IN", "LOW PASS OUT", 300.0 / 0.435, 0.05), want * 0.75, want * 1.1);
		}
		{ // the high-pass: two ranges, 0 V at 256 Hz (LOW) and 1 1/2 octaves above (HIGH)
			auto h = lp(0, 0, 0, true);
			check("904B LOW: 30 Hz is rejected", gainAt(*h, "SIGNAL IN", "HIGH PASS OUT", 30.0, 0.5), 0.0, 0.01);
			h = lp(0, 0, 0, true);
			check("904B LOW: 6 kHz passes", gainAt(*h, "SIGNAL IN", "HIGH PASS OUT", 6000.0, 0.5), 0.95, 1.05);
			h = lp(0, 0, 0, true);
			check("904B LOW: 256 Hz is the -3 dB point", gainAt(*h, "SIGNAL IN", "HIGH PASS OUT", 256.0, 0.5), 0.66, 0.76);
			h = lp(1, 0, 0, true);
			check("904B HIGH: 724 Hz is the -3 dB point", gainAt(*h, "SIGNAL IN", "HIGH PASS OUT", 724.0, 0.5), 0.66, 0.76);
		}
	}

	std::printf("-- 902\n");
	{
		auto vca = [](double fixed, bool exp, double cv) {
			G902 a;
			a.controls[G902::cFixed].value = fixed;
			a.controls[G902::cResponse].value = exp ? 1 : 0;
			Rig r(a);
			r.constant("SIGNAL IN 1", 1.0);
			if (cv != 0) r.constant("CONTROL IN 1", cv);
			const auto y = r.run("OUTPUT", 0.1);
			return y.back();
		};
		check("linear, 6 V: gain 2 (the alignment: +5 .. +7 dB)", 20 * std::log10(vca(1.0, false, 0)), 5.0, 7.0);
		check("linear, 3 V: gain 1", vca(0.5, false, 0), 0.99, 1.01);
		check("linear, CONTROL IN 1 at 3 V: the same", vca(0, false, 3.0), 0.99, 1.01);
		check("linear, 7.5 V (the sum's top): about 3", vca(1.0, false, 1.5), 2.4, 3.1);
		check("exponential, 6 V: gain 2 too", vca(1.0, true, 0), 1.99, 2.01);
		check("exponential, 5 V: 12 dB down from that", 20 * std::log10(vca(5.0 / 6.0, true, 0) / 2.0), -12.2, -11.8);
		check("exponential, 4 V: 24 dB down", 20 * std::log10(vca(4.0 / 6.0, true, 0) / 2.0), -24.2, -23.8);
		check("exponential, 0 V: at least 60 dB down", vca(0, true, 0), 0.0, 1e-3);
		check("-6 V on an input cuts it off", vca(1.0, false, -6.0), 0.0, 1e-6);
		G902 two;
		Rig r2(two);
		r2.constant("SIGNAL IN 1", 1.0); r2.constant("SIGNAL IN 2", 0.25); r2.constant("CONTROL IN 3", 3.0);
		two.controls[G902::cResponse].value = 0;
		check("differential: SIGNAL IN 2 is subtracted", r2.run("OUTPUT", 0.1).back(), 0.74, 0.76);
		check("and OUTPUT INV is the inverse", two.jacks[G902::kOutInv].out, -0.76, -0.74);
	}

	std::printf("-- 911\n");
	{
		auto gate = [](long i) { return i < long(1.0 * kFs) ? 13.6 : -0.96; };
		G911 e;
		e.controls[G911::cAttack].value = 0.5;   // 0.14 s
		e.controls[G911::cDecay].value = 0.5;
		e.controls[G911::cSustain].value = 0.5;
		e.controls[G911::cRelease].value = 0.5;
		Rig r(e);
		r.drive("TRIGGER IN", gate);
		const auto y = r.run("OUTPUT", 2.5);
		auto at = [&](double t) { return y[size_t(t * kFs)]; };
		check("idle: 0 V", at(-0.0), 0, 0.01);
		check("attack: not yet at the top after half T1", at(0.07), 1.0, 5.4);
		check("attack: at the top after T1 (Emax, +5.5 V)", maxOf(y), 5.49, 5.5);
		check("the decay reaches E SUS (half of Emax: 2.75 V)", at(0.95), 2.65, 2.9);
		check("released: after T3 it is at about 5 % of where it was (2.75 V)", at(1.0 + G911::seconds(0.5)), 0.07, 0.37);
		check("and gone", at(2.4), 0, 0.01);
		check("T1 range: 2 ms .. 10 s", G911::seconds(0) * 1000 + G911::seconds(1) / 10, 3.0, 3.1);
		G911 f; Rig rf(f);
		f.controls[G911::cAttack].value = 0.0;
		rf.drive("TRIGGER IN", [](long i) { return i < 2000 ? 13.6 : 0.0; });
		const auto z = rf.run("OUTPUT", 0.05);
		check("T1 at its minimum: the peak within 5 ms", maxOf(std::vector<double>(z.begin(), z.begin() + 480)), 5.4, 5.5);
	}

	std::printf("-- CP3A\n");
	{
		GCp3a m;
		for (int i = 0; i < 4; ++i) m.controls[size_t(i)].value = 1.0;
		Rig r(m);
		r.constant("INPUT 1", 3.0); r.constant("INPUT 2", -1.0);
		auto y = r.run("OUTPUT +", 0.2);
		check("two inputs at full: their sum, times 2 (the most it gives)", y.back(), 3.99, 4.01);
		check("(-) output is the inverse", m.jacks[GCp3a::kOutInv].out, -4.01, -3.99);
		m.controls[GCp3a::cMaster].value = 0.5;
		y = r.run("OUTPUT +", 0.3);
		check("master at half: audio taper", y.back() / 4.0, 0.1, 0.25);
	}

	std::printf("-- 903A\n");
	{
		G903 n;
		n.seed(7);
		Rig r(n);
		r.step();
		std::vector<double> w, p;
		for (long i = 0; i < 16384; ++i) { r.step(); w.push_back(n.jacks[G903::kWhite].out); p.push_back(n.jacks[G903::kPink].out); }
		check("white: rms 1.8 V", rms(w), 1.7, 1.9);
		check("pink: about the same level", rms(p), 1.6, 2.0);
		const double wl = band(w, 200, 400), wh = band(w, 3200, 6400), pl = band(p, 200, 400), ph = band(p, 3200, 6400);
		check("white: flat (200-400 vs 3.2-6.4 kHz density)", wl / wh, 0.5, 2.0);
		check("pink: more at the bottom", pl / ph, 3.0, 400.0);
		G903 n2; n2.seed(8); Rig r2(n2); r2.step();
		const double other = n2.jacks[G903::kWhite].out;
		(void)other;
		check("two sources are not the same noise", std::fabs(w[100] - [&] { for (int i = 0; i < 101; ++i) r2.step(); return n2.jacks[G903::kWhite].out; }()), 1e-6, 100);
	}

	std::printf("-- 907\n");
	{
		auto bank = [](int on) { // only control `on` (0 = the low-pass, 1..8 the bands, 9 the high-pass) at full
			auto b = std::make_unique<G907>();
			for (size_t i = 0; i < 10; ++i) b->controls[i].value = int(i) == on ? 1.0 : 0.0;
			return b;
		};
		auto b = bank(5);
		check("1000 Hz band: 1 kHz, gain 1.35 (as measured)", gainAt(*b, "SIGNAL IN", "SIGNAL OUT", 1000.0), 1.3, 1.4);
		b = bank(5);
		check("1000 Hz band: 250 Hz is far down", gainAt(*b, "SIGNAL IN", "SIGNAL OUT", 250.0) / 1.35, 0.0, 0.1);
		b = bank(5);
		check("1000 Hz band: 1.4 kHz is down by half or more", gainAt(*b, "SIGNAL IN", "SIGNAL OUT", 1400.0) / 1.35, 0.0, 0.55);
		b = bank(0);
		const double l175 = gainAt(*b, "SIGNAL IN", "SIGNAL OUT", 175.0);
		b = bank(0);
		const double l36 = gainAt(*b, "SIGNAL IN", "SIGNAL OUT", 36.0);
		b = bank(0);
		const double l800 = gainAt(*b, "SIGNAL IN", "SIGNAL OUT", 800.0);
		check("low-pass section: most near 175 Hz (measured)", l175 / std::max(l36, l800), 1.2, 100);
		check("and about 3 dB down at 36 Hz", 20 * std::log10(l36 / l175), -5.5, -2.0);
		b = bank(9);
		check("high-pass section: 10 kHz passes", gainAt(*b, "SIGNAL IN", "SIGNAL OUT", 10000.0) / 1.35, 0.9, 1.4);
		b = bank(9);
		check("high-pass section: 200 Hz does not", gainAt(*b, "SIGNAL IN", "SIGNAL OUT", 200.0), 0.0, 0.02);
	}

	std::printf("-- 995\n");
	{
		G995 a;
		Rig r(a);
		r.constant("INPUT 2", 4.0);
		a.controls[1].value = 0.25;
		check("attenuator 2 at a quarter", r.run("OUTPUT 2", 0.01).back(), 0.99, 1.01);
	}

	std::printf("-- 911A\n");
	{
		check("delay law: 2 ms at 0", G911A::seconds(0) * 1000, 1.99, 2.01);
		check("1 s at the middle (as a calibrated one)", G911A::seconds(0.5), 0.99, 1.01);
		check("10 s at the top", G911A::seconds(1), 9.99, 10.01);
		auto first = [](const std::vector<double> &y) { for (size_t i = 0; i < y.size(); ++i) if (y[i] > 2) return double(i) / kFs; return -1.0; };
		auto gate = [](long i) { return i < long(0.5 * kFs) ? 13.6 : 0.0; };
		G911A d; d.controls[G911A::cDelay1].value = 0.2; d.controls[G911A::cDelay2].value = 0.3;
		const double t1 = G911A::seconds(0.2), t2 = G911A::seconds(0.3);
		{
			Rig r(d); r.drive("TRIG IN 1", gate);
			check("OFF: TRIG OUT 1 after DELAY 1, s", first(r.run("TRIG OUT 1", 0.6)), t1 - 0.001, t1 + 0.001);
			check("and TRIG OUT 2 stays low with nothing in TRIG IN 2", maxOf(r.run("TRIG OUT 2", 0.1)), 0, 0);
		}
		{
			G911A p = d; p.controls[G911A::cCoupling].value = G911A::kParallel;
			Rig r(p); r.drive("TRIG IN 1", gate);
			check("PARALLEL: TRIG OUT 2 after DELAY 2 from TRIG IN 1", first(r.run("TRIG OUT 2", 0.6)), t2 - 0.001, t2 + 0.001);
		}
		{
			G911A q = d; q.controls[G911A::cCoupling].value = G911A::kSeries;
			Rig r(q); r.drive("TRIG IN 1", gate);
			const auto y = r.run("TRIG OUT 2", 0.6);
			check("SERIES: the two delays add", first(y), t1 + t2 - 0.002, t1 + t2 + 0.002);
			check("the output ends with the input", y[size_t(0.55 * kFs)], 0, 0);
		}
		{
			G911A s = d; s.controls[G911A::cDelay1].value = 0.8;
			Rig r(s); r.drive("TRIG IN 1", [](long i) { return i < long(0.1 * kFs) ? 13.6 : 0.0; });
			check("a trigger shorter than its delay gives nothing", maxOf(r.run("TRIG OUT 1", 1.0)), 0, 0);
		}
	}

	std::printf("-- 912\n");
	{
		struct Row { double pp, want; };
		for (Row w : {Row{0.031, 2.4}, Row{0.127, 3.5}, Row{0.5, 4.5}, Row{1.0, 5.0}, Row{2.0, 5.5}, Row{4.0, 6.0}}) {
			G912 f; f.controls[G912::cResponse].value = 2;
			Rig r(f); r.drive("SIGNAL IN", [=](long i) { return w.pp / 2 * std::sin(2 * M_PI * 250.0 * double(i) / kFs); });
			const auto y = r.run("ENVELOPE OUT", 1.0);
			char name[96];
			std::snprintf(name, sizeof name, "%g V pk-pk at 250 Hz: the manual's %.1f V", w.pp, w.want);
			check(name, y.back(), w.want - 0.25, w.want + 0.25);
		}
		G912 f; f.controls[G912::cResponse].value = 0; f.controls[G912::cThreshold].value = 4.0 / 6.0;
		Rig r(f); r.drive("SIGNAL IN", [](long i) { return i < long(0.5 * kFs) ? 2.0 * std::sin(2 * M_PI * 250.0 * double(i) / kFs) : 0.0; });
		const auto t = r.run("TRIGGER OUT", 1.0);
		check("a loud note over the 4 V threshold: a trigger", t[size_t(0.4 * kFs)], 4.9, 5.1);
		check("silence: none", t[size_t(0.9 * kFs)], 0, 0);
		G912 g; g.controls[G912::cThreshold].value = 0.5;
		Rig rg(g); rg.constant("CONTROL IN", 3.2);
		check("CONTROL IN replaces the follower (3.2 V over a 3 V threshold)", rg.run("TRIGGER OUT", 0.01).back(), 4.9, 5.1);
	}

	std::printf("-- 960\n");
	{
		G960 q;
		for (int s = 0; s < 8; ++s) q.controls[size_t(s)].value = s / 7.0;              // row A: a rising staircase
		q.controls[G960::cRangeA].value = 2;                                              // X4: 8 V of travel
		q.controls[G960::cClockRange].value = 2;                                          // 4 Hz at the vernier's middle
		q.controls[G960::cRun].value = 1;
		Rig r(q);
		std::vector<double> a, clk;
		std::vector<int> st;
		for (long i = 0; i < long(2.2 * kFs); ++i) { r.step(); a.push_back(q.jacks[G960::kAOut].out); clk.push_back(q.jacks[G960::kClockOut].out); st.push_back(q.stage()); }
		int steps = 0;
		for (size_t i = 1; i < st.size(); ++i) steps += st[i] != st[i - 1];
		check("running at 4 Hz: steps in 2.2 s", steps, 8, 9);
		check("row A at X4 spans 8 V", maxOf(a) - minOf(a), 7.99, 8.01);
		double high = 0;
		for (size_t i = 0; i < size_t(kFs); ++i) high += clk[i] > 2;
		check("the clock is high 90 % of the time", high / kFs, 0.88, 0.92);
		q.controls[G960::cRun].value = 0;
		r.step();
		const int at = q.stage();
		r.run("A OUT", 0.5);
		check("RUN off: it stops", q.stage(), at, at);
		r.drive("SHIFT IN", [](long i) { return (i / 4800) % 2 ? 5.0 : 0.0; });
		r.run("A OUT", 0.11);
		check("SHIFT IN steps it once a pulse", (q.stage() - at + 8) % 8, 1, 2);
		G960 j; Rig rj(j); rj.drive("STEP IN 6", [](long i) { return i > 100 ? 5.0 : 0.0; });
		rj.run("A OUT", 0.01);
		check("STEP IN 6 jumps to stage 6", j.stage(), 5, 5);
		check("its STEP OUT is high for a moment", j.jacks[size_t(G960::kStepOut1 + 5)].out, 4.9, 5.1);
		check("and its lamp lit", double(j.lamps()), 32, 32);
		G960 t; for (int s = 0; s < 8; ++s) t.controls[size_t(16 + s)].value = s % 2 ? 1.0 : 0.0;
		t.controls[G960::cTiming].value = 1; t.controls[G960::cRun].value = 1; t.controls[G960::cClockRange].value = 1;
		Rig rt(t);
		std::vector<int> ts;
		for (long i = 0; i < long(4 * kFs); ++i) { rt.step(); ts.push_back(t.stage()); }
		long len[2] = {0, 0};
		for (int s : ts) ++len[s % 2];
		check("TIMING: row C's 2 V makes its steps 4 x shorter", double(len[0]) / double(len[1]), 3.0, 5.5);
	}

	std::printf("-- 961\n");
	{
		G961 v; v.controls[G961::cTime1].value = 0.5; // 400 ms
		Rig r(v);
		r.drive("IN 1B", [](long i) { return i < 500 ? 5.0 : 0.0; });
		r.drive("AUDIO IN", [](long i) { return i < long(0.3 * kFs) ? 1.0 * std::sin(2 * M_PI * 220 * double(i) / kFs) : 0.0; });
		std::vector<double> o, tr;
		for (long i = 0; i < long(0.6 * kFs); ++i) { r.step(); o.push_back(v.jacks[G961::kOut1].out); tr.push_back(v.jacks[G961::kTrigA].out); }
		double on = 0; for (double x : o) on += x > 2;
		check("a short trigger into B: OUT 1 for the switch-on time, s", on / kFs, 0.39, 0.41);
		check("audio over the threshold: TRIG OUT A while it lasts", tr[size_t(0.2 * kFs)], 4.9, 5.1);
		check("and not after", tr[size_t(0.4 * kFs)], 0, 0);
		check("switch-on time: 40 ms .. 4 s", G961::switchOn(0) * 1000 + G961::switchOn(1), 43.9, 44.1);
	}

	std::printf("-- 962\n");
	{
		G962 w;
		Rig r(w);
		r.constant("SIGNAL IN 1", 1.0); r.constant("SIGNAL IN 2", 2.0);
		r.drive("SHIFT IN", [](long i) { return (i / 960) % 2 ? 5.0 : 0.0; });
		std::vector<double> y;
		for (long i = 0; i < 960 * 8; ++i) { r.step(); y.push_back(w.jacks[G962::kOut].out); }
		check("two inputs: it alternates (min)", minOf(y), 0.99, 1.01);
		check("(max)", maxOf(y), 1.99, 2.01);
		G962 t; Rig rt(t);
		rt.constant("SIGNAL IN 1", 1.0); rt.constant("SIGNAL IN 2", 2.0); rt.constant("SIGNAL IN 3", -3.0);
		rt.drive("SHIFT IN", [](long i) { return (i / 960) % 2 ? 5.0 : 0.0; });
		std::vector<double> z;
		for (long i = 0; i < 960 * 12; ++i) { rt.step(); z.push_back(t.jacks[G962::kOut].out); }
		check("a plug in 3: three stages, and a negative input clips at -1 V", minOf(z), -1.01, -0.99);
		G962 b; Rig rb(b); rb.constant("SIGNAL IN 1", 1.0); rb.constant("SIGNAL IN 2", 2.0);
		b.controls[G962::cButton2].value = 1; rb.run("OUTPUT", 0.01);
		check("the stage 2 button selects it", b.stage(), 1, 1);
		check("TRIG OUT 2 high", b.jacks[G962::kTrigOut2].out, 4.9, 5.1);
	}

	std::printf("-- 905\n");
	{
		G905 v; v.controls[G905::cMix].value = 1.0;
		Rig r(v);
		r.drive("SIGNAL IN", [](long i) { return i < 96 ? 5.0 : 0.0; });
		const auto y = r.run("SIGNAL OUT", 3.0);
		auto level = [&](double t0, double t1) { double s = 0; for (size_t i = size_t(t0 * kFs); i < size_t(t1 * kFs); ++i) s += y[i] * y[i]; return std::sqrt(s / ((t1 - t0) * kFs)); };
		check("a click rings on: level at 0.3 s", level(0.25, 0.35), 1e-3, 5);
		check("and decays: 60 dB in about 2 s (level at 2 s vs 0.3 s, dB)", 20 * std::log10(level(1.95, 2.05) / level(0.25, 0.35)), -70, -35);
		G905 d; d.controls[G905::cMix].value = 0.0;
		Rig rd(d); rd.constant("SIGNAL IN", 1.0);
		check("dry: the input, inverted", rd.run("SIGNAL OUT", 0.01).back(), -1.001, -0.999);
		G905 pv; pv.controls[G905::cMix].value = 0.0; pv.prepare(kFs);
		Jack src; src.isOutput = true; src.channels = 3; src.out = 1.0; src.more[0] = 2.0; src.more[1] = 0.5;
		pv.jacks[G905::kIn].plugged = true; pv.jacks[G905::kIn].net = {&src};
		pv.tick(Bus());
		check("a polyphonic cable: every voice goes through (summed), not the first alone", pv.jacks[G905::kOut].out, -3.501, -3.499);
	}

	std::printf("-- 914\n");
	{
		auto bank = [](int on) {
			auto b = std::make_unique<G914>();
			for (size_t i = 0; i < 14; ++i) b->controls[i].value = int(i) == on ? 1.0 : 0.0;
			return b;
		};
		auto b = bank(7);
		check("1000 Hz band: unity at 1 kHz", gainAt(*b, "SIGNAL IN", "SIGNAL OUT", 1000.0), 0.97, 1.03);
		b = bank(7);
		check("12 dB per octave: 2 kHz is about 12 dB down or more", 20 * std::log10(gainAt(*b, "SIGNAL IN", "SIGNAL OUT", 2000.0)), -30, -10);
		b = bank(12);
		check("5600 Hz band", gainAt(*b, "SIGNAL IN", "SIGNAL OUT", 5600.0), 0.97, 1.03);
		b = bank(0);
		check("low-pass section: 50 Hz", gainAt(*b, "SIGNAL IN", "SIGNAL OUT", 50.0), 0.8, 1.2);
		b = bank(13);
		check("high-pass section: 12 kHz", gainAt(*b, "SIGNAL IN", "SIGNAL OUT", 12000.0), 0.8, 1.3);
	}

	std::printf("-- a voice in a rack\n");
	{
		Rack rack;
		rack.prepare(48000);
		auto *midi = new MidiCv();
		const int k = rack.add(std::unique_ptr<Module>(midi));
		const int osc = rack.add(makeModule("921"));
		const int filt = rack.add(makeModule("904A"));
		const int env = rack.add(makeModule("911"));
		const int vca = rack.add(makeModule("902"));
		const int out = rack.add(std::make_unique<OutputModule>());
		rack.module(osc).set("RANGE", 3);
		rack.module(filt).set("FIXED CONTROL VOLTAGE", 0.8);
		rack.module(filt).set("RANGE", 2);
		rack.module(env).set("T1 ATTACK", 0.1);
		rack.module(env).set("E SUS", 0.8);
		rack.module(vca).set("RESPONSE", 0);
		rack.connect(rack.ref(k, "CV"), rack.ref(osc, "FREQ IN 1"));
		rack.connect(rack.ref(k, "CV"), rack.ref(filt, "CONTROL IN 1"));
		rack.connect(rack.ref(k, "GATE"), rack.ref(env, "TRIGGER IN"));
		rack.connect(rack.ref(osc, "SAWTOOTH"), rack.ref(filt, "SIGNAL IN"));
		rack.connect(rack.ref(filt, "LOW PASS OUT"), rack.ref(vca, "SIGNAL IN 1"));
		rack.connect(rack.ref(env, "OUTPUT"), rack.ref(vca, "CONTROL IN 1"));
		rack.connect(rack.ref(vca, "OUTPUT"), rack.ref(out, "L"));
		auto play = [&](double secs) {
			const int n = int(secs * 48000);
			std::vector<float> l(n, 0.f), r(n, 0.f);
			rack.process(l.data(), r.data(), n);
			return std::vector<double>(l.begin() + n / 2, l.begin() + n);
		};
		check("silent before a note", rms(play(0.4)), 0, 1e-3);
		midi->noteOn(69, 100);
		const auto on = play(0.8);
		const double saw = on.size() ? hzOf(on) : 0;
		(void)saw;
		check("a note: sounds, rms", rms(on), 0.02, 4.0);
		double f = 0;
		{
			std::vector<double> x(on.begin(), on.end());
			double best = 0;
			for (double hz = 400; hz <= 480; hz += 0.5) { const double a = toneAmp(x, hz * 2, 0); (void)a; }
			// the output runs at 48 kHz here: look for the fundamental there
			auto amp = [&](double hz) { double re = 0, im = 0; for (size_t i = 0; i < x.size(); ++i) { re += x[i] * std::cos(2 * M_PI * hz * double(i) / 48000); im += x[i] * std::sin(2 * M_PI * hz * double(i) / 48000); } return std::hypot(re, im); };
			for (double hz = 420; hz <= 460; hz += 0.5) if (amp(hz) > best) { best = amp(hz); f = hz; }
		}
		check("through MIDI-CV, 1 V/oct and the saw: A4, Hz", f, 438, 442);
		midi->noteOff(69);
		play(3.0);
		check("released: silent again", rms(play(0.4)), 0, 0.01);
	}

	std::printf("-- the registry\n");
	{
		check("modules in the registry", double(allModules().size()), 17, 17);
		int unnamed = 0;
		for (const Entry &e : registry()) {
			auto m = e.make();
			if (!m || std::string(m->type()) != e.type) { std::printf("FAIL type of %s\n", e.id); ++unnamed; }
		}
		check("every entry makes a module of its own type", unnamed, 0, 0);
	}
	std::printf("%s\n", fails ? "FAILED" : "PASSED");
	return fails ? 1 : 0;
}
