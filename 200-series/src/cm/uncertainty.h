// 266 UNCERTAINTY: noise and random voltages, after Buchla's schematics of the 266 (B2660-1 to -4; notes: docs/266-uncertainty.md).
// Three colours of noise, two fluctuating random voltages (a noisy triangle sampled at a vactrol-set rate and smoothed), quantized
// and stored random voltages from two shift registers and their resistor ladders, a voltage-controlled integrator and a two-stage
// sample and hold. The integrator and the sample and hold are polyphonic; the random sources are mono, as one circuit is.
#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>

#include "module.h"

namespace cm {

class Uncertainty266 : public Module {
public:
	// Jack and control numbers are what saved patches hold: never reorder or remove, only append (sdk/docs/CONTRACT.md 2).
	enum { kFrvCv = 0, kQCv = 2, kQPulse, kSCv, kSPulse, kIntIn, kIntCv, kShIn, kShPulse,
	       kNoiseRed, kNoisePink, kNoiseWhite, kFrv, kQ2n = kFrv + 2, kQn1, kSEven, kSShaped, kIntOut, kSh, kShOut = kSh + 2, kPulse };
	enum { cRate = 0, cQuant = 2, cProb, cTime };
	static constexpr int kV = Jack::kVoices;

	Uncertainty266()
	{
		for (const char *n : {"FRV 1 CV", "FRV 2 CV", "QUANT CV", "QUANT PULSE", "STORED CV", "STORED PULSE", "INT IN", "INT CV",
		                      "SAMPLE IN", "SAMPLE PULSE"}) addIn(n);
		for (const char *n : {"NOISE -3", "NOISE FLAT", "NOISE +3", "FRV 1", "FRV 2", "2N OUT", "N+1 OUT", "EVEN OUT", "SHAPED OUT",
		                      "INT OUT", "SAMPLE 1", "SAMPLE 2", "SAMPLE OUT", "PULSE 1", "PULSE 2"}) addOut(n);
		addControl("FRV 1 RATE", 0.6);
		addControl("FRV 2 RATE", 0.45);
		addControl("QUANTIZE", 0.6);
		addControl("PROBABILITY", 0.5);
		addControl("TIME", 0.4);
		addLamps({"FRV 1", "FRV 2", "2N", "N+1", "EVEN", "SHAPED"});
		through("INT IN", "INT OUT");
		through("SAMPLE IN", "SAMPLE OUT");
	}
	const char *type() const override { return "266 UNCERTAINTY"; }
	void seed(unsigned s) override { seed_ = s; }
	void prepare(double fs) override
	{
		fs_ = fs;
		every_ = std::max(1, (int)std::lround(fs / 4000.0));
		count_ = 0;
		window_ = std::max(1, (int)std::lround(kWindow * fs));
		rng_ = 0x9E3779B97F4A7C15ull ^ (uint64_t(seed_ + 1) * 0xD1B54A32D192ED03ull);
		for (int i = 0; i < 8; ++i) random();
		// the noise chip: a new level each sample, at most 100 000 a second; louder or softer so its density does not move with the rate
		noiseStep_ = std::min(1.0, 1.0e5 / fs);
		noiseAmp_ = 7.5 * std::sqrt(std::min(1.0, fs / 1.0e5));
		noisePhase_ = 1.0;
		noiseBit_ = 0.0;
		buildNoise();
		for (double &v : ieq_) v = 0.0;
		white_ = pink_ = red_ = 0.0;
		tri_ = 3.5;
		dt_ = 1.0 / fs;
		triSquare_ = dt_ / (47e-9 * 120e3);
		triNoise_ = dt_ / (47e-9 * 150e3);
		square_ = 11.0;
		for (int i = 0; i < 2; ++i) {
			Frv &f = frv_[i];
			f = Frv();
			f.held = 0.4 + 6.3 * uniform();
			f.p = f.held * kBuffer;
			f.cap = 5.0 + 4.0 * uniform();
			const double farad = i == 0 ? 2.2e-6 : 1.8e-6; // (the two halves' capacitors are not equal: the second runs faster)
			f.down = dt_ / (4700.0 * farad);
			f.first = dt_ / 5e-6;
			f.second = dt_ / 1e-6;
			tune(f, i);
		}
		regQ_ = uint32_t(random()) & 0x1FFFF;
		regS_ = uint32_t(random()) & 0x7FFF;
		if (!regQ_) regQ_ = 1;
		if (!regS_) regS_ = 1;
		qHigh_ = sHigh_ = shHigh_ = false;
		which_ = 1; // the first pulse turns to the first of the two
		left_ = 0;
		last_ = 0;
		for (int k = 0; k < kV; ++k) x_[k] = hold_[0][k] = hold_[1][k] = slew_[k] = 0.0;
		nInt_ = nSh_ = 1;
		for (int i = kNoiseRed; i <= kPulse + 1; ++i) jacks[i].channels = 1;
		q2n_ = qn1_ = even_ = shaped_ = 0.0;
		quantize();
		stored();
	}

