// 258 DUAL OSCILLATOR: two oscillators, the first from sine to sawtooth and the second from sine to square, after Buchla's schematic
// of the 258 (B2580, 1970; notes: docs/258-oscillator.md). The waveforms are the sheet's: the comparator's two thresholds, the JFET
// sine shaper, the saw and square the amplifier after it makes from the comparator, and the JFET that mixes them into the sine.
// Polyphonic: up to 16 voices per oscillator.
#pragma once

#include <algorithm>
#include <cmath>

#include "module.h"

namespace cm {

class Oscillator258 : public Module {
public:
	// Jack and control numbers are what saved patches hold: never reorder or remove, only append (sdk/docs/CONTRACT.md 2).
	enum { kCv1 = 0, kFm, kCv2, kShapeCv, kKey, kPerIn, kOut = 2 * kPerIn };
	enum { cFreq = 0, cFine, cFmAmt, cCv1Amt, cCv2Amt, cShape, kPerCtl };
	static constexpr int kN = 2, kV = Jack::kVoices;
	static constexpr double kC4 = 0.475767; // the frequency knob's place for C4: log2(261.6 / 5) / 12

	Oscillator258()
	{
		for (const char *n : {"1 CV", "1 FM", "1 CV 2", "1 SHAPE CV", "1 KEY IN", "2 CV", "2 FM", "2 CV 2", "2 SHAPE CV", "2 KEY IN"}) addIn(n);
		for (const char *n : {"1 OUT", "2 OUT"}) addOut(n);
		for (const char *n : {"1", "2"}) {
			addControl(n[0] == '1' ? "1 FREQ" : "2 FREQ", kC4);
			addControl(n[0] == '1' ? "1 FINE" : "2 FINE", 0.5);
			addControl(n[0] == '1' ? "1 FM AMT" : "2 FM AMT", 0.0);
			addControl(n[0] == '1' ? "1 CV AMT" : "2 CV AMT", 0.5); // the attenuators with a middle
			addControl(n[0] == '1' ? "1 CV 2 AMT" : "2 CV 2 AMT", 0.5);
			addControl(n[0] == '1' ? "1 SHAPE" : "2 SHAPE", 0.0);
		}
		tuningControls({"1 FREQ", "1 FINE", "2 FREQ", "2 FINE"});
	}
	const char *type() const override { return "258 DUAL OSC"; }
	int oversample() const override { return 2; }
	void prepare(double fs) override
	{
		fs_ = fs;
		every_ = std::max(1, (int)std::lround(fs / 3000.0));
		count_ = 0;
		hm_ = std::exp(-1.0 / (fs * 98e3 * 0.47e-6)); // the FM jack's coupling capacitor
		block_ = std::exp(-2.0 * kPi * 5.0 / fs);     // the output, freed of its standing voltage
		slow_ = 1.0 - std::exp(-(every_ / fs) / 0.005);
		build();
		for (auto &o : v_)
			for (Voice &s : o) s = Voice();
		n_[0] = n_[1] = 1;
		jacks[kOut].channels = jacks[kOut + 1].channels = 1;
	}
	void tick(const Bus &bus) override
	{
		const bool control = count_ == 0;
		if (++count_ >= every_) count_ = 0;
		for (int o = 0; o < kN; ++o) {
			const int in = o * kPerIn, ctl = o * kPerCtl;
			if (control) {
				int n = 1;
				for (int i = 0; i < kPerIn; ++i) n = std::max(n, jacks[in + i].netChannels());
				for (int k = n_[o]; k < n; ++k) v_[o][k] = Voice();
				n_[o] = n;
			}
			Jack &out = jacks[kOut + o];
			out.channels = n_[o];
			const double fmAmt = c(ctl + cFmAmt) * c(ctl + cFmAmt);
			const bool saw = o == 0;
			for (int k = 0; k < n_[o]; ++k) {
				Voice &s = v_[o][k];
				if (control) knobs(s, o, k, bus);

				// exponential FM, into the same node as the control voltages: 1.5 octaves a volt with the knob full
				const double a = jacks[in + kFm].readVoice(k);
				const double fm = hm_ * (s.ym + a - s.xm);
				s.xm = a;
				s.ym = std::fabs(fm) < 1e-18 ? 0.0 : fm;
				const double f = fmAmt > 0.0 ? s.f * std::exp2(std::clamp(1.5 * fmAmt * s.ym, -8.0, 8.0)) : s.f;
				const double step = std::clamp(f / fs_, 0.0, 0.45) * 2.0 * (kHigh - kLow);

				// the core: a triangle between the comparator's two thresholds
				const bool wasUp = s.up;
				bool turned = false;
				double since = 0.0, level = 0.0;
				const double bound = s.up ? kHigh : kLow;
				if (s.up ? s.tri + step >= bound : s.tri - step <= bound) {
					const double over = s.up ? s.tri + step - bound : bound - (s.tri - step);
					since = step > 0.0 ? std::clamp(over / step, 0.0, 1.0) : 0.0;
					level = bound;
					s.tri = s.up ? bound - over : bound + over;
					s.up = !s.up;
					turned = true;
				} else {
					s.tri += s.up ? step : -step;
				}

				// what the comparator gives the last amplifier: oscillator 1 the voltage on its transistors' shared emitters, which
				// stands while the triangle rises and follows it down (a sawtooth's other half); oscillator 2 the threshold itself
				double x = saw ? (s.up ? kHigh - 0.6 : s.tri - 0.6) : (s.up ? kHigh : kLow);
				const auto jump = [&](double r, bool before) { // polyBLEP on both sides of a turn
					const double after = saw ? (before ? level - 0.6 : kHigh - 0.6) : (before ? kLow : kHigh);
					const double was = saw ? (before ? kHigh - 0.6 : level - 0.6) : (before ? kHigh : kLow);
					x += r * (after - was);
				};
				if (turned) jump(-0.5 * (1.0 - since) * (1.0 - since), wasUp);
				const double next = s.up ? kHigh : kLow;
				const double ahead = step > 0.0 ? (s.up ? next - s.tri : s.tri - next) / step : 2.0;
				if (ahead >= 0.0 && ahead < 1.0) jump(0.5 * (1.0 - ahead) * (1.0 - ahead), s.up);
				x *= saw ? -68.0 / 150.0 : -68.0 / 330.0; // IC4

				// the JFET between IC4 and the last amplifier's input, opened by the wave shape voltage, against the sine's resistor
				const double vs = sineAt(s.tri);
				const double gx = s.open / (330.0 + 680.0 * s.open), gs = 1.0 / (saw ? 470.0 : 2200.0);
				const double vm = (vs * gs + x * gx) / (gs + gx);
				const double va = (s.tri / 6.8 + vm / kTrim) / (2.0 / 6.8 + 1.0 / kTrim);
				const double y = vm * (1.0 + 15.0 / 3.3 + 15.0 / kTrim) - 15.0 * va / kTrim;

				// the output, within +-5 V whatever the shape
				const double level5 = y * (s.scale);
				const double h = block_ * (s.hy + level5 - s.hx);
				s.hx = level5;
				s.hy = std::fabs(h) < 1e-18 ? 0.0 : h;
				out.setVoltage(k, std::clamp(s.hy, -12.0, 12.0));
			}
		}
	}

private:
	static constexpr double kPi = 3.14159265358979323846;
	static constexpr double kHigh = 1.96, kLow = -2.14; // Q11 on and off: the comparator's reference (R29, R30, R31)
	static constexpr double kTrim = 5.0;                // k, the sine trimmer R38, at its least distorting
	static constexpr double kSpan = 3.0;
	static constexpr int kTable = 1024, kSteps = 32;
	struct Voice {
		double tri = -2.0, f = 261.6, open = 0.0, scale = 1.0;
		double xm = 0, ym = 0, hx = 0, hy = 0;
		bool up = true, set = false;
	};

