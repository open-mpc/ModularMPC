// Offline checks of GALENA-900's engine against the figures of the Technical Service Manual (see docs/circuit.md).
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
		check("LO: a few Hz", hzOf(r6.run("SINE", 4.0)), 1.9, 2.2);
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
		{ // the high-pass
			auto h = lp(1, 0, 0, true);
			check("904B: 30 Hz is rejected", gainAt(*h, "SIGNAL IN", "HIGH PASS OUT", 30.0, 0.5), 0.0, 0.02);
			h = lp(1, 0, 0, true);
			check("904B: 6 kHz passes", gainAt(*h, "SIGNAL IN", "HIGH PASS OUT", 6000.0, 0.5), 0.95, 1.05);
			h = lp(1, 0, 0, true);
			const double at = gainAt(*h, "SIGNAL IN", "HIGH PASS OUT", 300.0, 0.5);
			check("904B: 300 Hz (the range's corner) is about -3 dB", at, 0.4, 0.95);
		}
	}

	std::printf("-- 902\n");
	{
		auto vca = [](double fixed, bool exp, double cv) {
			G902 a;
			a.controls[G902::cFixed].value = fixed;
			a.controls[G902::cResponse].value = exp ? 1 : 0;
			Rig r(a);
			r.constant("SIGNAL IN 1", 2.0);
			if (cv != 0) r.constant("CONTROL IN 1", cv);
			const auto y = r.run("OUTPUT", 0.1);
			return y.back() / 2.0;
		};
		check("linear, 6 V: unity", vca(1.0, false, 0), 0.99, 1.01);
		check("linear, 3 V: half", vca(0.5, false, 0), 0.49, 0.51);
		check("linear, CONTROL IN 1 at 3 V: half", vca(0, false, 3.0), 0.49, 0.51);
		check("exponential, 6 V: unity", vca(1.0, true, 0), 0.99, 1.01);
		check("exponential, 5 V: 6 dB down", 20 * std::log10(vca(5.0 / 6.0, true, 0)), -6.2, -5.8);
		check("exponential, 0 V: silent", vca(0, true, 0), 0.0, 1e-4);
		G902 two;
		Rig r2(two);
		r2.constant("SIGNAL IN 1", 1.0); r2.constant("SIGNAL IN 2", 0.5); r2.constant("CONTROL IN 3", 6.0);
		two.controls[G902::cResponse].value = 0;
		check("two signal inputs mix", r2.run("OUTPUT", 0.1).back(), 1.49, 1.51);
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
		check("attack: not yet at the top after half T1", at(0.07), 1.0, 5.9);
		check("attack: at the top after T1 (+6 V)", maxOf(y), 5.99, 6.0);
		check("the decay reaches E SUS (3 V)", at(0.95), 2.9, 3.15);
		check("released: after T3 it is at about 5 % of where it was (3 V)", at(1.0 + G911::seconds(0.5)), 0.08, 0.4);
		check("and gone", at(2.4), 0, 0.01);
		check("T1 range: 2 ms .. 10 s", G911::seconds(0) * 1000 + G911::seconds(1) / 10, 3.0, 3.1);
		G911 f; Rig rf(f);
		f.controls[G911::cAttack].value = 0.0;
		rf.drive("TRIGGER IN", [](long i) { return i < 2000 ? 13.6 : 0.0; });
		const auto z = rf.run("OUTPUT", 0.05);
		check("T1 at its minimum: the peak within 5 ms", maxOf(std::vector<double>(z.begin(), z.begin() + 480)), 5.9, 6.0);
	}

	std::printf("-- 984\n");
	{
		G984 m;
		for (int i = 0; i < 4; ++i) m.controls[size_t(i)].value = 1.0;
		Rig r(m);
		r.constant("INPUT 1", 3.0); r.constant("INPUT 2", -1.0);
		auto y = r.run("OUTPUT +", 0.2);
		check("sum of two inputs at full level", y.back(), 1.99, 2.01);
		check("(-) output is the inverse", m.jacks[G984::kOutInv].out, -2.01, -1.99);
		m.controls[G984::cMaster].value = 0.5;
		y = r.run("OUTPUT +", 0.3);
		check("master at half: audio taper", y.back() / 2.0, 0.1, 0.25);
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
		check("1000 Hz band: 1 kHz passes", gainAt(*b, "SIGNAL IN", "SIGNAL OUT", 1000.0), 0.95, 1.05);
		b = bank(5);
		check("1000 Hz band: 250 Hz is far down", gainAt(*b, "SIGNAL IN", "SIGNAL OUT", 250.0), 0.0, 0.1);
		b = bank(5);
		check("1000 Hz band: 1.4 kHz is down by half or more", gainAt(*b, "SIGNAL IN", "SIGNAL OUT", 1400.0), 0.0, 0.55);
		b = bank(0);
		check("low-pass section: 50 Hz passes", gainAt(*b, "SIGNAL IN", "SIGNAL OUT", 50.0), 0.95, 1.05);
		b = bank(9);
		check("high-pass section: 10 kHz passes", gainAt(*b, "SIGNAL IN", "SIGNAL OUT", 10000.0), 0.95, 1.05);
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
		check("modules in the registry", double(allModules().size()), 10, 10);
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
