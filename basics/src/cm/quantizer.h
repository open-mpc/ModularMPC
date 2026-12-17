// QUANTIZER: a pitch (1 V an octave) moved to the nearest note of a scale. Our own; Fundamental's quantizer has no scales.
// ROOT and SCALE choose the notes. With a cable in TRIG IN the note is
// chosen only when a trigger arrives (a sample and hold); without one it follows the input. CHANGE gives a pulse whenever the
// note changes. 0 V is a C in both of the rack's standards, so ROOT C is C whatever the keyboard's reference. Polyphonic.
#pragma once

#include <algorithm>
#include <cmath>

#include "module.h"

namespace cm {

class Quantizer : public Module {
public:
	// Jack and control numbers are what saved patches hold: never reorder or remove, only append (sdk/docs/CONTRACT.md 2).
	enum { kPitch, kTrig, kOut, kChange };
	enum { cScale, cRoot };
	static constexpr int kScales = 16;
	static constexpr int kV = Jack::kVoices;

	// the notes of each scale, as semitones above the root (bit n: n semitones up)
	static unsigned mask(int scale)
	{
		static const int steps[kScales][8] = {
			{0, 1, 2, 3, 4, 5, 6, 7},   // 0 chromatic: handled below
			{0, 2, 4, 5, 7, 9, 11, -1}, // major
			{0, 2, 3, 5, 7, 8, 10, -1}, // natural minor
			{0, 2, 3, 5, 7, 8, 11, -1}, // harmonic minor
			{0, 2, 3, 5, 7, 9, 11, -1}, // melodic minor
			{0, 2, 3, 5, 7, 9, 10, -1}, // dorian
			{0, 1, 3, 5, 7, 8, 10, -1}, // phrygian
			{0, 2, 4, 6, 7, 9, 11, -1}, // lydian
			{0, 2, 4, 5, 7, 9, 10, -1}, // mixolydian
			{0, 1, 3, 5, 6, 8, 10, -1}, // locrian
			{0, 2, 4, 7, 9, -1, -1, -1}, // major pentatonic
			{0, 3, 5, 7, 10, -1, -1, -1}, // minor pentatonic
			{0, 3, 5, 6, 7, 10, -1, -1}, // blues
			{0, 2, 4, 6, 8, 10, -1, -1}, // whole tone
			{0, 2, 3, 5, 6, 8, 9, 11},  // diminished (whole, half)
			{0, 7, -1, -1, -1, -1, -1, -1}, // root and fifth
		};
		scale = std::clamp(scale, 0, kScales - 1);
		if (scale == 0) return 0xFFFu;
		unsigned m = 0;
		for (int s : steps[scale])
			if (s >= 0) m |= 1u << s;
		return m;
	}

	Quantizer()
	{
		addIn("PITCH IN");
		addIn("TRIG IN");
		addOut("PITCH OUT");
		addOut("CHANGE");
		addControl("SCALE", 1, kScales); // major
		addControl("ROOT", 0, 12);
		addLamps({"CHROMATIC", "MAJOR", "MINOR", "HARM MINOR", "MEL MINOR", "DORIAN", "PHRYGIAN", "LYDIAN", "MIXOLYDIAN", "LOCRIAN",
		          "MAJOR PENT", "MINOR PENT", "BLUES", "WHOLE TONE", "DIMINISHED", "ROOT FIFTH"});
		through("PITCH IN", "PITCH OUT");
	}
	const char *type() const override { return "QUANTIZER"; }
	int oversample() const override { return 0; }

	void prepare(double fs) override
	{
		pulse_ = std::max(1, (int)std::lround(0.005 * fs));
		for (State &s : v_) s = State();
		n_ = 1;
		jacks[kOut].channels = jacks[kChange].channels = 1;
		lit_ = 0;
	}

	void tick(const Bus &) override
	{
		const Jack &in = jacks[kPitch], &trig = jacks[kTrig];
		Jack &out = jacks[kOut], &change = jacks[kChange];
		const int n = std::max(1, std::min(std::max(in.netChannels(), trig.netChannels()), kV));
		for (int k = n_; k < n; ++k) v_[k] = State();
		n_ = n;
		out.channels = change.channels = n;
		const int scale = std::clamp((int)std::lround(c(cScale)), 0, kScales - 1);
		const int root = std::clamp((int)std::lround(c(cRoot)), 0, 11);
		if (scale != builtScale_ || root != builtRoot_) { builtScale_ = scale; builtRoot_ = root; allowed_ = mask(scale); }
		const bool held = trig.plugged;
		for (int k = 0; k < n; ++k) {
			State &s = v_[k];
			bool sample = !held;
			if (held) {
				const double t = trig.readVoice(trig.netChannels() > 1 ? k : 0);
				const bool was = s.high;
				s.high = t > (was ? 0.7 : 1.5);
				sample = s.high && !was;
			}
			bool moved = false;
			if (sample) {
				const double x = in.readVoice(k) * 12.0; // semitones above C
				const int note = pick(x, root, s.note, s.set);
				moved = s.set && note != s.note;
				s.note = note;
				s.set = true;
			}
			if (moved) s.pulse = pulse_;
			out.setVoltage(k, s.note / 12.0);
			change.setVoltage(k, s.pulse > 0 ? 10.0 : 0.0);
			if (s.pulse > 0) --s.pulse;
		}
		lit_ = 1u << scale;
	}
	unsigned lamps() const override { return lit_; }

private:
	struct State {
		int note = 0, pulse = 0;
		bool set = false, high = false;
	};

	// The nearest note of the scale to x (semitones). The note held now stays unless another is clearly nearer: a pitch resting on the
	// boundary between two notes does not chatter.
	int pick(double x, int root, int now, bool have) const
	{
		const int base = (int)std::floor(x + 0.5);
		int best = base;
		double bd = 1e9;
		for (int d = -7; d <= 7; ++d) {
			const int cand = base + d;
			if (!(allowed_ >> (((cand - root) % 12 + 12) % 12) & 1u)) continue;
			const double e = std::fabs(x - cand);
			if (e < bd - 1e-9) { bd = e; best = cand; }
		}
		if (have && now != best && (allowed_ >> (((now - root) % 12 + 12) % 12) & 1u) && std::fabs(x - now) <= bd + 0.06) return now;
		return best;
	}

	int pulse_ = 240, n_ = 1, builtScale_ = -1, builtRoot_ = -1;
	unsigned allowed_ = 0xFFFu, lit_ = 0;
	State v_[kV];
};

} // namespace cm