	// The JFET sine shaper (Q12, R34 and R35 680, the gate at half the triangle and held by two diodes), a "selected" 2N4339: pinch-off
	// 1.2 V, Idss 0.8 mA, as in the 259. Then, for each place of the wave shape, the gain that gives +-5 V.
	void build()
	{
		for (int n = 0; n <= kTable; ++n) {
			const double t = kSpan * n / kTable, vp = 1.2, beta = 0.8e-3 / (vp * vp), clamp = std::min(t / 2.0, 0.6);
			double lo = 0.0, hi = t / 1360.0;
			for (int j = 0; j < 50; ++j) {
				const double i = 0.5 * (lo + hi), vds = t - 1360.0 * i, vov = vp + clamp - 680.0 * i;
				const double f = vov <= 0.0 ? 0.0 : vds >= vov ? beta * vov * vov : beta * (2.0 * vov * vds - vds * vds);
				(f > i ? lo : hi) = i;
			}
			sine_[n] = 680.0 * lo;
		}
		for (int o = 0; o < kN; ++o)
			for (int p = 0; p <= kSteps; ++p) {
				const double s = double(p) / kSteps, open = s * s;
				const double gx = open / (330.0 + 680.0 * open), gs = 1.0 / (o == 0 ? 470.0 : 2200.0);
				double min = 1e9, max = -1e9, sum = 0.0;
				for (int j = 0; j < 400; ++j) {
					const bool up = j < 200;
					const double tri = up ? kLow + (kHigh - kLow) * j / 200.0 : kHigh - (kHigh - kLow) * (j - 200) / 200.0;
					const double x = o == 0 ? -68.0 / 150.0 * (up ? kHigh - 0.6 : tri - 0.6) : -68.0 / 330.0 * (up ? kHigh : kLow);
					const double vm = (sineAt(tri) * gs + x * gx) / (gs + gx);
					const double va = (tri / 6.8 + vm / kTrim) / (2.0 / 6.8 + 1.0 / kTrim);
					const double y = vm * (1.0 + 15.0 / 3.3 + 15.0 / kTrim) - 15.0 * va / kTrim;
					min = std::min(min, y);
					max = std::max(max, y);
					sum += y;
				}
				const double mean = sum / 400.0; // the output loses it, so the far peak from there sets the level
				scale_[o][p] = 5.0 / std::max({0.05, max - mean, mean - min});
			}
	}
	double sineAt(double v) const
	{
		const double pos = std::min(std::fabs(v), kSpan) * (kTable / kSpan);
		const int i = std::min((int)pos, kTable - 1);
		const double y = sine_[i] + (sine_[i + 1] - sine_[i]) * (pos - i);
		return v < 0.0 ? -y : y;
	}

