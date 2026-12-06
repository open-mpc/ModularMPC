// Offline checks of the engine against the Service Notes' figures.
//   g++ -std=c++17 -O2 -Wall -Wextra -I src tests/engine_test.cpp -o build/engine_test && ./build/engine_test
#include <chrono>
#include <cmath>
#include <cstdio>
#include <functional>
#include <memory>
#include <string>
#include <vector>

#include "cm/m110.h"
#include "cm/m112.h"
#include "cm/m121.h"
#include "cm/m130.h"
#include "cm/m131.h"
#include "cm/m132.h"
#include "cm/m172.h"
#include "cm/m182.h"
#include "cm/m165.h"
#include "cm/m173.h"
#include "cm/m174.h"
#include "cm/m140.h"
#include "cm/m150.h"
#include "cm/rack.h"

using namespace cm;

static int fails = 0;
static void check(const char *what, double got, double lo, double hi)
{
	const bool ok = got >= lo && got <= hi;
	std::printf("%s %-52s %10.4f  (%g .. %g)\n", ok ? "PASS" : "FAIL", what, got, lo, hi);
	if (!ok)
		++fails;
}

struct Meas {
	double min = 1e9, max = -1e9, rms = 0, mean = 0, hz = 0;
};
static Meas measure(const std::vector<double> &x, double fs)
{
	Meas m;
	for (double v : x) {
		m.min = std::min(m.min, v);
		m.max = std::max(m.max, v);
		m.mean += v;
	}
	m.mean /= double(x.size());
	for (double v : x)
		m.rms += (v - m.mean) * (v - m.mean);
	m.rms = std::sqrt(m.rms / double(x.size()));
	double first = -1, last = 0;
	int n = 0;
	bool armed = false;
	for (size_t i = 1; i < x.size(); ++i) {
		if (x[i] < m.mean - 0.5 * m.rms)
			armed = true;
		if (armed && x[i - 1] < m.mean && x[i] >= m.mean) {
			armed = false;
			const double t = double(i - 1) + (m.mean - x[i - 1]) / (x[i] - x[i - 1]);
			if (first < 0)
				first = t;
			else
				++n;
			last = t;
		}
	}
	if (n)
		m.hz = n * fs / (last - first);
	return m;
}

static constexpr double kFs = 96000;

// a lone 110 with the bus at the given CV; returns jack `j` after settling
static std::vector<double> run(Module110 &m, double cv, int j, double secs, double settle = 0.2)
{
	Bus bus;
	bus.cv = cv;
	for (int i = 0; i < int(settle * kFs); ++i)
		m.tick(bus);
	std::vector<double> out;
	for (int i = 0; i < int(secs * kFs); ++i) {
		m.tick(bus);
		out.push_back(m.jacks[size_t(j)].out);
	}
	return out;
}
static std::unique_ptr<Module110> fresh()
{
	auto m = std::make_unique<Module110>();
	m->prepare(kFs);
	return m;
}

// the VCF's gain from a sine into its mixer node (small signal)
static double vcfGain(double cut, double res, double hz, double amp = 0.01)
{
	Vcf110 f;
	f.prepare(kFs);
	f.setResonance(res);
	double s = 0, c = 0;
	const int n0 = int(0.5 * kFs), n = int(0.5 * kFs);
	for (int i = 0; i < n0 + n; ++i) {
		const double ph = 2 * M_PI * hz * i / kFs, y = f.tick(amp * std::sin(ph), cut);
		if (i >= n0) {
			s += y * std::sin(ph);
			c += y * std::cos(ph);
		}
	}
	return 2 * std::hypot(s, c) / n / amp;
}
static Meas ring(double cut, double res)
{
	Vcf110 f;
	f.prepare(kFs);
	f.setResonance(res);
	std::vector<double> x;
	for (int i = 0; i < int(2.0 * kFs); ++i) {
		const double y = f.tick(i < 20 ? 0.5 : 0.0, cut);
		if (i > int(1.5 * kFs))
			x.push_back(y);
	}
	return measure(x, kFs);
}

