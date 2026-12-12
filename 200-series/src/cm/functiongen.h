// 281 QUAD FUNCTION: four attack / decay function generators, after Buchla's schematic of the 281A (notes:
// docs/281-quad-function.md). Each is an integrator fed a constant current by an exponential converter, so both slopes are straight
// lines between 0 and 10 V. TRANSIENT runs once per pulse, SUSTAINED holds at the top while the pulse lasts, CYCLIC repeats. With a
// quadrature switch on, A and B (or C and D) take turns a quarter cycle apart. Polyphonic: up to 16 voices per generator.
#pragma once

#include <algorithm>
#include <cmath>

#include "module.h"

namespace cm {

class FunctionGen281 : public Module {
public:
	// Jack and control numbers are what saved patches hold: never reorder or remove, only append (sdk/docs/CONTRACT.md 2).
	enum { kTrig = 0, kAtkCv = 4, kDecCv = 8, kPulse = 12, kOut = 16, kOrAB = 20, kOrCD = 21 };
	enum { cAtk = 0, cDec = 4, cMode = 8, cQuadAB = 12, cQuadCD = 13, cLevelB = 14, cLevelD = 15 };
	enum Mode { kSustain = 0, kTransient, kCycle }; // the lever's positions, bottom to top
	static constexpr int kN = 4, kV = Jack::kVoices;

