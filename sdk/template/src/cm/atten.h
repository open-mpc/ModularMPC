// ATTEN: an attenuverter with an offset. The smallest useful module, and the model for a polyphonic one: it makes as many voices
// as its input carries (a cable holds up to 16) and a patched cable's voices each get the same gain and offset.
//   IN x GAIN + OFFSET -> OUT;  the same inverted -> INV.   GAIN is -1 .. +1 (the knob's middle is 0), OFFSET -5 .. +5 V.
#pragma once

#include <algorithm>

#include "module.h"

namespace cm {

class Atten : public Module {
public:
	// The jack and control numbers are what saved patches hold: never reorder or remove, only append (sdk/docs/CONTRACT.md 2).
	enum { kIn, kOut, kInv };
	enum { cGain, cOffset };

	Atten()
	{
		addIn("IN");
		addOut("OUT");
		addOut("INV");
		addControl("GAIN", 1.0);   // unity when a patch is new: the knob at the top
		addControl("OFFSET", 0.5); // 0 V: the knob's middle
	}
	const char *type() const override { return "ATTEN"; }
	int oversample() const override { return 0; } // no say: it does nothing a lower rate would hurt
	void prepare(double) override
	{
		jacks[kOut].channels = jacks[kInv].channels = 1;
	}
	void tick(const Bus &) override
	{
		const double gain = (c(cGain) - 0.5) * 2, offset = (c(cOffset) - 0.5) * 10;
		const int n = std::max(1, jacks[kIn].netChannels());
		jacks[kOut].channels = jacks[kInv].channels = n;
		for (int v = 0; v < n; ++v) {
			const double x = std::clamp(jacks[kIn].readVoice(v) * gain + offset, -15.0, 15.0); // (every output stays inside +-15 V)
			jacks[kOut].setVoltage(v, x);
			jacks[kInv].setVoltage(v, -x);
		}
	}
};

} // namespace cm