int main()
{
	std::printf("-- VCO\n");
	{
		auto m = fresh();
		const double a4 = MidiCv::volts(69);
		check("A4 at 8', Hz", measure(run(*m, a4, Module110::kVcoOut, 1), kFs).hz, 439.5, 440.5);
		m->set("RANGE", 3);
		check("A4 at 4', Hz", measure(run(*m, a4, Module110::kVcoOut, 1), kFs).hz, 879, 881);
		m->set("RANGE", 2);
		m->set("PITCH", 1);
		check("PITCH at +, semitones", 12 * std::log2(measure(run(*m, a4, Module110::kVcoOut, 1), kFs).hz / 440), 7.5, 8.8);
		m->set("PITCH", 0.5);
		Meas w = measure(run(*m, 1, Module110::kVcoOut, 1), kFs);
		check("saw top, V", w.max, 4.5, 5.6);
		check("saw bottom, V", w.min, -5.6, -4.5);
		m->set("WAVE", 0);
		w = measure(run(*m, 1, Module110::kVcoOut, 1), kFs);
		check("triangle peak to peak, V", w.max - w.min, 9.7, 10.1);
		m->set("WAVE", 2);
		w = measure(run(*m, 1, Module110::kVcoOut, 1), kFs);
		check("pulse peak to peak, V", w.max - w.min, 9.8, 10.4);
		check("pulse duty, MANUAL at 50 %", (w.mean - Vco110::kLow) / (Vco110::kHigh - Vco110::kLow), 0.49, 0.51);
		m->set("PW", 1);
		w = measure(run(*m, 1, Module110::kVcoOut, 1), kFs);
		check("pulse duty, MANUAL at the top", (w.mean - Vco110::kLow) / (Vco110::kHigh - Vco110::kLow), 0.09, 0.11);
	}
	std::printf("-- VCF\n");
	{
		const double dc = vcfGain(1000, 0, 40);
		check("passband gain from IC7A, RES 0 (68/33)^2", dc, 3.8, 4.35);
		check("level at the cutoff, dB (four equal poles: -12)", 20 * std::log10(vcfGain(1000, 0, 1000) / dc), -12.6, -11.4);
		check("slope far above, dB / octave", 20 * std::log10(vcfGain(500, 0, 8000) / vcfGain(500, 0, 4000)), -24.5, -22.5);
		double onset = 1;
		for (double r = 0.3; r <= 1.0; r += 0.02)
			if (ring(1000, r).rms > 0.05) {
				onset = r;
				break;
			}
		check("self-oscillation from RES (Notes: 7-8)", onset * 10, 6.5, 8.5);
		const Meas o = ring(1000, 1.0);
		check("self-oscillation at CUTOFF 1 kHz, Hz", o.hz, 930, 1070);
		check("self-oscillation at RES 10, V peak", o.max, 0.8, 5);
		check("passband at RES 6 below RES 0, dB (no compensation)", 20 * std::log10(vcfGain(1000, 0.6, 40) / dc), -14, -9);
		auto m = fresh();
		m->set("CUTOFF", 1);
		m->set("VCF MOD 1", 0);
		m->set("RES", 0.9);
		m->set("VCF SIG 1", 0);
		m->set("VCA SIG 1", 1);
		m->set("INITIAL GAIN", 1);
		check("CUTOFF at the top, self-oscillating, Hz", measure(run(*m, 0, Module110::kVcaHigh, 0.5, 1), kFs).hz, 17000, 22000);
		m->set("CUTOFF", 0.5);
		m->set("VCF MOD 1", 1);
		const double f1 = measure(run(*m, 1, Module110::kVcaHigh, 0.5, 1), kFs).hz, f2 = measure(run(*m, 2, Module110::kVcaHigh, 0.5, 1), kFs).hz;
		check("keyboard tracking at MOD 10, octaves per volt", std::log2(f2 / f1), 0.93, 1.02);
	}
	std::printf("-- VCA\n");
	{
		auto m = fresh();
		m->set("VCA SIG 1", 0);
		m->set("VCA SIG 2", 1);
		auto gain = [&](double init) {
			m->set("INITIAL GAIN", init);
			// SIG IN 2 from a test jack
			static Jack src{"test", true, 0, true, {}};
			Jack &in = m->jacks[Module110::kVcaIn2];
			in.plugged = true;
			in.net = {&src};
			Bus bus;
			std::vector<double> x;
			for (int i = 0; i < int(1.5 * kFs); ++i) {
				src.out = 0.5 * std::sin(2 * M_PI * 1000 * i / kFs);
				m->tick(bus);
				if (i > int(kFs))
					x.push_back(m->jacks[Module110::kVcaHigh].out);
			}
			return measure(x, kFs).rms / (0.5 / std::sqrt(2));
		};
		check("gain, INITIAL GAIN at 10 (spec: 1)", gain(1), 0.8, 1.4);
		check("gain, INITIAL GAIN at 0", gain(0), 0, 0.002);
	}
	std::printf("-- rack\n");
	{
		Rack rack;
		rack.prepare(48000);
		auto *midi = new MidiCv();
		const int k = rack.add(std::unique_ptr<Module>(midi));
		const int v = rack.add(std::make_unique<Module110>());
		const int o = rack.add(std::make_unique<OutputModule>());
		rack.connect(rack.ref(v, "VCA OUT HIGH"), rack.ref(o, "MONO"));
		rack.connect(rack.ref(k, "GATE"), rack.ref(v, "VCA MOD IN 1"));
		rack.module(v).set("VCA MOD 1", 0.67);
		std::vector<float> l(48000), r(48000);
		auto play = [&](double secs) {
			const int n = int(secs * 48000);
			rack.process(l.data(), r.data(), n);
			return measure(std::vector<double>(l.begin() + n / 2, l.begin() + n), 48000);
		};
		check("silent before a note", play(0.5).rms, 0, 0.001);
		midi->noteOn(69, 100);
		const Meas on = play(0.5);
		check("note on: level at the output", on.rms, 0.03, 0.6);
		check("note on: pitch through the bus, Hz", on.hz, 438, 442);
		check("left equals right (MONO input)", std::fabs(r[20000] - l[20000]), 0, 1e-9);
		rack.clear();
		rack.connect(rack.ref(v, "VCA OUT HIGH"), rack.ref(o, "L"));
		rack.connect(rack.ref(k, "GATE"), rack.ref(v, "VCA MOD IN 1"));
		rack.process(l.data(), r.data(), 24000);
		check("L alone feeds both sides (R free)", std::fabs(r[20000] - l[20000]) + std::fabs(l[20000]), 1e-6, 5);
		check("and R is the same as L", std::fabs(r[20000] - l[20000]), 0, 1e-9);
		rack.clear();
		rack.connect(rack.ref(v, "VCA OUT HIGH"), rack.ref(o, "MONO"));
		rack.connect(rack.ref(k, "GATE"), rack.ref(v, "VCA MOD IN 1"));
		midi->noteOff(69);
		check("note off: silent", play(0.5).rms, 0, 0.002);
		// a cable overrides a normal: VCO MOD IN 1 from a gate at 0 V reads 0 V, not the keyboard's CV
		rack.connect(rack.ref(k, "GATE"), rack.ref(v, "VCO MOD IN 1"));
		rack.module(v).set("INITIAL GAIN", 0.6);
		check("cable breaks the keyboard normal: an idle gate (-0.96 V), Hz", play(1).hz, 33, 34.2);
		// two outputs stacked on one input share it
		rack.clear();
		rack.connect(rack.ref(v, "VCA OUT HIGH"), rack.ref(o, "MONO"));
		const int v2 = rack.add(std::make_unique<Module110>());
		rack.connect(rack.ref(k, "CV"), rack.ref(v2, "VCO MOD IN 1"));
		rack.connect(rack.ref(v2, "VCO OUT"), rack.ref(v, "VCF SIG IN 2"));
		check("a mult of CV: two inputs, one net", double(rack.cables().size()), 3, 3);
		// feedback loops run and stay finite
		rack.connect(rack.ref(v, "VCA OUT HIGH"), rack.ref(v, "VCF MOD IN 2"));
		rack.connect(rack.ref(v, "VCA OUT HIGH"), rack.ref(v, "VCO MOD IN 2"));
		rack.module(v).set("VCF MOD 2", 1);
		rack.module(v).set("VCO MOD 2", 1);
		rack.module(v).set("RES", 1);
		midi->noteOn(48, 100);
		const Meas fb = play(1);
		check("feedback patch: finite", std::isfinite(fb.rms) ? 1 : 0, 1, 1);
		check("feedback patch: within full scale", std::max(fb.max, -fb.min), 0, 1.05);
		auto &m1 = static_cast<Module110 &>(rack.module(v));
		check("filter samples unconverged", double(m1.vcf().failures), 0, 0);
	}
	std::printf("-- 140\n");
	{
		Module140 m;
		auto fresh140 = [&](double a, double d, double s, double r) {
			m.prepare(kFs);
			m.set("ENV-1 ATTACK", a);
			m.set("ENV-1 DECAY", d);
			m.set("ENV-1 SUSTAIN", s);
			m.set("ENV-1 RELEASE", r);
		};
		auto until = [&](const Bus &b, const std::function<bool(double)> &done) {
			for (int i = 1; i < int(40 * kFs); ++i) {
				m.tick(b);
				if (done(m.jacks[Module140::kEnv1A].out))
					return i / kFs;
			}
			return 99.0;
		};
		const Bus on{0, kGate, 0}, off{0, kGateLow, 0};
		fresh140(0, 0, 0, 0);
		check("attack at 0, ms (spec 1.5)", 1000 * until(on, [](double v) { return v >= 10.19; }), 1.2, 2.0);
		check("decay at 0 to 10 %, ms (spec 4)", 1000 * until(on, [](double v) { return v < 1.06; }), 2, 5);
		fresh140(1, 1, 0, 1);
		check("attack at 10, s (spec 7.5)", until(on, [](double v) { return v >= 10.19; }), 6.5, 8.0);
		check("decay at 10 to 10 %, s (spec 15)", until(on, [](double v) { return v < 1.06; }), 13, 17);
		fresh140(0, 0, 0.5, 1);
		until(on, [](double v) { return v >= 10.19; });
		for (int i = 0; i < int(0.5 * kFs); ++i)
			m.tick(on);
		check("sustain at 5, V", m.jacks[Module140::kEnv1A].out, 4.9, 5.4);
		check("inverted output", m.jacks[Module140::kEnv1Inv].out + m.jacks[Module140::kEnv1A].out, -1e-9, 1e-9);
		check("release at 10 to 10 %, s (spec 15)", until(off, [](double v) { return v < 0.51; }), 13, 17);

		auto lfo = [&](int range, double freq, double secs) {
			m.prepare(kFs);
			m.set("FREQ RANGE", range);
			m.set("FREQ", freq);
			std::vector<double> x;
			for (int i = 0; i < int(secs * kFs); ++i) {
				m.tick(off);
				x.push_back(m.jacks[Module140::kLfo1].out);
			}
			return measure(x, kFs);
		};
		check("LFO top (H, 10), Hz (spec 30)", lfo(2, 1, 2).hz, 29.5, 30.5);
		lfo(0, 0, 0.01);
		check("LFO bottom (L, 0), Hz (spec 0.05)", m.lfoHz(), 0.035, 0.055);
		const Meas t = lfo(2, 0.8, 2);
		check("LFO triangle peak to peak, V", t.max - t.min, 9.9, 10.1);
		m.set("WAVEFORM", Module140::kSine);
		const Meas s = lfo(1, 0.5, 4);
		check("LFO sine peak to peak, V", s.max - s.min, 9.3, 10.1);
		check("LFO sine rms / peak (sine 0.707, triangle 0.577)", s.rms / (0.5 * (s.max - s.min)), 0.65, 0.74);
		m.set("WAVEFORM", Module140::kSquare);
		const Meas q = lfo(1, 0.5, 4);
		check("LFO square 0 .. 10 V", q.max - q.min + std::fabs(q.min), 9.99, 10.01);
	}
	std::printf("-- MIDI-CV (as the 180)\n");
	{
		MidiCv k;
		k.prepare(kFs);
		k.noteOn(60, 100);
		double trigMax = 0;
		int trigLen = 0;
		for (int i = 0; i < int(0.01 * kFs); ++i) {
			k.tick(Bus());
			trigMax = std::max(trigMax, k.jacks[MidiCv::kTrig].out);
			trigLen += k.jacks[MidiCv::kTrig].out > 1;
		}
		check("TRIG level, V (180: +15)", trigMax, 15, 15);
		check("TRIG length, ms (180: 2)", trigLen * 1000 / kFs, 1.9, 2.1);
		check("GATE high, V (180: +13.6)", k.jacks[MidiCv::kGate].out, 13.6, 13.6);
		check("CV for MIDI 60, V (1 V = 130.8 Hz at 8', as the 180's adjustment)", k.jacks[MidiCv::kCv].out, 1.999, 2.001);
		k.noteOff(60);
		k.tick(Bus());
		check("GATE low, V (180: -0.96)", k.jacks[MidiCv::kGate].out, -0.96, -0.96);
	}
	std::printf("-- CV EXP and STRIP (the bottom row)\n");
	{
		Rack rack;
		rack.prepare(48000);
		auto *midi = new MidiCv();
		rack.add(std::unique_ptr<Module>(midi));
		const int x = rack.add(std::make_unique<MidiExp>());
		const int v = rack.add(std::make_unique<Module110>());
		const int o = rack.add(std::make_unique<StripModule>());
		std::vector<float> l(4800), r(4800);
		auto play = [&]() { rack.process(l.data(), r.data(), int(l.size())); };
		play();
		midi->noteOn(60, 100);
		midi->noteOn(72, 100);
		play();
		check("expander in POLY: voice 2 holds the second note, V", rack.module(x).jacks[MidiExp::kCv2].out, 2.999, 3.001);
		check("voice 1 keeps the first, V", midi->jacks[MidiCv::kCv].out, 1.999, 2.001);
		rack.module(x).set("MODE", 0);
		play();
		midi->allOff();
		midi->noteOn(48, 100);
		play();
		check("expander in MONO: voice 3 follows, V", rack.module(x).jacks[MidiExp::kCv3].out, 0.999, 1.001);
		check("strip CV OUT carries the bus, V", rack.module(o).jacks[StripModule::kCvOut].out, 0.999, 1.001);
		rack.connect(rack.ref(v, "VCA OUT HIGH"), rack.ref(o, "MONO"));
		rack.module(v).set("INITIAL GAIN", 0.6);
		play();
		play();
		check("strip output sounds", measure(std::vector<double>(l.begin(), l.end()), 48000).rms, 0.01, 0.8);
		rack.connect(rack.ref(x, "GATE 2"), rack.ref(o, "CV IN")); // a steady voltage into the bus's CV line
		midi->allOff();
		play();
		check("CV IN takes the bus over: CV OUT follows the cable, V", rack.module(o).jacks[StripModule::kCvOut].out, -0.97, -0.95);
	}
	std::printf("-- the voice: MIDI-CV, 140, 110, OUTPUT, one cable for filter and amplifier\n");
	{
		Rack rack;
		rack.prepare(48000);
		auto *midi = new MidiCv();
		rack.add(std::unique_ptr<Module>(midi));
		const int e = rack.add(std::make_unique<Module140>());
		const int v = rack.add(std::make_unique<Module110>());
		const int o = rack.add(std::make_unique<OutputModule>());
		rack.connect(rack.ref(v, "VCA OUT HIGH"), rack.ref(o, "MONO"));
		rack.connect(rack.ref(e, "ENV-1 OUT 1"), rack.ref(v, "VCF MOD IN 2"));
		rack.module(v).set("VCA MOD 1", 0.9);
		rack.module(v).set("VCF MOD 2", 0.4);
		rack.module(v).set("CUTOFF", 0.45);
		std::vector<float> l(48000), r(48000);
		auto play = [&](double secs) {
			const int n = int(secs * 48000);
			rack.process(l.data(), r.data(), n);
			return measure(std::vector<double>(l.begin(), l.begin() + n), 48000);
		};
		check("silent before a note", play(0.5).rms, 0, 0.001);
		midi->noteOn(57, 100);
		check("one cable (VCF MOD IN 2) opens the VCA too", play(0.5).rms, 0.03, 0.6);
		midi->noteOff(57);
		play(1.0);
		check("released", play(0.5).rms, 0, 0.003);
	}
	// a test source wired straight into a module's jack
	static Jack srcA{"a", true, 0, true, {}}, srcB{"b", true, 0, true, {}};
	auto wire = [](Module &m, int j, Jack &src) {
		m.jacks[size_t(j)].plugged = true;
		m.jacks[size_t(j)].net = {&src};
	};
	std::printf("-- 112\n");
	{
		Module112 m;
		auto go = [&](int sync, double masterHz, int range) {
			m.prepare(kFs);
			wire(m, Module112::jackB(Module112::kSyncIn), srcA);
			m.set("B SYNC", sync);
			m.set("B RANGE", range);
			std::vector<double> x;
			double p = 0;
			for (int i = 0; i < int(1.2 * kFs); ++i) {
				p += masterHz / kFs;
				p -= std::floor(p);
				srcA.out = p < 0.5 ? 9.4 : -0.6;
				m.tick(Bus{1, 0, 0});
				if (i > int(0.2 * kFs))
					x.push_back(m.jacks[size_t(Module112::jackB(Module112::kOut1))].out);
			}
			return x;
		};
		m.prepare(kFs);
		std::vector<double> x;
		for (int i = 0; i < int(kFs); ++i) {
			m.tick(Bus{1, 0, 0});
			x.push_back(m.jacks[Module112::kOut1].out);
		}
		check("A at 8', 1 V, Hz", measure(x, kFs).hz, 130.4, 131.2);
		// slave at 4' (261.6 Hz) against a 200 Hz master: the period must be the master's
		auto period = [&](const std::vector<double> &y, double hz) {
			const int n = int(std::lround(kFs / hz));
			double e = 0, p = 0;
			for (size_t i = 0; i + size_t(n) < y.size(); ++i) {
				e += (y[i + size_t(n)] - y[i]) * (y[i + size_t(n)] - y[i]);
				p += y[i] * y[i];
			}
			return std::sqrt(e / p);
		};
		check("STRONG sync: repeats at the master's 200 Hz", period(go(1, 200, 3), 200), 0, 0.05);
		check("WEAK sync, same pitches: not locked to every pulse", period(go(0, 200, 3), 200), 0.3, 3);
		// near a harmonic the weak sync still pulls: master 270 Hz, slave 261.6 Hz
		check("WEAK sync pulls a close pitch up to the master", measure(go(0, 270, 3), kFs).hz, 269, 271);
	}
	std::printf("-- 121\n");
	{
		auto gain = [&](int hpf, double hz) {
			Module121 m;
			m.prepare(kFs);
			wire(m, Module121::kSig1, srcA);
			m.set("A SIG 1", 1);
			m.set("A CUTOFF", 1);
			m.set("A MOD 1", 0);
			m.set("A HPF", hpf);
			std::vector<double> x;
			for (int i = 0; i < int(0.6 * kFs); ++i) {
				srcA.out = 0.1 * std::sin(2 * M_PI * hz * i / kFs);
				m.tick(Bus());
				if (i > int(0.3 * kFs))
					x.push_back(m.jacks[Module121::kOut1].out);
			}
			return measure(x, kFs).rms;
		};
		check("HPF 1 at 1 kHz, dB (-3)", 20 * std::log10(gain(1, 1010) / gain(0, 1010)), -3.6, -2.4);
		check("HPF 2 at 2.16 kHz, dB", 20 * std::log10(gain(2, 2160) / gain(0, 2160)), -3.6, -2.4);
		check("HPF 3 at 4.74 kHz, dB", 20 * std::log10(gain(3, 4740) / gain(0, 4740)), -3.6, -2.4);
	}
	std::printf("-- 130\n");
	{
		auto gain = [&](int curve, double volts) {
			Module130 m;
			m.prepare(kFs);
			wire(m, Module130::kSig1, srcA);
			wire(m, Module130::kMod1, srcB);
			m.set("A SIG 1", 1);
			m.set("A MOD 1", 1);
			m.set("A CURVE", curve);
			std::vector<double> x;
			for (int i = 0; i < int(1.5 * kFs); ++i) {
				srcA.out = 0.5 * std::sin(2 * M_PI * 1000 * i / kFs);
				srcB.out = volts;
				m.tick(Bus());
				if (i > int(kFs))
					x.push_back(m.jacks[Module130::kHigh].out);
			}
			return 20 * std::log10(measure(x, kFs).rms / (0.5 / std::sqrt(2)) + 1e-12);
		};
		check("linear, half the CV: -6 dB", gain(0, 5) - gain(0, 10), -6.4, -5.7);
		check("exponential at 10 V equals linear at 10 V, dB", gain(1, 10) - gain(0, 10), -0.3, 0.3);
		check("exponential, dB per volt (spec 10)", (gain(1, 9) - gain(1, 5)) / 4, 9, 11);
	}
	std::printf("-- 150\n");
	{
		Module150 m;
		auto go = [&](int jackOut, double secs, const std::function<void(double)> &drive) {
			std::vector<double> x;
			for (int i = 0; i < int(secs * kFs); ++i) {
				drive(i / kFs);
				m.tick(Bus());
				if (i > int(0.2 * kFs))
					x.push_back(m.jacks[size_t(jackOut)].out);
			}
			return x;
		};
		auto none = [](double) {};
		m.prepare(kFs);
		const Meas w = measure(go(Module150::kWhite1, 3, none), kFs);
		check("white noise rms, V", w.rms, 2.5, 3.5);
		check("white noise peak to peak, V (adjustment 18)", w.max - w.min, 15, 24.5);
		check("pink below white, dB", 20 * std::log10(measure(go(Module150::kPink1, 3, none), kFs).rms / w.rms), -14, -2);
		auto level = [&](const std::vector<double> &x, double hz) {
			double a = 0, b = 0;
			for (size_t i = 0; i < x.size(); ++i) {
				a += x[i] * std::cos(2 * M_PI * hz * double(i) / kFs);
				b += x[i] * std::sin(2 * M_PI * hz * double(i) / kFs);
			}
			return 2 * std::hypot(a, b) / double(x.size());
		};
		m.prepare(kFs);
		wire(m, Module150::kRingX, srcA);
		wire(m, Module150::kRingY, srcB);
		const auto ring = go(Module150::kRingOut, 1.2, [&](double t) {
			srcA.out = 5 * std::sin(2 * M_PI * 1000 * t);
			srcB.out = 5 * std::sin(2 * M_PI * 300 * t);
		});
		check("ring mod: sum frequency, V (circuit: about 4)", level(ring, 1300), 3.3, 4.5);
		check("ring mod: difference frequency, V", level(ring, 700), 3.3, 4.5);
		check("ring mod: carrier leak, V", level(ring, 1000) + level(ring, 300), 0, 0.02);
		auto clockHz = [&](double rate) {
			m.prepare(kFs);
			m.set("CLOCK RATE", rate);
			int edges = 0;
			double last = 0, first = -1, end = 0;
			for (int i = 0; i < int(30 * kFs); ++i) {
				m.tick(Bus());
				const double v = m.jacks[Module150::kClockOut].out;
				if (v > 5 && last <= 5) {
					if (first < 0)
						first = i;
					else
						++edges;
					end = i;
				}
				last = v;
			}
			return edges * kFs / (end - first);
		};
		for (int j : {Module150::kRingX, Module150::kRingY})
			m.jacks[size_t(j)].plugged = false;
		check("clock at 0, Hz (spec 0.2)", clockHz(0), 0.18, 0.32);
		check("clock at 10, Hz (spec 25)", clockHz(1), 22, 42);
		m.prepare(kFs);
		wire(m, Module150::kShIn, srcA);
		wire(m, Module150::kClockIn, srcB);
		m.set("S&H SOURCE", Module150::kExt);
		m.set("LAG TIME", 0);
		const auto sh = go(Module150::kShOut, 1.0, [&](double t) {
			srcA.out = 8 * t;
			srcB.out = t >= 0.5 && t < 0.501 ? 10 : 0;
		});
		check("S&H holds the value at the clock's edge, V", sh.back(), 3.95, 4.05);
	}
	std::printf("-- 131\n");
	{
		Module131 m;
		auto rms = [&](double pan, int jack, int osc = 0) {
			m.prepare(kFs);
			if (!osc)
				wire(m, Module131::kIn1, srcA);
			else
				m.jacks[Module131::kIn1].plugged = false;
			m.set("VOLUME 1", 1);
			m.set("PANPOT 1", pan);
			m.set("MASTER VOLUME", 1);
			m.set("STANDARD OSC", osc);
			m.set("MIXING LEVEL", osc ? 1 : 0);
			std::vector<double> x;
			for (int i = 0; i < int(1.0 * kFs); ++i) {
				srcA.out = 5 * std::sin(2 * M_PI * 1000 * i / kFs);
				m.tick(Bus());
				if (i > int(0.5 * kFs))
					x.push_back(m.jacks[size_t(jack)].out);
			}
			return measure(x, kFs);
		};
		const double c = rms(0.5, Module131::kLeft).rms;
		check("10 Vpp in, centre: line out, V rms (spec 0.775)", c, 0.6, 1.1);
		check("pan centre: left equals right", rms(0.5, Module131::kRight).rms / c, 0.99, 1.01);
		check("pan centre against full left, dB (circuit: about -1.6)", 20 * std::log10(c / rms(0, Module131::kLeft).rms), -2.5, -0.8);
		check("pan full left: right silent", rms(0, Module131::kRight).rms, 0, 0.001);
		check("mono = 0.56 (L + R)", rms(0.5, Module131::kMono).rms / c, 1.10, 1.14);
		const Meas o = rms(0.5, Module131::kLeft, Module131::kOsc440);
		check("standard oscillator 440, Hz", o.hz, 438, 441);
	}
	std::printf("-- 132\n");
	{
		Module132 m;
		m.prepare(kFs);
		wire(m, Module132::kIn1, srcA);
		srcA.out = 3;
		m.set("MIXER 1 LEVEL 1", 1);
		for (int i = 0; i < 2000; ++i)
			m.tick(Bus());
		check("mixer: 3 V at full, INV OUT", m.jacks[Module132::kInv1].out, -3.05, -2.95);
		check("mixer: NON INV OUT", m.jacks[Module132::kNon1].out, 2.95, 3.05);
		m.set("MIXER 1 LEVEL 3", 0.5);
		for (int i = 0; i < 4000; ++i)
			m.tick(Bus());
		check("input 3 unplugged = +10 V offset (half: 4 V with pot loading)", m.jacks[Module132::kNon1].out - 3, 3.5, 4.5);
		m.set("+10V", 1);
		m.set("-10V", 0.5);
		for (int i = 0; i < 4000; ++i)
			m.tick(Bus());
		check("+10V source at 10", m.jacks[Module132::kPlus10].out, 9.99, 10.01);
		check("-10V source at 5", m.jacks[Module132::kMinus10].out, -5.01, -4.99);
	}
	std::printf("-- 182\n");
	{
		Module182 m;
		m.prepare(kFs);
		for (int i = 0; i < 8; ++i) {
			m.controls[size_t(Module182::cStep1 + i)].value = i / 7.0;
			m.controls[size_t(Module182::cStep2 + i)].value = 1 - i / 7.0;
		}
		m.set("TEMPO", 1);
		auto runFor = [&](double secs, std::vector<double> *cv = nullptr, int *ends = nullptr, double *gateFrac = nullptr) {
			int e = 0, g = 0, n = int(secs * kFs);
			double last = 0;
			for (int i = 0; i < n; ++i) {
				m.tick(Bus());
				if (cv)
					cv->push_back(m.jacks[Module182::kCv1].out);
				if (m.jacks[Module182::kEnd].out > 5 && last <= 5)
					++e;
				last = m.jacks[Module182::kEnd].out;
				g += m.jacks[Module182::kGate].out > 5;
			}
			if (ends)
				*ends = e;
			if (gateFrac)
				*gateFrac = double(g) / n;
		};
		auto press = [&] { m.set("START/STOP", 1); runFor(0.002); m.set("START/STOP", 0); };
		runFor(0.1);
		check("stopped until START", double(m.running()), 0, 0);
		press();
		int ends = 0;
		double gf = 0;
		runFor(8 / 33.0 * 10, nullptr, &ends, &gf);
		check("TEMPO at 10: 33 Hz, 8 steps: end pulses in 80 steps", ends, 9, 11);
		check("GATE TIME 5: half of each step", gf, 0.45, 0.55);
		m.set("TEMPO", 0);
		press(); // stop
		runFor(0.02);
		m.set("MODE", Module182::kStep);
		m.set("CH-1 RANGE", 1);
		std::vector<double> cv;
		const int before = m.step();
		for (int k = 0; k < 3; ++k) {
			press();
			runFor(0.02);
		}
		runFor(0.05, &cv);
		const int st = m.step();
		check("STEP mode: three presses, three steps on", double((st - before + 8) % 8), 3, 3);
		check("step pot at 10, RANGE 10V: CV, V", (m.controls[size_t(st)].value) > 0 ? cv.back() / m.controls[size_t(st)].value : 10, 7.5, 10.5);
		m.controls[size_t(Module182::cStep1 + st)].value = 1;
		runFor(0.05, &cv);
		check("step at 10: 10 V", cv.back(), 9.9, 10.1);
		m.set("CH-1 RANGE", 0);
		runFor(0.05, &cv);
		check("RANGE 3V: 3.2 V", cv.back(), 3.1, 3.35);
		// series: 16 steps, channel 2 on CH-1 in the second half
		m.prepare(kFs);
		m.set("CH-1 RANGE", 1);
		m.set("SERIES", 1);
		m.set("MODE", Module182::kRepeat);
		m.set("TEMPO", 1);
		press();
		int seenSecond = 0;
		for (int i = 0; i < int(0.6 * kFs); ++i) {
			m.tick(Bus());
			seenSecond += m.step() >= 8;
		}
		check("SERIES: 16 steps (reaches steps 9..16)", seenSecond > 0 ? 1 : 0, 1, 1);
		// a trigger into TRIG IN starts it in SINGLE mode, and it stops after one pass
		m.prepare(kFs);
		m.set("SERIES", 0);
		m.set("MODE", Module182::kSingle);
		wire(m, Module182::kTrigIn, srcA);
		srcA.out = 15;
		runFor(0.002);
		srcA.out = 0;
		runFor(0.5, nullptr, &ends);
		check("SINGLE from TRIG IN: one pass, then stopped", double(m.running()) + ends, 1, 1);
	}
	std::printf("-- 172\n");
	{
		Module172 m;
		auto gainAt = [&](int in, int out, double hz, const std::function<void()> &setup) {
			m.prepare(kFs);
			setup();
			wire(m, in, srcA);
			std::vector<double> x;
			for (int i = 0; i < int(0.6 * kFs); ++i) {
				srcA.out = 1.0 * std::sin(2 * M_PI * hz * i / kFs);
				m.tick(Bus());
				if (i > int(0.4 * kFs))
					x.push_back(m.jacks[size_t(out)].out);
			}
			return measure(x, kFs).rms * std::sqrt(2.0);
		};
		auto still = [&] {
			m.set("PHASE MOD INTENSITY", 0);
			m.set("PHASE RESONANCE", 0);
			m.set("DELAY MOD INTENSITY", 0);
			m.set("DELAY RESONANCE", 0);
		};
		// SHIFT FREQ at 0 (200 Hz): six all-passes against the dry signal notch at fc tan 15, fc, fc tan 75 degrees
		auto ps = [&](double hz) { return gainAt(Module172::kPsIn, Module172::kPsOut, hz, [&] { still(); m.set("SHIFT FREQ", 0); }); };
		check("notch at 54 Hz", ps(200 * std::tan(M_PI / 12)), 0, 0.05);
		check("notch at 200 Hz", ps(200), 0, 0.05);
		check("notch at 746 Hz", ps(200 * std::tan(5 * M_PI / 12)), 0, 0.05);
		check("between notches (400 Hz): passes", ps(400), 0.6, 1.05);
		check("delay passes low audio", gainAt(Module172::kDlIn, Module172::kDlOut, 100, [&] { still(); m.set("DELAY TIME", 0); }), 0.95, 1.05);
		check("12 kHz: the BBD's filters remove the wet half (dry 0.5 left)", gainAt(Module172::kDlIn, Module172::kDlOut, 12000, [&] { still(); }), 0.45, 0.56);
		// gate delay: threshold 0.3, delay at 0.3, gate time at 0.3: delay then a gate
		m.prepare(kFs);
		wire(m, Module172::kGateIn, srcA);
		m.set("GATE DELAY TIME", 0.5);
		m.set("GATE TIME", 0.5);
		srcA.out = 0;
		for (int i = 0; i < 1000; ++i)
			m.tick(Bus());
		srcA.out = 5;
		int first = -1, len = 0;
		for (int i = 0; i < int(2 * kFs); ++i) {
			m.tick(Bus());
			if (m.jacks[Module172::kGateOut].out > 7) {
				if (first < 0)
					first = i;
				++len;
			}
		}
		const double expect = 1.1 * (audioTaper(0.5) * 2e6 + 100) * 2.2e-6;
		check("gate delay at 5, s (1.1 R C)", first / kFs, expect * 0.98, expect * 1.02);
		check("gate time at 5, s", len / kFs, expect * 0.98, expect * 1.02);
		m.prepare(kFs);
		m.set("LFO FREQ", 1);
		std::vector<double> x;
		for (int i = 0; i < int(2 * kFs); ++i) {
			m.tick(Bus());
			x.push_back(m.jacks[Module172::kLfoA].out);
		}
		const Meas l = measure(x, kFs);
		check("LFO at 10: Hz", l.hz, 9.8, 10.2);
		check("LFO at 10: peak to peak, V (spec 0.4)", l.max - l.min, 0.35, 0.45);
	}
	std::printf("-- 165\n");
	{
		auto rise = [&](double slider, double porta) { // seconds for 0 -> 5 V; porta < 0: the jack empty
			Module165 m;
			m.prepare(kFs);
			wire(m, Module165::kCvIn, srcA);
			if (porta >= 0) {
				srcB.out = porta;
				wire(m, Module165::kPortaCv, srcB);
			}
			m.set("CH-1 INITIAL", slider);
			srcA.out = 0;
			m.tick(Bus());
			srcA.out = 5;
			int n = 0;
			while (m.jacks[Module165::kCvOut].out < 4.999 && n < int(10 * kFs)) {
				m.tick(Bus());
				++n;
			}
			return n / kFs;
		};
		check("INITIAL 10, nothing at PORTAMENTO CV: 0 -> 5 V, s (the notes' trim: 1)", rise(1, -1), 0.99, 1.01);
		check("0 V at PORTAMENTO CV is the same as nothing, s", rise(1, 0), 0.99, 1.01);
		check("INITIAL 10, 10 V at PORTAMENTO CV, s (the notes' trim: 5)", rise(1, 10), 4.95, 5.05);
		check("INITIAL 0, s (spec 2 ms)", rise(0, -1), 0.0018, 0.0032);
		check("INITIAL 5, s", rise(0.5, -1), 0.18, 0.21);
		check("more volts at PORTAMENTO CV glide longer: 5 V against 2 V", rise(0.5, 5) / rise(0.5, 2), 1.3, 4.0);

		Module165 m;
		m.prepare(kFs);
		wire(m, Module165::kCvIn, srcA);
		m.set("CH-1 INITIAL", 1);
		srcA.out = 0;
		m.tick(Bus());
		srcA.out = 5;
		for (int i = 0; i < int(kFs); ++i)
			m.tick(Bus());
		srcA.out = 2.5;
		for (int i = 0; i < int(0.25 * kFs); ++i)
			m.tick(Bus());
		check("linear glide: half way down in a quarter of the 5 V time", m.jacks[Module165::kCvOut].out, 3.7, 3.8);
		wire(m, Module165::kMpx, srcB);
		srcB.out = 10;
		m.set("CH-1 MPX", 0);
		srcA.out = 0;
		for (int i = 0; i < int(0.006 * kFs); ++i)
			m.tick(Bus());
		check("MPX IN high selects the MPX time (SHORT)", m.jacks[Module165::kCvOut].out, -0.001, 0.001);
	}
	std::printf("-- 140 manual gate\n");
	for (int sel = 0; sel < 3; ++sel) {
		Module140 m;
		m.prepare(kFs);
		m.set("ENV-1 GATE", sel);
		m.set("ENV-1 ATTACK", 0);
		m.set("ENV-1 SUSTAIN", 1);
		m.set("ENV-1 MANUAL", 1);
		for (int i = 0; i < int(0.1 * kFs); ++i)
			m.tick(Bus());
		const char *names[3] = {"GATE+TRIG", "GATE", "EXT"};
		check((std::string("MANUAL GATE opens the envelope with the switch at ") + names[sel]).c_str(), m.jacks[m.jack("ENV-1 OUT 1")].out, 8, 11);
	}
	std::printf("-- lamps\n");
	{
		auto share = [](Module &m, unsigned bit, double seconds) { // of the time a lamp is lit
			int on = 0, n = int(seconds * kFs);
			for (int i = 0; i < n; ++i) {
				m.tick(Bus());
				on += (m.lamps() & bit) != 0;
			}
			return double(on) / n;
		};
		Module140 l;
		l.prepare(kFs);
		l.set("FREQ RANGE", 1);
		l.set("FREQ", 0.5);
		check("140 LFO lamp: lit about half the time", share(l, 1, 4), 0.3, 0.7);

		Module130 v;
		v.prepare(kFs);
		wire(v, v.jack("A SIG IN 1"), srcA);
		v.set("A SIG 1", 1);
		v.set("A INITIAL GAIN", 1);
		srcA.out = 0;
		check("130: no signal, no lamp", share(v, 3, 0.5), 0, 0);
		int green = 0, red = 0;
		for (int i = 0; i < int(kFs / 2); ++i) {
			srcA.out = 2 * std::sin(2 * M_PI * 220 * i / kFs);
			v.tick(Bus());
			green += (v.lamps() & 1) != 0;
			red += (v.lamps() & 2) != 0;
		}
		check("130: a signal lights green", green / (kFs / 2), 0.9, 1.0);
		check("130: and not red", red, 0, 0);

		Module165 p;
		p.prepare(kFs);
		p.tick(Bus());
		check("165: INITIAL lit with MPX IN empty (both channels)", p.lamps(), 5, 5);
		wire(p, Module165::kMpx, srcB);
		srcB.out = 10;
		p.tick(Bus());
		check("165: MPX lit while MPX IN is high", p.lamps(), 6, 6);
	}
	std::printf("-- 173\n");
	{
		Rack rack;
		rack.prepare(48000);
		auto *g = new Module173();
		const int s = rack.add(std::unique_ptr<Module>(g));
		const int v = rack.add(std::make_unique<Module110>());
		const int e = rack.add(std::make_unique<Module140>());
		// a multiple: VCO OUT -> MULT 1a; MULT 1c -> GATE 1 SIGNAL IN; the LFO square (via MULT 2a / 2d) opens it
		rack.connect(rack.ref(v, "VCO OUT"), rack.ref(s, "MULT 1a"));
		rack.connect(rack.ref(s, "MULT 1c"), rack.ref(s, "GATE 1 SIGNAL IN"));
		rack.connect(rack.ref(e, "LFO OUT 1"), rack.ref(s, "MULT 2a"));
		rack.connect(rack.ref(s, "MULT 2d"), rack.ref(s, "GATE 1 GATE IN"));
		rack.module(e).set("WAVEFORM", Module140::kSquare);
		rack.module(e).set("FREQ RANGE", 0);
		rack.module(e).set("FREQ", 0);
		std::vector<float> l(4800), r(4800);
		int open = 0, closed = 0;
		for (int b = 0; b < 400; ++b) { // 40 s: the LFO at its slowest is 0.044 Hz: one cycle opens and closes the gate
			rack.process(l.data(), r.data(), 4800);
			(g->lamp(0) ? open : closed)++;
		}
		check("signal gate opened by the LFO square through a multiple, share open", double(open) / (open + closed), 0.3, 0.7);
		Module173 m;
		m.prepare(kFs);
		wire(m, Module173::kSigIn, srcA);
		wire(m, Module173::kGateInv, srcB);
		srcA.out = 4;
		srcB.out = 0;
		for (int i = 0; i < 2000; ++i)
			m.tick(Bus());
		check("inverted gate low: passes", m.jacks[Module173::kSigOut].out, 3.99, 4.01);
		srcB.out = 10;
		for (int i = 0; i < 2000; ++i)
			m.tick(Bus());
		check("inverted gate high: shut", m.jacks[Module173::kSigOut].out, -0.01, 0.01);
	}
	std::printf("-- 174\n");
	{
		auto gain = [&](double level, double hz, int eq = 1) {
			Module174 m;
			m.prepare(kFs);
			wire(m, Module174::kIn, srcA);
			m.set("LEVEL 2", level);
			m.set("FREQUENCY 2", 0.5); // 316 Hz
			m.set("EQ", eq);
			std::vector<double> x;
			for (int i = 0; i < int(0.5 * kFs); ++i) {
				srcA.out = std::sin(2 * M_PI * hz * i / kFs);
				m.tick(Bus());
				if (i > int(0.3 * kFs))
					x.push_back(m.jacks[Module174::kOut1].out);
			}
			return 20 * std::log10(measure(x, kFs).rms * std::sqrt(2.0));
		};
		const double f0 = 100 * std::sqrt(10.0);
		check("flat at LEVEL 5, dB", gain(0.5, f0), -0.05, 0.05);
		check("BOOST at the centre, dB (+12)", gain(1, f0), 11.8, 12.2);
		check("CUT at the centre, dB (-12)", gain(0, f0), -12.2, -11.8);
		check("far from the band: flat, dB", gain(1, 10000), -0.5, 0.5);
		check("BYPASS", gain(1, f0, 0), -0.05, 0.05);
	}
	std::printf("-- cost (this PC)\n");
	{
		Rack rack;
		rack.prepare(48000);
		auto *midi = new MidiCv();
		rack.add(std::unique_ptr<Module>(midi));
		const int o = rack.add(std::make_unique<OutputModule>());
		for (int i = 0; i < 4; ++i) {
			const int v = rack.add(std::make_unique<Module110>());
			rack.module(v).set("RES", 0.8);
			rack.module(v).set("INITIAL GAIN", 0.5);
			rack.connect(rack.ref(v, "VCA OUT HIGH"), rack.ref(o, "MONO"));
		}
		midi->noteOn(60, 100);
		std::vector<float> l(48000 * 5), r(48000 * 5);
		const auto t0 = std::chrono::steady_clock::now();
		rack.process(l.data(), r.data(), int(l.size()));
		const double s = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
		check("one 110, % of one core of this PC", s / 5 * 100 / 4, 0, 10);
	}
	std::printf("%s\n", fails ? "FAILED" : "PASSED");
	return fails ? 1 : 0;
}
