// 284 QUAD ENVELOPE: four voltage-controlled envelope generators, after Buchla's schematic of the 284 (B2840; notes:
// docs/284-quad-envelope.md). A pulse starts DELAY, then ATTACK, then DURATION, then DECAY; with SUSTAIN on, the duration is replaced
// by the length of the pulse. A bipolar CONTROL knob sends the channel's control voltage to all four times at once, longer with a
// positive voltage. Constant currents into capacitors, so attack and decay are straight lines between 0 and 10 V. Polyphonic.
#pragma once

#include <algorithm>
#include <cmath>

#include "module.h"

namespace cm {

class Envelope284 : public Module {
public:
	// Jack and control numbers are what saved patches hold: never reorder or remove, only append (sdk/docs/CONTRACT.md 2).
	enum { kPulse = 0, kCv = 4, kOut = 8, kPulseOut = 12 };
	enum { cControl = 0, cDelay = 4, cAttack = 8, cDuration = 12, cDecay = 16, cSustain = 20 };
	static constexpr int kN = 4, kV = Jack::kVoices;

	Envelope284()
	{
		for (const char *n : {"1 PULSE IN", "2 PULSE IN", "3 PULSE IN", "4 PULSE IN", "1 CONTROL IN", "2 CONTROL IN", "3 CONTROL IN", "4 CONTROL IN"}) addIn(n);
		for (const char *n : {"1 OUT", "2 OUT", "3 OUT", "4 OUT", "1 PULSE", "2 PULSE", "3 PULSE", "4 PULSE"}) addOut(n);
		for (const char *n : {"1 CONTROL", "2 CONTROL", "3 CONTROL", "4 CONTROL"}) addControl(n, 0.5); // the middle is nothing
		for (const char *n : {"1 DELAY", "2 DELAY", "3 DELAY", "4 DELAY"}) addControl(n, 0.0);
		for (const char *n : {"1 ATTACK", "2 ATTACK", "3 ATTACK", "4 ATTACK"}) addControl(n, 0.15);
		for (const char *n : {"1 DURATION", "2 DURATION", "3 DURATION", "4 DURATION"}) addControl(n, 0.25);
		for (const char *n : {"1 DECAY", "2 DECAY", "3 DECAY", "4 DECAY"}) addControl(n, 0.6);
		for (const char *n : {"1 SUSTAIN", "2 SUSTAIN", "3 SUSTAIN", "4 SUSTAIN"}) addControl(n, 1, 2);
		addLamps({"1", "2", "3", "4"});
	}
	const char *type() const override { return "284 QUAD ENVELOPE"; }
	int oversample() const override { return 0; }
	void prepare(double fs) override
	{
		fs_ = fs;
		every_ = std::max(1, (int)std::lround(fs / 3000.0));
		pulseLen_ = std::max(1, (int)std::lround(0.002 * fs));
		count_ = 0;
		for (auto &g : v_)
			for (Gen &s : g) s = Gen();
		for (int i = 0; i < kN; ++i) n_[i] = 1;
		for (int i = kOut; i < kPulseOut + kN; ++i) jacks[i].channels = 1;
	}
	void tick(const Bus &) override
	{
		const bool control = count_ == 0;
		if (++count_ >= every_) count_ = 0;
		for (int i = 0; i < kN; ++i) {
			if (control) {
				const int n = std::max({1, jacks[kPulse + i].netChannels(), jacks[kCv + i].netChannels()});
				for (int k = n_[i]; k < n; ++k) v_[i][k] = Gen();
				n_[i] = n;
				const double amt = 2.0 * c(cControl + i) - 1.0;
				for (int k = 0; k < n; ++k) {
					const double bias = amt * jacks[kCv + i].readVoice(k) / 15.0;
					Gen &s = v_[i][k];
					s.delay = 1.0 / (seconds(c(cDelay + i) + bias) * fs_);
					s.up = kPeak / (seconds(c(cAttack + i) + bias) * fs_);
					s.hold = 1.0 / (seconds(c(cDuration + i) + bias) * fs_);
					s.down = kPeak / (seconds(c(cDecay + i) + bias) * fs_);
				}
			}
			const bool sustain = c(cSustain + i) >= 0.5;
			Jack &out = jacks[kOut + i], &end = jacks[kPulseOut + i];
			out.channels = end.channels = n_[i];
			for (int k = 0; k < n_[i]; ++k) {
				Gen &s = v_[i][k];
				const double in = jacks[kPulse + i].readVoice(k);
				const bool was = s.high;
				s.high = in > (was ? 0.7 : 1.5);
				if (s.high && !was) { // a new pulse starts the cycle again, from wherever the voltage is
					s.state = kDelay;
					s.t = 0.0;
				}
				switch (s.state) {
				case kDelay:
					s.t += s.delay;
					if (s.t >= 1.0) s.state = kRise;
					break;
				case kRise:
					s.y += s.up;
					if (s.y >= kPeak) {
						s.y = kPeak;
						s.state = kHold;
						s.t = 0.0;
					}
					break;
				case kHold:
					if (sustain) {
						if (!s.high) s.state = kFall;
					} else if ((s.t += s.hold) >= 1.0) {
						s.state = kFall;
					}
					break;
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
				out.setVoltage(k, s.y);
				end.setVoltage(k, s.pulse > 0 ? kPulseV : 0.0);
				if (s.pulse > 0) --s.pulse;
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
	enum State { kRest = 0, kDelay, kRise, kHold, kFall };
	struct Gen {
		double y = 0, t = 0, delay = 0, up = 0, hold = 0, down = 0;
		int state = kRest, pulse = 0;
		bool high = false;
	};
	// A time for a knob and a control voltage: the panel's marks (.002 .025 .5 10 s) a third of the travel apart, on a logarithm. The
	// voltage adds to the knob at 15 V for the whole travel, and goes on past the last mark (10 V on the longest: about 15 minutes).
	static double seconds(double x)
	{
		static const double mark[4] = {-2.69897, -1.60206, -0.30103, 1.0}; // log10 of the four printed times
		const double p = std::clamp(x, -0.1, 1.67) * 3.0;
		const int i = std::clamp((int)std::floor(p), 0, 2);
		return std::pow(10.0, mark[i] + (p - i) * (mark[i + 1] - mark[i]));
	}

	double fs_ = 48000.0;
	int every_ = 16, count_ = 0, pulseLen_ = 96, n_[kN] = {1, 1, 1, 1};
	Gen v_[kN][kV];
};

} // namespace cm
