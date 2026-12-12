// 292 LOPASS GATE: four lopass gates and a mix output, after Buchla's factory schematic of the 292B (10/12/70, revised 1971 and 1976;
// notes: docs/292-lopass-gate.md). Each channel: a control amplifier driving the LEDs of two vactrols, whose resistors pass the signal
// through a two-pole network (LOPASS), a voltage divider (GATE) or both open (COMBO), a JFET follower and a gain of 2.
// The vactrol law and its response times are Parker and D'Angelo's (DAFx-13); the two capacitor nodes are solved with the trapezoidal
// rule. Polyphonic: up to 16 voices per channel.
#pragma once

#include <algorithm>
#include <cmath>

#include "module.h"

namespace cm {

class Gate292 : public Module {
public:
	// Jack and control numbers are what saved patches hold: never reorder or remove, only append (sdk/docs/CONTRACT.md 2).
	enum { kIn = 0, kCv = 4, kOut = 8, kAll = 12 };
	enum { cLevel = 0, cMode = 4 };
	enum Mode { kGate = 0, kCombo, kLopass }; // the lever's positions, bottom to top
	static constexpr int kCh = 4, kV = Jack::kVoices;

	Gate292()
	{
		for (const char *n : {"IN 1", "IN 2", "IN 3", "IN 4", "CV 1", "CV 2", "CV 3", "CV 4"}) addIn(n);
		for (const char *n : {"OUT 1", "OUT 2", "OUT 3", "OUT 4", "ALL OUT"}) addOut(n);
		for (const char *n : {"1 LEVEL", "2 LEVEL", "3 LEVEL", "4 LEVEL"}) addControl(n, 0.0); // shut until a voltage or the knob opens it
		for (const char *n : {"1 MODE", "2 MODE", "3 MODE", "4 MODE"}) addControl(n, kCombo, 3);
		static const char *in[kCh] = {"IN 1", "IN 2", "IN 3", "IN 4"}, *out[kCh] = {"OUT 1", "OUT 2", "OUT 3", "OUT 4"};
		for (int i = 0; i < kCh; ++i) through(in[i], out[i]);
	}
	const char *type() const override { return "292 LOPASS GATE"; }
	int oversample() const override { return 0; } // a filter and a gain: nothing that folds
	void prepare(double fs) override
	{
		fs_ = fs;
		every_ = std::max(1, (int)std::lround(fs / 6000.0)); // the control amplifier and the vactrols: far slower than audio
		const double dt = every_ / fs;
		rise_ = 1.0 - std::exp(-dt / 0.012);
		fall_ = 1.0 - std::exp(-dt / 0.25);
		hpIn_ = std::exp(-1.0 / (fs * 62e3 * 0.47e-6));  // C2 into R10 behind R8
		hpOut_ = std::exp(-1.0 / (fs * 47e3 * 0.47e-6)); // C5 into R17
		count_ = 0;
		for (auto &c : v_)
			for (Voice &s : c) s = Voice();
		n_[0] = n_[1] = n_[2] = n_[3] = 1;
		for (int i = 0; i <= kAll - kOut; ++i) jacks[kOut + i].channels = 1;
	}
	void tick(const Bus &) override
	{
		const bool control = count_ == 0;
		if (++count_ >= every_) count_ = 0;
		double all[kV] = {};
		int most = 1;
		for (int ch = 0; ch < kCh; ++ch) {
			const Jack &in = jacks[kIn + ch], &cv = jacks[kCv + ch];
			if (control) {
				const int n = std::max({1, in.netChannels(), cv.netChannels()});
				for (int k = n_[ch]; k < n; ++k) v_[ch][k] = Voice();
				n_[ch] = n;
				const int mode = std::clamp((int)std::lround(c(cMode + ch)), 0, 2);
				const double pot = std::clamp(c(cLevel + ch), 0.0, 1.0);
				for (int k = 0; k < n; ++k) {
					Voice &s = v_[ch][k];
					const double target = ledCurrent(cv.readVoice(k), pot);
					s.i += (target > s.i ? rise_ : fall_) * (target - s.i);
					solve(s, mode);
				}
			}
			const int n = n_[ch];
			most = std::max(most, n);
			Jack &out = jacks[kOut + ch];
			out.channels = n;
			for (int k = 0; k < n; ++k) {
				Voice &s = v_[ch][k];
				const double y = channel(s, in.readVoice(k));
				out.setVoltage(k, y);
				all[k] += y;
			}
		}
		// the sum amplifier: four 33 k into one inverting stage with 22 k of feedback
		jacks[kAll].channels = most;
		for (int k = 0; k < most; ++k) {
			double sum = 0.0;
			for (int ch = 0; ch < kCh; ++ch) sum += n_[ch] == 1 ? jacks[kOut + ch].voltage(0) : k < n_[ch] ? jacks[kOut + ch].voltage(k) : 0.0;
			jacks[kAll].setVoltage(k, std::clamp(-sum * (22.0 / 33.0), -kSwing, kSwing));
		}
	}

private:
	static constexpr double kSwing = 13.0;
	struct Voice {
		double i = 0;                                  // the LEDs' current after the vactrol's lag
		double x = 0, hx = 0;                          // input coupling: last input, its output
		double a = 0, b = 0, u1 = 0;                   // the two capacitor nodes and the last drive
		double ox = 0, oy = 0;                         // output coupling
		double p00 = 0, p01 = 0, p10 = 0, p11 = 0, q0 = 0, q1 = 0, gain = 0;
	};

