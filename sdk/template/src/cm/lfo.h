// LFO: a slow oscillator with a shape switch, a 1 V/oct rate input, a reset input and a lamp that flashes at each cycle.
// A model for a module that has a time base (it reads the sample rate in prepare()), a switch, a lamp and an edge input.
#pragma once

#include <algorithm>
#include <cmath>

#include "module.h"

namespace cm {

class Lfo : public Module {
public:
	enum { kRate, kReset, kOut, kUni }; // jacks, in this order for ever
	enum { cRate, cShape, cDepth };     // controls, in this order for ever

	Lfo()
	{
		addIn("RATE");   // 1 V/oct
		addIn("RESET");  // a rising edge restarts the cycle
		addOut("OUT");   // bipolar, +-5 V at full DEPTH
		addOut("UNI");   // unipolar, 0 .. +10 V
		addControl("RATE", 0.5);       // 0.05 .. 50 Hz, exponential
		addControl("SHAPE", 0, 3);     // TRI, SAW, SQR
		addControl("DEPTH", 1.0);
		addLamps({"RATE"});
	}
	const char *type() const override { return "LFO"; }
	int oversample() const override { return 0; }
	void prepare(double fs) override
	{
		m_fs = fs;
		m_phase = 0;
		m_resetHigh = false;
		m_flash = Flash();
	}
	void tick(const Bus &) override
	{
		const double hz = std::clamp(0.05 * std::pow(1000.0, c(cRate)) * std::exp2(jacks[kRate].read(0)), 0.0, 200.0); // 0.05 .. 50 Hz knob, 1 V/oct on top
		m_phase += hz / m_fs;
		const bool reset = jacks[kReset].read(0) > 1.5; // (a gate or a trigger; above 1.5 V counts as high)
		if (reset && !m_resetHigh) m_phase = 0;
		m_resetHigh = reset;
		bool wrapped = false;
		if (m_phase >= 1) {
			m_phase -= std::floor(m_phase);
			wrapped = true;
		}
		double v; // -1 .. +1
		switch (int(c(cShape) + 0.5)) {
		case 0: v = m_phase < 0.5 ? 4 * m_phase - 1 : 3 - 4 * m_phase; break;
		case 1: v = 2 * m_phase - 1; break;
		default: v = m_phase < 0.5 ? 1 : -1; break;
		}
		jacks[kOut].out = 5 * c(cDepth) * v;
		jacks[kUni].out = 5 * c(cDepth) * (v + 1);
		m_flash.tick(wrapped, m_fs);
	}
	unsigned lamps() const override { return m_flash.lit() ? 1u : 0u; }

private:
	double m_fs = 96000, m_phase = 0;
	bool m_resetHigh = false;
	Flash m_flash;
};

} // namespace cm