	void tick(const Bus &) override
	{
		const bool control = count_ == 0;
		if (++count_ >= every_) count_ = 0;
		noise();
		jacks[kNoiseRed].setVoltage(0, red_);
		jacks[kNoisePink].setVoltage(0, pink_);
		jacks[kNoiseWhite].setVoltage(0, white_);
		triangle();
		for (int i = 0; i < 2; ++i) fluctuate(i, control);

		// quantized: a pulse shifts the register; the control voltage and the knob choose how many of its bits the ladders see
		if (edge(jacks[kQPulse].read(0.0), qHigh_)) {
			const uint32_t bit = ((regQ_ >> 16) ^ (regQ_ >> 4)) & 1u; // stages 17 and 5
			regQ_ = ((regQ_ << 1) | bit) & 0x1FFFF;
			if (!regQ_) regQ_ = 1;
		}
		if (control || qHigh_) quantize();
		jacks[kQ2n].setVoltage(0, q2n_);
		jacks[kQn1].setVoltage(0, qn1_);

		// stored
		if (edge(jacks[kSPulse].read(0.0), sHigh_)) {
			const uint32_t bit = (regS_ ^ (regS_ >> 14)) & 1u; // stages 1 and 15
			regS_ = ((regS_ << 1) | bit) & 0x7FFF;
			if (!regS_) regS_ = 1;
		}
		if (control || sHigh_) stored();
		jacks[kSEven].setVoltage(0, even_);
		jacks[kSShaped].setVoltage(0, shaped_);

		integrate(control);
		sample(control);
	}

	unsigned lamps() const override
	{
		unsigned m = 0;
		const double v[6] = {jacks[kFrv].voltage(0), jacks[kFrv + 1].voltage(0), q2n_, qn1_, even_, shaped_};
		for (int i = 0; i < 6; ++i)
			if (v[i] > 3.0) m |= 1u << i;
		return m;
	}

private:
	static constexpr double kRail = 13.0, kBuffer = 1.33, kWindow = 0.007, kPulseV = 10.0;

	// --- the random number behind the noise chip and the starting states ---------------------------------------------------------
	uint64_t random()
	{
		rng_ ^= rng_ << 13;
		rng_ ^= rng_ >> 7;
		rng_ ^= rng_ << 17;
		return rng_;
	}
	double uniform() { return double(random() >> 11) * (1.0 / 9007199254740992.0); }
	static bool edge(double v, bool &high)
	{
		const bool was = high;
		high = v > (was ? 0.7 : 1.5);
		return high && !was;
	}