	// The LED current for a control voltage and the knob. IC1 inverts the sum of CV (62 k) and the knob's wiper (0 to +15 V, 62 k) with
	// 15 k of feedback; the current follows the curve measured on a build of this circuit: about 75 uA per volt up to 8.5 V, then the
	// 3.9 V zener bends it upwards. Under about 0.9 V the LEDs stay dark (the bias on IC1's other input).
	static double ledCurrent(double cv, double pot)
	{
		const double v = std::clamp(cv + 15.0 * pot, 0.0, 26.0);
		if (v <= 0.9) return 0.0;
		if (v <= 8.5) return (v - 0.9) * 75e-6;
		double i = 7.6 * 75e-6;
		if (v <= 11.0) return i + (v - 8.5) * 360e-6;
		i += 2.5 * 360e-6;
		return std::min(i + (v - 11.0) * 1.25e-3, 12e-3); // (R13 and the op-amp's negative rail end it)
	}

	// The network for this resistance: node a between the two vactrols, node b at the follower's gate.
	void solve(Voice &s, int mode) const
	{
		const double i = std::max(s.i, 2.0e-6); // the dark vactrol
		const double r = 3.464 / std::pow(i, 1.4) + 1136.0;
		const double h2 = 0.5 / fs_, g = 1.0 / r, gb = 1.0 / 2.2e6 + (mode == kGate ? 1.0 / 15e3 : 0.0);
		const double c3 = mode == kLopass ? 4.7e-9 : 0.0; // back to the follower's source
		const double m00 = 220e-12 + c3, m01 = -kFollow * c3, m11 = 910e-12;
		const double l00 = m00 + h2 * 2.0 * g, l01 = m01 - h2 * g, l10 = -h2 * g, l11 = m11 + h2 * (g + gb);
		const double r00 = m00 - h2 * 2.0 * g, r01 = m01 + h2 * g, r10 = h2 * g, r11 = m11 - h2 * (g + gb);
		const double det = 1.0 / (l00 * l11 - l01 * l10);
		const double i00 = l11 * det, i01 = -l01 * det, i10 = -l10 * det, i11 = l00 * det;
		s.p00 = i00 * r00 + i01 * r10;
		s.p01 = i00 * r01 + i01 * r11;
		s.p10 = i10 * r00 + i11 * r10;
		s.p11 = i10 * r01 + i11 * r11;
		s.q0 = i00 * h2 * g;
		s.q1 = i10 * h2 * g;
		// R8 15 k into R10 47 k, then IC2 (33 k / 68 k). LOPASS adds R9 12 k to ground in front of the coupling capacitor.
		const double load = mode == kLopass ? 1.0 / (1.0 / 47e3 + 1.0 / 12e3) : 47e3;
		s.gain = load / (15e3 + load) * (1.0 + 33.0 / 68.0);
	}

	double channel(Voice &s, double in) const
	{
		const double x = hpIn_ * (s.hx + in - s.x);
		s.x = in;
		s.hx = x;
		const double u = std::clamp(x * s.gain, -kSwing, kSwing), sum = u + s.u1;
		const double a = s.p00 * s.a + s.p01 * s.b + s.q0 * sum;
		const double b = s.p10 * s.a + s.p11 * s.b + s.q1 * sum;
		s.u1 = u;
		s.a = std::fabs(a) < 1e-18 ? 0.0 : a;
		s.b = std::fabs(b) < 1e-18 ? 0.0 : b;
		const double f = std::clamp(s.b * kFollow, -6.0, 6.0); // the JFET follower
		const double hp = hpOut_ * (s.oy + f - s.ox);
		s.ox = f;
		s.oy = std::fabs(hp) < 1e-18 ? 0.0 : hp;
		return std::clamp(s.oy * 2.0, -kSwing, kSwing); // IC3: 68 k / 68 k
	}

	static constexpr double kFollow = 0.96; // the follower's gain: assumed
	double fs_ = 48000.0, rise_ = 1.0, fall_ = 1.0, hpIn_ = 0.999, hpOut_ = 0.999;
	int every_ = 8, count_ = 0, n_[kCh] = {1, 1, 1, 1};
	Voice v_[kCh][kV];
};

} // namespace cm
