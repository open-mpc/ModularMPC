// 205 MATRIX MIXER: a 5-input, 4-output matrix mixer after a 1970s analogue-studio schematic (notes: docs/205-matrix-mixer.md).
// Each of the 20 crossings is a 50 k audio pot whose wiper is fed through 33 k and whose ends go to ground and to a summing bus;
// each bus is an inverting op-amp stage (33 k feedback, 100 pF). Max gain is -1 (0 dB). Each input also has a monitor switch: 68 k into an
// inverting monitor stage with 68 k of feedback. Polyphonic: up to 16 voices.
#pragma once

#include <algorithm>
#include <cmath>

#include "module.h"

namespace cm {

class Matrix : public Module {
public:
	// Jack and control numbers are what saved patches hold: never reorder or remove, only append (sdk/docs/CONTRACT.md 2).
	enum { kIn1, kIn2, kIn3, kIn4, kIn5, kOutA, kOutB, kOutC, kOutD, kMon };
	enum { cMon1 = 20 }; // (after the 20 crossings)
	static constexpr int kIns = 5, kOuts = 4, kV = Jack::kVoices;

	Matrix()
	{
		static const char *in[kIns] = {"IN 1", "IN 2", "IN 3", "IN 4", "IN 5"};
		static const char *out[kOuts] = {"OUT A", "OUT B", "OUT C", "OUT D"};
		static const char *ctl[kOuts][kIns] = {{"1>A", "2>A", "3>A", "4>A", "5>A"}, {"1>B", "2>B", "3>B", "4>B", "5>B"},
		                                       {"1>C", "2>C", "3>C", "4>C", "5>C"}, {"1>D", "2>D", "3>D", "4>D", "5>D"}};
		for (const char *n : in) addIn(n);
		for (const char *n : out) addOut(n);
		for (int o = 0; o < kOuts; ++o)
			for (int i = 0; i < kIns; ++i) addControl(ctl[o][i], 0.0); // a new patch is silent: every pot at its grounded end
		addOut("MONITOR OUT");
		for (const char *n : {"1 MON", "2 MON", "3 MON", "4 MON", "5 MON"}) addControl(n, 0, 2);
	}
	const char *type() const override { return "205 MATRIX MIXER"; }
	int oversample() const override { return 0; } // linear: nothing a lower rate would hurt (the feedback pole is 48 kHz)
	void prepare(double fs) override
	{
		// the feedback pole of each summing stage: Rf = 33 k across Cf = 100 pF
		const double fc = 1.0 / (2.0 * 3.14159265358979323846 * 33e3 * 100e-12);
		a_ = 1.0 - std::exp(-2.0 * 3.14159265358979323846 * fc / fs);
		for (auto &o : y_)
			for (double &s : o) s = 0.0;
		const double fm = 1.0 / (2.0 * 3.14159265358979323846 * 68e3 * 47e-12); // the monitor stage: 68 k across 47 pF
		aMon_ = 1.0 - std::exp(-2.0 * 3.14159265358979323846 * fm / fs);
		aSw_ = 1.0 - std::exp(-1.0 / (0.002 * fs)); // a switch takes 2 ms, so it does not click (ours)
		for (double &s : yMon_) s = 0.0;
		for (int i = 0; i < kIns; ++i) sw_[i] = c(cMon1 + i) >= 0.5 ? 1.0 : 0.0;
		jacks[kMon].channels = 1;
		for (double &g : gain_) g = 0.0;
		for (double &v : seen_) v = -1.0; // forces a gain refresh on the first tick
		for (int o = 0; o < kOuts; ++o) jacks[kOutA + o].channels = 1;
	}
	void tick(const Bus &) override
	{
		for (int k = 0; k < kOuts * kIns; ++k) {
			const double x = c(k);
			if (x != seen_[k]) { seen_[k] = x; gain_[k] = crossing(x); }
		}
		int n = 1;
		for (int i = 0; i < kIns; ++i) n = std::max(n, jacks[kIn1 + i].netChannels());
		for (int o = 0; o < kOuts; ++o) {
			jacks[kOutA + o].channels = n;
			for (int v = 0; v < n; ++v) {
				double sum = 0.0;
				for (int i = 0; i < kIns; ++i) sum += gain_[o * kIns + i] * jacks[kIn1 + i].readVoice(v);
				y_[o][v] += a_ * (-sum - y_[o][v]);                     // inverting stage, then its feedback pole
				const double out = std::clamp(y_[o][v], -kSwing, kSwing); // (the op-amp's swing on +-15 V rails)
				jacks[kOutA + o].setVoltage(v, out);
			}
		}
		for (int i = 0; i < kIns; ++i) sw_[i] += aSw_ * ((c(cMon1 + i) >= 0.5 ? 1.0 : 0.0) - sw_[i]);
		jacks[kMon].channels = n;
		for (int v = 0; v < n; ++v) {
			double sum = 0.0;
			for (int i = 0; i < kIns; ++i) sum += sw_[i] * jacks[kIn1 + i].readVoice(v);
			yMon_[v] += aMon_ * (-sum - yMon_[v]);
			jacks[kMon].setVoltage(v, std::clamp(yMon_[v], -kSwing, kSwing));
		}
	}

private:
	static constexpr double kSwing = 13.5;
	// Gain of one crossing for a control value x: the pot's taper t = x^2 (assumed), then the circuit's own law (docs/205-matrix-mixer.md).
	static double crossing(double x)
	{
		const double P = 50e3, Rs = 33e3, Rf = 33e3;
		const double t = std::clamp(x, 0.0, 1.0) * std::clamp(x, 0.0, 1.0);
		if (t < 1e-9) return 0.0;
		const double Rl = t * P, Rt = (1.0 - t) * P;
		return Rf / (Rt * (1.0 + Rs / Rl) + Rs);
	}
	double a_ = 1.0, gain_[kOuts * kIns] = {}, seen_[kOuts * kIns] = {};
	double aMon_ = 1.0, aSw_ = 1.0, sw_[kIns] = {}, yMon_[kV] = {};
	double y_[kOuts][kV] = {};
};

} // namespace cm