	// --- the noise filters (B2660-3, top): three op-amps and their networks, solved as one circuit -------------------------------
	// Nodal analysis with each capacitor replaced by its trapezoidal equivalent. The matrix does not change, so prepare() reduces
	// it to a small one from (source, the capacitors' history) to (the capacitors' voltages, the three outputs).
	static constexpr int kNodes = 13, kOps = 3, kSize = kNodes + kOps + 1, kCaps = 9, kRows = kCaps + 3;
	enum { gnd = 0, K, A, B, P, W, H, V1, Rd, V2, X, Y, Pk, S };
	struct Part { int a, b; double v; };
	void buildNoise()
	{
		static const Part res[] = {{K, A, 39e3}, {A, gnd, 10e3}, {A, B, 4.7e3}, {B, P, 12e3},     // into the white stage
		                           {H, V1, 27e3}, {H, Rd, 470e3},                                  // the red stage
		                           {W, V2, 220e3}, {Rd, V2, 470e3}, {Rd, Y, 100e3}, {V2, Pk, 180e3}, {V2, X, 47e3}}; // the flat one
		static const Part caps[kCaps] = {{S, K, 1e-6}, {A, gnd, 2e-9}, {B, W, 10e-9}, {P, gnd, 100e-12},
		                                 {W, H, 1e-6}, {Rd, V1, 10e-9}, {Y, V2, 22e-9}, {X, Pk, 470e-12}, {V2, Pk, 220e-12}};
		static const int op[kOps][3] = {{P, W, W}, {gnd, V1, Rd}, {gnd, V2, Pk}}; // + input, - input, output
		double m[kSize][kSize + 1 + kCaps] = {};
		auto stamp = [&](int a, int b, double g) {
			if (a) m[a - 1][a - 1] += g;
			if (b) m[b - 1][b - 1] += g;
			if (a && b) { m[a - 1][b - 1] -= g; m[b - 1][a - 1] -= g; }
		};
		for (const Part &r : res) stamp(r.a, r.b, 1.0 / r.v);
		for (int i = 0; i < kCaps; ++i) {
			g_[i] = 2.0 * caps[i].v * fs_;
			capA_[i] = caps[i].a;
			capB_[i] = caps[i].b;
			stamp(caps[i].a, caps[i].b, g_[i]);
			if (caps[i].a) m[caps[i].a - 1][kSize + 1 + i] += 1.0; // its history, as a current
			if (caps[i].b) m[caps[i].b - 1][kSize + 1 + i] -= 1.0;
		}
		for (int i = 0; i < kOps; ++i) { // an ideal op-amp: its output gives what current it must, its inputs are equal
			const int row = kNodes + i;
			m[op[i][2] - 1][row] += 1.0;
			if (op[i][0]) m[row][op[i][0] - 1] += 1.0;
			if (op[i][1]) m[row][op[i][1] - 1] -= 1.0;
		}
		m[S - 1][kSize - 1] += 1.0; // the source
		m[kSize - 1][S - 1] = 1.0;
		m[kSize - 1][kSize] = 1.0;
		const int cols = kSize + 1 + kCaps;
		for (int c = 0; c < kSize; ++c) { // Gauss-Jordan
			int best = c;
			for (int r = c + 1; r < kSize; ++r)
				if (std::fabs(m[r][c]) > std::fabs(m[best][c])) best = r;
			for (int j = 0; j < cols; ++j) std::swap(m[c][j], m[best][j]);
			const double p = m[c][c];
			for (int j = 0; j < cols; ++j) m[c][j] /= p;
			for (int r = 0; r < kSize; ++r) {
				const double f = m[r][c];
				if (r == c || f == 0.0) continue;
				for (int j = 0; j < cols; ++j) m[r][j] -= f * m[c][j];
			}
		}
		auto node = [&](int n, int j) { return n ? m[n - 1][kSize + j] : 0.0; };
		for (int j = 0; j <= kCaps; ++j) { // by columns, so that the compiler can do several rows at once
			for (int i = 0; i < kCaps; ++i) solve_[j][i] = node(capA_[i], j) - node(capB_[i], j);
			solve_[j][kCaps] = node(W, j);
			solve_[j][kCaps + 1] = node(Rd, j);
			solve_[j][kCaps + 2] = node(Pk, j);
		}
	}
	void noise()
	{
		noisePhase_ += noiseStep_;
		if (noisePhase_ >= 1.0) {
			noisePhase_ -= 1.0;
			noiseBit_ = (random() & 1u) ? noiseAmp_ : -noiseAmp_;
		}
		double y[kRows] = {};
		for (int j = 0; j <= kCaps; ++j) {
			const double in = j ? ieq_[j - 1] : noiseBit_;
			for (int r = 0; r < kRows; ++r) y[r] += solve_[j][r] * in;
		}
		for (int i = 0; i < kCaps; ++i) ieq_[i] = 2.0 * g_[i] * y[i] - ieq_[i]; // the trapezoidal history
		white_ = y[kCaps];
		red_ = y[kCaps + 1];
		pink_ = y[kCaps + 2];
	}

	// The red noise, eleven times larger, is added into a triangle oscillator of about 150 Hz (0.4 to 6.7 V): the "noisy triangle"
	// that the fluctuating voltages are sampled from.
	void triangle()
	{
		const double n = std::clamp(11.0 * red_, -kRail, kRail);
		tri_ -= square_ * triSquare_ + n * triNoise_;
		tri_ = std::clamp(tri_, -kRail, kRail);
		if (tri_ > 6.7) square_ = 11.0;
		else if (tri_ < 0.4) square_ = -11.0;
	}