	FunctionGen281()
	{
		for (const char *n : {"A TRIG", "B TRIG", "C TRIG", "D TRIG", "A ATTACK CV", "B ATTACK CV", "C ATTACK CV", "D ATTACK CV",
		                      "A DECAY CV", "B DECAY CV", "C DECAY CV", "D DECAY CV"}) addIn(n);
		for (const char *n : {"A PULSE", "B PULSE", "C PULSE", "D PULSE", "A OUT", "B OUT", "C OUT", "D OUT", "AB OUT", "CD OUT"}) addOut(n);
		for (const char *n : {"A ATTACK", "B ATTACK", "C ATTACK", "D ATTACK"}) addControl(n, 0.15); // about 5 ms
		for (const char *n : {"A DECAY", "B DECAY", "C DECAY", "D DECAY"}) addControl(n, 0.6);       // about 0.2 s
		for (const char *n : {"A MODE", "B MODE", "C MODE", "D MODE"}) addControl(n, kTransient, 3);
		for (const char *n : {"A-B QUAD", "C-D QUAD"}) addControl(n, 0, 2);
		for (const char *n : {"B LEVEL", "D LEVEL"}) addControl(n, 1.0); // B's share of AB OUT, D's of CD OUT
		addLamps({"A", "B", "C", "D"});
	}
	const char *type() const override { return "281 QUAD FUNCTION"; }
	int oversample() const override { return 0; }
	void prepare(double fs) override
	{
		fs_ = fs;
		pulseLen_ = std::max(1, (int)std::lround(0.002 * fs));
		every_ = std::max(1, (int)std::lround(fs / 4000.0)); // the rates: read far more often than a hand or an envelope moves them
		count_ = 0;
		for (auto &g : v_)
			for (Gen &s : g) s = Gen();
		for (int i = 0; i < kN; ++i) n_[i] = 1;
		for (int i = kPulse; i <= kOrCD; ++i) jacks[i].channels = 1;
	}
	void tick(const Bus &) override
	{
		const bool control = count_ == 0;
		if (++count_ >= every_) count_ = 0;
		for (int pair = 0; pair < 2; ++pair) {
			const int a = 2 * pair, b = a + 1;
			const bool quad = c(cQuadAB + pair) >= 0.5;
			if (control) {
				for (int i = a; i <= b; ++i) {
					const int n = std::max({1, jacks[kTrig + i].netChannels(), jacks[kAtkCv + i].netChannels(), jacks[kDecCv + i].netChannels()});
					voices(i, n);
				}
				if (quad) { // the two work voice by voice
					const int n = std::max(n_[a], n_[b]);
					voices(a, n);
					voices(b, n);
				}
				for (int i = a; i <= b; ++i)
					for (int k = 0; k < n_[i]; ++k) {
						v_[i][k].up = rate(c(cAtk + i), jacks[kAtkCv + i].readVoice(k));
						v_[i][k].down = rate(c(cDec + i), jacks[kDecCv + i].readVoice(k));
					}
			}
			for (int i = a; i <= b; ++i) {
				const int mode = std::clamp((int)std::lround(c(cMode + i)), 0, 2);
				for (int k = 0; k < n_[i]; ++k) {
					Gen &s = v_[i][k];
					const double in = jacks[kTrig + i].readVoice(k);
					const bool was = s.high;
					s.high = in > (was ? 0.7 : 1.5);
					if (s.high && !was && s.state != kRise && s.state != kTop) s.state = kRise;
					if (mode == kCycle && s.state == kRest) s.state = kRise;
					switch (s.state) {
					case kRise:
						s.y += s.up;
						if (s.y >= kPeak) {
							s.y = kPeak;
							s.state = kTop;
							if (quad && i == a) { // A at its peak starts B
								Gen &other = v_[b][k];
								if (other.state != kRise && other.state != kTop) other.state = kRise;
							}
						}
						break;
					case kTop: {
						bool hold = mode == kSustain && s.high;
						if (quad && i == a) hold = hold || v_[b][k].state == kRise;                                // A waits for B's peak
						if (quad && i == b) hold = hold || v_[a][k].state == kTop || v_[a][k].state == kFall;      // B waits for A's end
						if (!hold) s.state = kFall;
						break;
					}
					case kFall:
						s.y -= s.down;
						if (s.y <= 0.0) {
							s.y = 0.0;
							s.state = kRest;
							s.pulse = pulseLen_;
						}
						break;
					default: break;
					}
					jacks[kOut + i].setVoltage(k, s.y);
					jacks[kPulse + i].setVoltage(k, s.pulse > 0 ? kPulseV : 0.0);
					if (s.pulse > 0) --s.pulse;
				}
				jacks[kOut + i].channels = jacks[kPulse + i].channels = n_[i];
			}
			// the OR output: whichever is higher, the second through its knob
			const double level = std::clamp(c(cLevelB + pair), 0.0, 1.0);
			const int n = std::max(n_[a], n_[b]);
			Jack &out = jacks[kOrAB + pair];
			out.channels = n;
			for (int k = 0; k < n; ++k) {
				const double x = n_[a] == 1 ? v_[a][0].y : k < n_[a] ? v_[a][k].y : 0.0;
				const double y = n_[b] == 1 ? v_[b][0].y : k < n_[b] ? v_[b][k].y : 0.0;
				out.setVoltage(k, std::max(x, level * y));
			}
		}
	}
	unsigned lamps() const override
	{
		unsigned m = 0;
		for (int i = 0; i < kN; ++i)
			if (v_[i][0].y > 0.5) m |= 1u << i;
		return m;
	}

private:
	static constexpr double kPeak = 10.0, kPulseV = 10.0;
	enum State { kRest = 0, kRise, kTop, kFall };
	struct Gen {
		double y = 0, up = 0, down = 0;
		int state = kRest, pulse = 0;
		bool high = false;
	};

	void voices(int i, int n)
	{
		for (int k = n_[i]; k < n; ++k) v_[i][k] = Gen();
		n_[i] = n;
	}
	// Volts a tick for a knob and a control voltage. The voltage adds to the knob's wiper on equal resistors, and the knob spans 15 V,
	// so 15 V is the whole scale; the times between the printed marks (.001 .03 .3 10 s) are interpolated on a logarithm.
	double rate(double knob, double cv) const
	{
		static const double mark[4] = {-3.0, -1.52288, -0.52288, 1.0}; // log10 of the four printed times
		const double x = std::clamp(knob + cv / 15.0, -0.1, 1.15) * 3.0;
		const int i = std::clamp((int)std::floor(x), 0, 2);
		const double t = std::pow(10.0, mark[i] + (x - i) * (mark[i + 1] - mark[i]));
		return kPeak / (t * fs_);
	}

	double fs_ = 48000.0;
	int every_ = 12, count_ = 0, pulseLen_ = 96, n_[kN] = {1, 1, 1, 1};
	Gen v_[kN][kV];
};

} // namespace cm
