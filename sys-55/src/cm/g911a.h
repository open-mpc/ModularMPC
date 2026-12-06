// 911A: the dual trigger delay (fig. 18; docs/circuit.md). Two delays of a trigger on its way to an envelope generator.
// A gate into TRIG IN starts a delay; when it runs out, TRIG OUT goes high and stays high until the gate in ends (a gate that ends
// first gives nothing). COUPLING: OFF, the two are independent; PARALLEL, TRIG IN 1 starts both; SERIES, TRIG IN 1 starts the first
// and the first's output starts the second, so their times add. Delay 2 ms .. 10 s, 1 s at mid travel (as measured on a 911-A
// calibrated to the manual: modularsynthesis.com).
#pragma once

#include <algorithm>
#include <cmath>

#include "module.h"

namespace cm {

class G911A : public Module {
public:
	enum { kIn1, kIn2, kOut1, kOut2 };
	enum { cDelay1, cDelay2, cCoupling };
	enum { kOff, kParallel, kSeries };
	static constexpr double kHigh = 5.0, kLow = 0.0, kOn = 2.0;

	G911A()
	{
		addIn("TRIG IN 1");
		addIn("TRIG IN 2");
		addOut("TRIG OUT 1");
		addOut("TRIG OUT 2");
		addControl("DELAY 1", 0.3);
		addControl("DELAY 2", 0.3);
		addControl("COUPLING", kOff, 3);
	}
	const char *type() const override { return "911A"; }
	void prepare(double fs) override
	{
		m_fs = fs;
		for (Unit &u : m_u) u = Unit();
	}
	// the pot's law: 2 ms at 0, 1 s at the middle, 10 s at the top
	static double seconds(double knob) { return 0.002 * std::pow(5000.0, std::pow(std::clamp(knob, 0.0, 1.0), 0.4547)); }

	void tick(const Bus &) override
	{
		const int mode = int(c(cCoupling));
		const bool in1 = jacks[kIn1].read() > kOn;
		const bool in2 = mode == kOff ? jacks[kIn2].read() > kOn : mode == kParallel ? in1 : m_u[0].out;
		m_u[0].tick(in1, seconds(c(cDelay1)) * m_fs);
		m_u[1].tick(in2, seconds(c(cDelay2)) * m_fs);
		jacks[kOut1].out = m_u[0].out ? kHigh : kLow;
		jacks[kOut2].out = m_u[1].out ? kHigh : kLow;
	}

private:
	struct Unit {
		bool high = false, out = false;
		double left = 0;
		void tick(bool in, double samples)
		{
			if (in && !high) left = samples; // a new trigger: the delay starts
			high = in;
			if (!in) { out = false; return; }
			if (left > 0) left -= 1;
			out = left <= 0;
		}
	};
	double m_fs = 96000;
	Unit m_u[2];
};

} // namespace cm
