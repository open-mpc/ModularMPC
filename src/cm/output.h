// OUTPUT: our own module: L, R and MONO inputs to the plugin's audio out. 5 V is half of full scale at LEVEL's top;
// a soft limit above 0.8 of full scale, with a lamp. Not circuit-modelled.
#pragma once

#include <cmath>

#include "module.h"

namespace cm {

// A module whose signal reaches the plugin's audio output.
struct AudioSink {
	virtual ~AudioSink() = default;
	double left = 0, right = 0, limit = 0;
};

class OutputModule : public Module, public AudioSink {
public:
	enum { kInL, kInR, kInMono };
	enum { cLevel };

	OutputModule()
	{
		addIn("L");
		addIn("R");
		addIn("MONO");
		addControl("LEVEL", 0.9);
	}
	const char *type() const override { return "OUTPUT"; }
	void prepare(double fs) override
	{
		m_smooth = 1 - std::exp(-1 / (0.01 * fs));
		m_gain = -1;
		left = right = limit = 0;
	}
	void tick(const Bus &) override
	{
		const double want = audioTaper(c(cLevel)) / 10.0;
		m_gain = m_gain < 0 ? want : m_gain + m_smooth * (want - m_gain);
		const double mono = jacks[kInMono].read();
		left = clip((jacks[kInL].read() + mono) * m_gain);
		right = clip((jacks[kInR].read() + mono) * m_gain);
		limit *= 0.9999;
	}

private:
	double clip(double x)
	{
		const double a = std::fabs(x);
		if (a <= 0.8)
			return x;
		limit = 1;
		return std::copysign(0.8 + 0.2 * std::tanh((a - 0.8) / 0.2), x);
	}
	double m_gain = -1, m_smooth = 1;
};

} // namespace cm