	void knobs(Voice &s, int o, int k, const Bus &bus)
	{
		const int in = o * kPerIn, ctl = o * kPerCtl;
		const auto amt = [this, ctl](int which) { return 2.0 * c(ctl + which) - 1.0; };
		// 5 Hz to 20 kHz; KEY IN is 1 V an octave and follows the case's keyboard when nothing is patched in (C4 on the knob: in tune)
		const double oct = 12.0 * c(ctl + cFreq) + (c(ctl + cFine) - 0.5) * 7.0 / 12.0 + amt(cCv1Amt) * jacks[in + kCv1].readVoice(k) +
		                   amt(cCv2Amt) * jacks[in + kCv2].readVoice(k) + jacks[in + kKey].readVoice(k, bus.cv);
		s.f = 5.0 * std::exp2(std::clamp(oct, -4.0, 14.0));
		const double shape = std::clamp(c(ctl + cShape) + jacks[in + kShapeCv].readVoice(k) / 10.0, 0.0, 1.0);
		const double open = shape * shape, pos = shape * kSteps;
		const int i = std::min((int)pos, kSteps - 1);
		const double scale = scale_[o][i] + (scale_[o][i + 1] - scale_[o][i]) * (pos - i);
		const double a = s.set ? slow_ : 1.0;
		s.open += a * (open - s.open);
		s.scale += a * (scale - s.scale);
		s.set = true;
	}

	double fs_ = 96000.0, hm_ = 0.999, block_ = 0.999, slow_ = 0.1;
	int every_ = 32, count_ = 0, n_[kN] = {1, 1};
	double sine_[kTable + 1] = {}, scale_[kN][kSteps + 1] = {};
	Voice v_[kN][kV];
};

} // namespace cm