	// --- fluctuating random voltages (B2660-3) ----------------------------------------------------------------------------------
	struct Frv {
		double cap = 5.0, held = 0.0, vm = 0.0, p = 0.0, r = 10e6, i = 0.0;
		double g = 1e-7, up = 0.0, down = 0.0, first = 0.0, second = 0.0; // what a tick needs, worked out when r changes
		bool charging = true;
	};
	// The timer's resistance for an LED current (in mA): the light-controlled resistor beside the 10 M. Fitted to the panel's printed
	// marks (.05, .5, 5 and 50 a second a third of the travel apart), which one real vactrol only roughly follows.
	static double resistance(double x)
	{
		static const double mark[4] = {10e6, 1.31e6, 121e3, 3.7e3};
		const double p = std::clamp(x, 0.0, 1.18) * 3.0;
		const int i = std::min((int)p, 2);
		return std::max(2.0e3, mark[i] * std::pow(mark[i + 1] / mark[i], p - i));
	}
	void tune(Frv &f, int i) const
	{
		f.g = 1.0 / f.r;
		f.up = dt_ / ((f.r + 4700.0) * (i == 0 ? 2.2e-6 : 1.8e-6));
	}
	void fluctuate(int i, bool control)
	{
		Frv &f = frv_[i];
		if (control) {
			// the LEDs' current: the CV on 100 k and the knob (0 to 15 V) on 150 k, 33 k of feedback, sensed across 3.3 k; a 3.9 V
			// zener ends it
			const double sense = std::clamp(33.0 * (jacks[kFrvCv + i].read(0.0) / 100.0 + 15.0 * c(cRate + i) / 150.0), 0.0, 3.9);
			const double target = sense / 3.3;
			const double dt = every_ / fs_;
			f.i += (target - f.i) * (1.0 - std::exp(-dt / (target > f.i ? 0.003 : 0.035)));
			f.r = resistance(f.i);
			tune(f, i);
		}
		// the 555: 2.2 uF charges through the resistance and 4.7 k to two thirds of 15 V, empties through 4.7 k to one third; its
		// output rises and takes a sample.
		if (f.charging) {
			f.cap += (15.0 - f.cap) * f.up;
			if (f.cap >= 10.0) f.charging = false;
		} else {
			f.cap -= f.cap * f.down;
			if (f.cap <= 5.0) {
				f.charging = true;
				f.held = tri_;
			}
		}
		// two poles with the same resistance (5 uF bootstrapped, 1 uF to ground): the glide follows the rate
		const double e = f.held * kBuffer;
		const double i1 = (e - f.p - f.vm) * f.g;
		f.vm += (i1 - f.vm * f.g) * f.first;
		f.p += f.vm * f.g * f.second;
		jacks[kFrv + i].setVoltage(0, std::clamp(f.p - 0.5, 0.0, kRail)); // the output diode
	}

	// --- quantized random voltages (B2660-1) ------------------------------------------------------------------------------------
	void quantize()
	{
		// the control amplifier: 0 to 6 V from the knob and the CV; five comparators on a ladder count it off
		const double v = 6.01 * std::clamp(c(cQuant), 0.0, 1.0) + 0.601 * jacks[kQCv].read(0.0);
		int k = 0;
		for (double t : {0.094, 1.47, 2.85, 4.23, 5.6})
			if (v > t) ++k;
		auto bit = [&](int stage) { return double((regQ_ >> (stage - 1)) & 1u); };
		// 2^n: binary-weighted resistors, the largest share always in
		static const int stage2n[6] = {17, 14, 13, 9, 5, 4};
		static const double g2n[6] = {1 / 24.9, 1 / 49.9, 1 / 100.0, 1 / 200.0, 1 / 402.0, 1 / 820.0};
		double on = 0.0, all = 0.0;
		for (int i = 0; i <= k; ++i) {
			on += bit(stage2n[i]) * g2n[i];
			all += g2n[i];
		}
		q2n_ = 10.0 * on / all;
		// n+1: equal resistors
		static const int stageN[6] = {4, 17, 14, 13, 9, 5};
		double ones = 0.0;
		for (int i = 0; i <= k; ++i) ones += bit(stageN[i]);
		qn1_ = 10.0 * ones / (k + 1);
	}

