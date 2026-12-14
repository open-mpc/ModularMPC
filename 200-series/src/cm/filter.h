// 291 DUAL FILTER: two voltage-controlled bandpass filters, after Buchla's schematic of the 291 (B2910, rev. 12-75; notes:
// docs/291-filter.md). The audio circuit is the sheet's, with its own values: three op-amps, two FET followers and four light-controlled
// resistors (two tune the centre frequency, two set the bandwidth), solved as one circuit. Polyphonic: up to 16 voices per filter.
#pragma once

#include <algorithm>
#include <cmath>

#include "module.h"

namespace cm {

class Filter291 : public Module {
public:
	// Jack and control numbers are what saved patches hold: never reorder or remove, only append (sdk/docs/CONTRACT.md 2).
	enum { kIn = 0, kBwCv, kFm, kCfCv, kPerIn, kOut = 2 * kPerIn };
	enum { cQ = 0, cBw, cBwAmt, cFmAmt, cCfAmt, cCf, kPerCtl };
	static constexpr int kN = 2, kV = Jack::kVoices;

	Filter291()
	{
		for (const char *n : {"1 SIGNAL", "1 BW CV", "1 FM", "1 CF CV", "2 SIGNAL", "2 BW CV", "2 FM", "2 CF CV"}) addIn(n);
		for (const char *n : {"1 OUT", "2 OUT"}) addOut(n);
		addControl("1 Q", 0.5);
		addControl("1 BANDWIDTH", 0.4);
		addControl("1 BW CV AMT", 0.5); // the attenuators with a middle: 0.5 is nothing, left of it inverts
		addControl("1 FM AMT", 0.0);
		addControl("1 CF CV AMT", 0.5);
		addControl("1 CENTER FREQ", 0.45);
		addControl("2 Q", 0.5);
		addControl("2 BANDWIDTH", 0.4);
		addControl("2 BW CV AMT", 0.5);
		addControl("2 FM AMT", 0.0);
		addControl("2 CF CV AMT", 0.5);
		addControl("2 CENTER FREQ", 0.65);
		through("1 SIGNAL", "1 OUT");
		through("2 SIGNAL", "2 OUT");
	}
	const char *type() const override { return "291 DUAL FILTER"; }
	int oversample() const override { return 2; }
	void prepare(double fs) override
	{
		fs_ = fs;
		every_ = std::max(1, (int)std::lround(fs / 1500.0));
		count_ = 0;
		on_ = 1.0 - std::exp(-(every_ / fs) / 0.004); // the vactrols: quick to light, slower to go dark
		off_ = 1.0 - std::exp(-(every_ / fs) / 0.04);
		hm_ = std::exp(-1.0 / (fs * 97e3 * 0.47e-6));  // the FM jack's coupling capacitor
		for (auto &f : v_)
			for (Voice &s : f) s = Voice();
		n_[0] = n_[1] = 1;
		jacks[kOut].channels = jacks[kOut + 1].channels = 1;
	}
	void tick(const Bus &) override
	{
		const bool control = count_ == 0;
		if (++count_ >= every_) count_ = 0;
		for (int f = 0; f < kN; ++f) {
			const int in = f * kPerIn, ctl = f * kPerCtl;
			if (control) {
				const int n = std::max({1, jacks[in + kIn].netChannels(), jacks[in + kBwCv].netChannels(), jacks[in + kFm].netChannels(),
				                        jacks[in + kCfCv].netChannels()});
				for (int k = n_[f]; k < n; ++k) v_[f][k] = Voice();
				n_[f] = n;
			}
			Jack &out = jacks[kOut + f];
			out.channels = n_[f];
			const double fmAmt = c(ctl + cFmAmt) * c(ctl + cFmAmt);
			for (int k = 0; k < n_[f]; ++k) {
				Voice &s = v_[f][k];
				const double a = jacks[in + kFm].readVoice(k);
				const double fm = hm_ * (s.ym + a - s.xm);
				s.xm = a;
				s.ym = std::fabs(fm) < 1e-18 ? 0.0 : fm;
				if (control) tune(s, f, k, fmAmt * s.ym);
				const double y = run(s, jacks[in + kIn].readVoice(k));
				out.setVoltage(k, 10.0 * std::tanh(0.05 * y)); // at half the sheet's level (its own inputs run near 3 V), with rails
			}
		}
	}

private:
	// The unknown node voltages (the sheet's junctions) and the seven capacitors.
	enum { N = 0, V1, O1, G, P, M, I2, O2, G2, V3, FB, X, kNodes };
	static constexpr int kCaps = 7, kRows = kCaps + 1;
	struct Voice {
		double solve[kCaps + 1][kRows] = {}; // by columns: (input, each capacitor's history) to (each capacitor's voltage, the output)
		double ieq[kCaps] = {};
		double lf = 0.0, lb = 0.0;           // ln of the two vactrol resistances
		double builtF = 0.0, builtB = 0.0, builtQ = -1.0;
		double xm = 0.0, ym = 0.0;
		bool set = false;
	};

