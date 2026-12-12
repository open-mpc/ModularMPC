// 207 MIXER: a six-channel stereo mixer, after the mixer half of a 1970s analogue-studio schematic (notes: docs/207-mixer.md).
// (The microphone preamp of that module is left out: this rack has no audio input to amplify.)
// Six channels, A to F. B to E have a pan knob; A and F are panned by a voltage. Each has two switches: PROG (the input to its fader) and
// MON (the input, before the fader, to the mono monitor bus).
#pragma once

#include <algorithm>
#include <cmath>

#include "module.h"

namespace cm {

class Mixer : public Module {
public:
	// Jack and control numbers are what saved patches hold: from the first release, never reorder or remove, only append (sdk/docs/CONTRACT.md 2).
	enum { kCh1, kCh2, kCh3, kCh4, kCh5, kCh6, kExpL, kExpR, kPan1, kPan6, kOutL, kOutR, kMon };
	enum { cLev1, cLev2, cLev3, cLev4, cLev5, cLev6, cPan2, cPan3, cPan4, cPan5, cProg1, cMon1 = cProg1 + 6 };
	static constexpr int kCh = 4, kAll = 6;

	Mixer()
	{
		for (const char *n : {"IN A", "IN B", "IN C", "IN D", "IN E", "IN F", "L EXP IN", "R EXP IN", "A PAN CV", "F PAN CV"}) addIn(n);
		addOut("L OUT"); addOut("R OUT"); addOut("MONITOR OUT");
		for (const char *n : {"A LEVEL", "B LEVEL", "C LEVEL", "D LEVEL", "E LEVEL", "F LEVEL"}) addControl(n, 0.0); // faders down: a new patch is silent
		for (const char *n : {"B PAN", "C PAN", "D PAN", "E PAN"}) addControl(n, 0.5);
		for (const char *n : {"A PROG", "B PROG", "C PROG", "D PROG", "E PROG", "F PROG"}) addControl(n, 1, 2);
		for (const char *n : {"A MON", "B MON", "C MON", "D MON", "E MON", "F MON"}) addControl(n, 0, 2);
		addLamps({"A LEFT", "A RIGHT", "F LEFT", "F RIGHT"}); // where the voltage has put A and F
	}
	const char *type() const override { return "207 MIXER"; }
	int oversample() const override { return 0; }
	void prepare(double fs) override
	{
		aBus_ = 1.0 - std::exp(-2.0 * kPi / (2.0 * kPi * 120e3 * 10e-12) / fs); // 120 k across 10 pF
		for (double &v : seen_) v = -1.0;
		aMon_ = 1.0 - std::exp(-1.0 / (220e3 * 10e-12) / fs); // 220 k across 10 pF
		aSw_ = 1.0 - std::exp(-1.0 / (0.002 * fs));           // the switches: 2 ms, so a mute does not click (ours)
		yL_ = yR_ = yM_ = 0.0;
		for (int k = 0; k < kAll; ++k) { prog_[k] = c(cProg1 + k) >= 0.5 ? 1.0 : 0.0; mon_[k] = c(cMon1 + k) >= 0.5 ? 1.0 : 0.0; }
		aPan_ = 1.0 - std::exp(-1.0 / (0.010 * fs)); // the pan photocells follow a voltage with a lag (assumed: 10 ms)
		p1_ = 0.0; p6_ = 1.0; lev1_ = lev6_ = -1.0;
	}
	unsigned lamps() const override
	{
		return (p1_ < 0.67 ? 1u : 0u) | (p1_ > 0.33 ? 2u : 0u) | (p6_ < 0.67 ? 4u : 0u) | (p6_ > 0.33 ? 8u : 0u);
	}
	void tick(const Bus &) override
	{
		double x[kAll], mon = 0.0; // what each fader gets, and the monitor's sum
		for (int k = 0; k < kAll; ++k) {
			const double in = jacks[kCh1 + k].readSum(0.0); // (a mixer: every voice of a polyphonic cable, not the first alone)
			prog_[k] += aSw_ * ((c(cProg1 + k) >= 0.5 ? 1.0 : 0.0) - prog_[k]);
			mon_[k] += aSw_ * ((c(cMon1 + k) >= 0.5 ? 1.0 : 0.0) - mon_[k]);
			x[k] = in * prog_[k];
			mon += in * mon_[k]; // 220 k in, 220 k of feedback: unity
		}
		for (int k = 0; k < kCh; ++k) {
			const double lev = c(cLev2 + k), pan = c(cPan2 + k);
			if (lev != seen_[k] || pan != seen_[kCh + k]) { seen_[k] = lev; seen_[kCh + k] = pan; channel(k, lev, pan); }
		}
		// channels 1 and 6: panned by a voltage, CH 1 from left (0 V) towards the right as it rises, CH 6 the reverse (0 to +5 V: assumed)
		const double l1 = c(cLev1), l6 = c(cLev6);
		if (l1 != lev1_) { lev1_ = l1; table(l1, t1l_, t1r_); }
		if (l6 != lev6_) { lev6_ = l6; table(l6, t6l_, t6r_); }
		p1_ += aPan_ * (std::clamp(jacks[kPan1].read(0.0) / 5.0, 0.0, 1.0) - p1_);
		p6_ += aPan_ * (1.0 - std::clamp(jacks[kPan6].read(0.0) / 5.0, 0.0, 1.0) - p6_);
		double sl = jacks[kExpL].readSum(0.0), sr = jacks[kExpR].readSum(0.0);
		{
			sl += x[0] * pick(t1l_, p1_) + x[5] * pick(t6l_, p6_);
			sr += x[0] * pick(t1r_, p1_) + x[5] * pick(t6r_, p6_);
		}
		// the buses: sums with 120 k feedback; expanders in through 120 k (gain 1)
		for (int k = 0; k < kCh; ++k) {
			sl += gl_[k] * x[1 + k];
			sr += gr_[k] * x[1 + k];
		}
		yL_ += aBus_ * (sl - yL_);
		yR_ += aBus_ * (sr - yR_);
		yM_ += aMon_ * (mon - yM_);
		jacks[kMon].out = std::clamp(yM_, -kSwing, kSwing);
		jacks[kOutL].out = std::clamp(yL_, -kSwing, kSwing);
		jacks[kOutR].out = std::clamp(yR_, -kSwing, kSwing);
	}

private:
	static constexpr double kPi = 3.14159265358979323846, kSwing = 13.5;
	// A channel's gains to the left and right buses for a fader at x and a pan at p: solved from the circuit (docs/207-mixer.md).
	void channel(int k, double x, double p) { solve(x, p, gl_[k], gr_[k]); }
	void solve(double x, double p, double &gl, double &gr) const
	{
		const double t = std::clamp(x, 0.0, 1.0) * std::clamp(x, 0.0, 1.0);
		const double Rt = std::max((1.0 - t) * 50e3, 1.0), Rb = std::max(t * 50e3, 1.0);
		const double S1 = std::max((1.0 - p) * 25e3, 1.0), S2 = std::max(p * 25e3, 1.0); // pan 0 = left: the right junction is grounded
		// The input drives the fader's top straight (PROG up). Its wiper, seen from the pan network, is a source of t volts behind Rt || Rb;
		// from it 33 k to each side's junction, which the pan pot shunts to ground and 33 k joins to its bus (a virtual ground).
		const double Rw = Rt * Rb / (Rt + Rb), R = 33e3;
		const double P1 = 1.0 / (1.0 / S1 + 1.0 / R), P2 = 1.0 / (1.0 / S2 + 1.0 / R); // each junction's own way to ground
		const double load = 1.0 / (1.0 / (R + P1) + 1.0 / (R + P2));
		const double w = (Rb / (Rt + Rb)) * load / (load + Rw);
		// bus 1 is LEFT (assumed: the sheet does not say). The original's buses invert; here the phase is kept (a rack module that flips every
		// signal would surprise). At full fader and the pan to one side the circuit's own gain is 1.09.
		gl = 120e3 / R * w * P1 / (R + P1);
		gr = 120e3 / R * w * P2 / (R + P2);
	}
	static constexpr int kPts = 33;
	void table(double x, double *l, double *r) const { for (int i = 0; i < kPts; ++i) solve(x, double(i) / (kPts - 1), l[i], r[i]); }
	static double pick(const double *t, double p)
	{
		const double u = std::clamp(p, 0.0, 1.0) * (kPts - 1);
		const int i = std::min(int(u), kPts - 2);
		return t[i] + (t[i + 1] - t[i]) * (u - i);
	}
	double t1l_[kPts] = {}, t1r_[kPts] = {}, t6l_[kPts] = {}, t6r_[kPts] = {};
	double aPan_ = 1, p1_ = 0, p6_ = 1, lev1_ = -1, lev6_ = -1;
	double aBus_ = 1;
	double gl_[kCh] = {}, gr_[kCh] = {}, seen_[2 * kCh] = {};
	double aMon_ = 1, aSw_ = 1, prog_[kAll] = {}, mon_[kAll] = {};
	double yL_ = 0, yR_ = 0, yM_ = 0;
};

} // namespace cm