	// --- stored random voltages (B2660-2) ---------------------------------------------------------------------------------------
	void stored()
	{
		// the first output: eight stages on binary-weighted resistors, 256 values, all as likely
		static const double ge[8] = {1 / 100.0, 1 / 200.0, 1 / 820.0, 1 / 390.0, 1 / 1500.0, 1 / 47.0, 1 / 3300.0, 1 / 24.0};
		double on = 0.0, all = 0.0;
		for (int i = 0; i < 8; ++i) {
			on += double((regS_ >> i) & 1u) * ge[i];
			all += ge[i];
		}
		even_ = 10.0 * on / all;
		// the second: all fifteen stages on nearly equal resistors (a bell curve), moved by the CV, folded at both ends
		static const double gs[15] = {120, 130, 120, 180, 120, 180, 200, 150, 200, 130, 200, 130, 180, 150, 150};
		double bits = 0.0; // mA
		for (int i = 0; i < 15; ++i)
			if ((regS_ >> i) & 1u) bits += 10.0 / gs[i];
		const double amp = std::clamp(0.629 * 12.0 * c(cProb) + 0.943 * jacks[kSCv].read(0.0), -kRail, kRail);
		const double v1 = std::clamp(15.0 - amp - 18.0 * bits, -kRail, kRail);
		const double over = std::fabs(v1) - 4.6; // the diode bridge: nothing through it until 4.6 V either way
		const double vd = over > 0.0 ? (v1 > 0.0 ? -over : over) : 0.0;
		shaped_ = std::clamp(4.95 - 1.1 * v1 - 2.2 * vd, 0.0, kRail);
	}

	// --- the integrator (B2660-4): an OTA lag, straight slopes far from its goal and curved close to it ---------------------------
	void integrate(bool control)
	{
		if (control) {
			const int n = std::max({1, jacks[kIntIn].netChannels(), jacks[kIntCv].netChannels()});
			for (int k = nInt_; k < n; ++k) x_[k] = slew_[k] = 0.0;
			nInt_ = n;
			for (int k = 0; k < n; ++k) {
				const double t = std::clamp(c(cTime) + jacks[kIntCv].readVoice(k) / 10.0, -0.05, 1.1);
				slew_[k] = 10.0 * dt_ / (0.005 * std::pow(2000.0, t)); // volts a tick: 5 ms to 10 s for 10 V
			}
		}
		jacks[kIntOut].channels = nInt_;
		for (int k = 0; k < nInt_; ++k) {
			const double d = (x_[k] - jacks[kIntIn].readVoice(k)) * (1.0 / 0.572); // 1/11 of the difference against 2 Vt
			x_[k] = std::clamp(x_[k] - slew_[k] * std::tanh(d), -kRail, kRail);
			jacks[kIntOut].setVoltage(k, x_[k]);
		}
	}

	// --- two sample and holds that take turns (B2660-4): each follows the input for 7 ms after its pulse, then holds -------------
	void sample(bool control)
	{
		if (control) {
			const int n = std::max(1, jacks[kShIn].netChannels());
			for (int k = nSh_; k < n; ++k) hold_[0][k] = hold_[1][k] = 0.0;
			nSh_ = n;
		}
		if (edge(jacks[kShPulse].read(0.0), shHigh_)) {
			which_ ^= 1;
			last_ = which_;
			left_ = window_;
		}
		if (left_ > 0) {
			--left_;
			for (int k = 0; k < nSh_; ++k) hold_[which_][k] = std::clamp(jacks[kShIn].readVoice(k), -kRail, kRail);
		}
		for (int i = 0; i < 2; ++i) {
			jacks[kSh + i].channels = nSh_;
			for (int k = 0; k < nSh_; ++k) jacks[kSh + i].setVoltage(k, hold_[i][k]);
			jacks[kPulse + i].setVoltage(0, shHigh_ && which_ == i ? kPulseV : 0.0);
		}
		jacks[kShOut].channels = nSh_;
		for (int k = 0; k < nSh_; ++k) jacks[kShOut].setVoltage(k, hold_[last_][k]);
	}

	double fs_ = 96000.0, dt_ = 1.0 / 96000.0, triSquare_ = 0.0, triNoise_ = 0.0;
	unsigned seed_ = 0;
	uint64_t rng_ = 1;
	int every_ = 24, count_ = 0, window_ = 672, left_ = 0, which_ = 1, last_ = 0, nInt_ = 1, nSh_ = 1;
	double noiseStep_ = 1.0, noiseAmp_ = 7.5, noisePhase_ = 1.0, noiseBit_ = 0.0;
	double g_[kCaps] = {}, ieq_[kCaps] = {}, solve_[kCaps + 1][kRows] = {};
	int capA_[kCaps] = {}, capB_[kCaps] = {};
	double white_ = 0.0, red_ = 0.0, pink_ = 0.0, tri_ = 3.5, square_ = 11.0;
	Frv frv_[2];
	uint32_t regQ_ = 1, regS_ = 1;
	bool qHigh_ = false, sHigh_ = false, shHigh_ = false;
	double q2n_ = 0.0, qn1_ = 0.0, even_ = 0.0, shaped_ = 0.0;
	double x_[kV] = {}, slew_[kV] = {}, hold_[2][kV] = {};
};

} // namespace cm