	// The vactrols' resistance (with the 10 M beside them) that puts the peak at f, read from the circuit's own response.
	static double forFrequency(double f)
	{
		static const double hz[9] = {30, 70, 150, 350, 800, 1800, 4000, 8000, 15000};
		static const double ohm[9] = {9.9e6, 5.84e6, 1.38e6, 449e3, 178.5e3, 75.5e3, 31.1e3, 13.27e3, 5.29e3};
		int i = 0;
		while (i < 7 && f > hz[i + 1]) ++i;
		const double p = std::log(f / hz[i]) / std::log(hz[i + 1] / hz[i]);
		return std::clamp(ohm[i] * std::pow(ohm[i + 1] / ohm[i], p), 3.0e3, 9.9e6);
	}

	void tune(Voice &s, int f, int k, double fm)
	{
		const int in = f * kPerIn, ctl = f * kPerCtl;
		// the knob: 30 Hz to 15 kHz as printed; the control voltage at 1 V an octave with its attenuator full
		const double oct = 8.97 * c(ctl + cCf) + (2.0 * c(ctl + cCfAmt) - 1.0) * jacks[in + kCfCv].readVoice(k) + fm;
		const double hz = std::clamp(30.0 * std::exp2(oct), 25.0, 18000.0);
		const double wide = std::clamp(c(ctl + cBw) + (2.0 * c(ctl + cBwAmt) - 1.0) * jacks[in + kBwCv].readVoice(k) / 10.0, 0.0, 1.0);
		const double toF = std::log(forFrequency(hz)), toB = std::log(1.0e6) + wide * std::log(1.5e3 / 1.0e6);
		if (!s.set) {
			s.lf = toF;
			s.lb = toB;
		} else {
			s.lf += (toF < s.lf ? on_ : off_) * (toF - s.lf);
			s.lb += (toB < s.lb ? on_ : off_) * (toB - s.lb);
		}
		s.set = true;
		const double q = std::clamp(c(ctl + cQ), 0.0, 1.0);
		if (std::fabs(s.lf - s.builtF) > 0.002 || std::fabs(s.lb - s.builtB) > 0.005 || std::fabs(q - s.builtQ) > 0.002) {
			s.builtF = s.lf;
			s.builtB = s.lb;
			s.builtQ = q;
			build(s, std::exp(s.lf), std::exp(s.lb), q);
		}
	}

