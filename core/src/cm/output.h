// OUTPUT: our own module: L, R and MONO inputs to the plugin's audio out; L feeds both sides while nothing is plugged into R.
// (The bottom row no longer shows MONO: it is kept for older patches.) 5 V is half of full scale at LEVEL's top;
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
	AudioSink *audioSink() override { return this; }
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
	int oversample() const override { return 0; }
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
		const double mono = jacks[kInMono].readSum();
		left = clip((jacks[kInL].readSum() + mono) * m_gain);
		right = clip(((jacks[kInR].plugged ? jacks[kInR] : jacks[kInL]).readSum() + mono) * m_gain); // (L alone: both sides)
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

// STRIP: the case's bottom row, after the 191J's: the output (L, R, MONO, LEVEL) and the keyboard bus on jacks. A cable into
// CV / GATE / TRIG IN takes that line of the bus over; the OUT jacks carry what is on the bus.
class StripModule : public OutputModule {
public:
	StripModule *strip() override { return this; }
	enum { kCvIn = 3, kGateIn, kTrigIn, kCvOut, kGateOut, kTrigOut };
	StripModule()
	{
		addIn("CV IN");
		addIn("GATE IN");
		addIn("TRIG IN");
		addOut("CV OUT");
		addOut("GATE OUT");
		addOut("TRIG OUT");
	}
	const char *type() const override { return "STRIP"; }
	Bus feed(Bus b) const
	{
		b.cv = jacks[kCvIn].read(b.cv);
		b.gate = jacks[kGateIn].read(b.gate);
		b.trig = jacks[kTrigIn].read(b.trig);
		return b;
	}
	void tick(const Bus &bus) override
	{
		OutputModule::tick(bus);
		jacks[kCvOut].out = bus.cv;
		jacks[kGateOut].out = bus.gate;
		jacks[kTrigOut].out = bus.trig;
	}
};

} // namespace cm