	// Nodal analysis, each capacitor replaced by its trapezoidal equivalent. rf: the two tuning vactrols; rb: the two bandwidth ones.
	void build(Voice &s, double rf, double rb, double q) const
	{
		static const int capA[kCaps] = {V1, V3, O1, G, M, G2, X}, capB[kCaps] = {O1, FB, G, FB, -1, X, FB}; // -1: ground
		static const double farad[kCaps] = {910e-12, 47e-12, 22e-9, 220e-12, 15e-6, 470e-12, 22e-9};
		constexpr int kIn_ = kNodes, kHist = kNodes + 1, kCols = kNodes + 1 + kCaps;
		double m[kNodes][kCols] = {};
		const auto stamp = [&](int a, int b, double g) { // a conductance between two nodes (-1: ground)
			if (a >= 0) m[a][a] += g;
			if (b >= 0) m[b][b] += g;
			if (a >= 0 && b >= 0) {
				m[a][b] -= g;
				m[b][a] -= g;
			}
		};
		// the input: the Q control's wiper through 47 k, and the first vactrol (2.2 M beside it) straight from the jack, to one junction
		const double r1 = 47e3 + q * (1.0 - q) * 100e3, rin = 1.0 / (1.0 / rb + 1.0 / 2.2e6);
		m[N][N] += 1.0 / r1 + 1.0 / rin;
		m[N][kIn_] += q / r1 + 1.0 / rin;
		stamp(N, V1, 1.0 / 6.8e3);
		stamp(V1, O1, 1.0 / 33e3);
		stamp(G, FB, 1.0 / 6.8e3);
		m[P][P] += 1.0 / rf; // from the first follower, which takes its input from G and loads nothing
		m[P][G] -= 1.0 / rf;
		stamp(P, M, 1.0 / 10e3);
		stamp(I2, -1, 1.0 / 6.8e3);
		m[I2][I2] += 1.0 / 33e3; // the feedback from the second amplifier's output
		m[I2][O2] -= 1.0 / 33e3;
		m[G2][G2] += 1.0 / rf;   // from the second amplifier's output
		m[G2][O2] -= 1.0 / rf;
		stamp(X, O1, 1.0 / 8.1e3); // 5.6 k and the trimmer
		m[V3][G2] -= 1.0 / 4.7e3;  // the second follower into 4.7 k
		m[V3][V3] += 1.0 / 4.7e3 + 1.0 / 1e3;
		stamp(V3, FB, 1.0 / rb);   // the output amplifier's feedback vactrol
		double g[kCaps];
		for (int i = 0; i < kCaps; ++i) {
			g[i] = 2.0 * farad[i] * fs_;
			stamp(capA[i], capB[i], g[i]);
			m[capA[i]][kHist + i] += 1.0;
			if (capB[i] >= 0) m[capB[i]][kHist + i] -= 1.0;
		}
		// the three op-amps: their output rows say only that their inputs are equal
		const auto ideal = [&](int out, int plus, int minus) {
			for (int j = 0; j < kCols; ++j) m[out][j] = 0.0;
			if (plus >= 0) m[out][plus] += 1.0;
			if (minus >= 0) m[out][minus] -= 1.0;
		};
		ideal(O1, -1, V1);
		ideal(O2, P, I2);
		ideal(FB, -1, V3);
		for (int col = 0; col < kNodes; ++col) { // Gauss-Jordan
			int best = col;
			for (int r = col + 1; r < kNodes; ++r)
				if (std::fabs(m[r][col]) > std::fabs(m[best][col])) best = r;
			if (best != col)
				for (int j = col; j < kCols; ++j) std::swap(m[col][j], m[best][j]);
			const double inv = 1.0 / m[col][col];
			for (int j = col; j < kCols; ++j) m[col][j] *= inv;
			for (int r = 0; r < kNodes; ++r) {
				const double x = m[r][col];
				if (r == col || x == 0.0) continue;
				for (int j = col; j < kCols; ++j) m[r][j] -= x * m[col][j];
			}
		}
		for (int j = 0; j <= kCaps; ++j) {
			for (int i = 0; i < kCaps; ++i) s.solve[j][i] = m[capA[i]][kIn_ + j] - (capB[i] >= 0 ? m[capB[i]][kIn_ + j] : 0.0);
			s.solve[j][kCaps] = m[FB][kIn_ + j];
		}
		// the capacitors keep their charge and current across a change of resistance; only their equivalent is rescaled by g
	}

	double run(Voice &s, double vin) const
	{
		double y[kRows] = {};
		for (int j = 0; j <= kCaps; ++j) {
			const double x = j ? s.ieq[j - 1] : vin;
			for (int r = 0; r < kRows; ++r) y[r] += s.solve[j][r] * x;
		}
		static const double farad[kCaps] = {910e-12, 47e-12, 22e-9, 220e-12, 15e-6, 470e-12, 22e-9};
		for (int i = 0; i < kCaps; ++i) {
			s.ieq[i] = 4.0 * farad[i] * fs_ * y[i] - s.ieq[i];
			if (std::fabs(s.ieq[i]) < 1e-18) s.ieq[i] = 0.0;
		}
		return y[kCaps];
	}

	double fs_ = 96000.0, on_ = 0.1, off_ = 0.01, hm_ = 0.999;
	int every_ = 64, count_ = 0, n_[kN] = {1, 1};
	Voice v_[kN][kV];
};

} // namespace cm
