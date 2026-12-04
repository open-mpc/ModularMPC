// Module 165: dual portamento controller (165/173/174 Service Notes p.2-4; docs/circuit.md). Not an RC lag: a comparator sees which
// way CV OUT must go and an OTA integrator (BA662 into C5 0.1 uF) ramps at a set rate, so the glide is linear. The rate comes from
// INITIAL or MPX (100k A each, through an exponential converter), picked by MPX IN (a gate above 3.5 V selects MPX; lamps), and is
// divided by PORTAMENTO CV IN (the 1/x divider: a higher voltage, a slower glide). The adjustment defines the time as 0 -> +5 V:
// 2 ms .. 5 s (spec). CV IN is normalled to the keyboard bus. EFFECT OFF passes CV IN straight through.
#pragma once

#include <deque>
#include <string>

#include "module.h"
#include "parts.h"

namespace cm {

class Module165 : public Module {
public:
	enum { kCvIn, kCvOut, kPortaCv, kMpx, kJacks };
	enum { cOn, cInitial, cMpx, kControls };
	static int jackB(int j) { return kJacks + j; }
	static int controlB(int c) { return kControls + c; }

	static constexpr double kShort = 0.002, kLong = 5.0; // seconds for 5 V

	Module165()
	{
		for (const char *ch : {"CH-1 ", "CH-2 "}) {
			const std::string p = ch;
			name(p + "CV IN", false);
			name(p + "CV OUT", true);
			name(p + "PORTAMENTO CV IN", false);
			name(p + "MPX IN", false);
		}
		for (const char *ch : {"CH-1 ", "CH-2 "}) {
			const std::string p = ch;
			control(p + "EFFECT", 1, 2);
			control(p + "INITIAL", 0.4, 0);
			control(p + "MPX", 0.7, 0);
		}
	}
	const char *type() const override { return "165"; }

	void prepare(double fs) override
	{
		m_fs = fs;
		m_out[0] = m_out[1] = 0;
		m_first = true;
	}

	void tick(const Bus &bus) override
	{
		for (int ch = 0; ch < 2; ++ch) {
			const int j = ch * kJacks, k = ch * kControls;
			const double in = jacks[size_t(j + kCvIn)].read(bus.cv);
			if (m_first)
				m_out[ch] = in;
			if (c(k + cOn) < 0.5) {
				m_out[ch] = in;
			} else {
				const bool mpx = jacks[size_t(j + kMpx)].read() > 3.5;
				const double slider = c(k + (mpx ? cMpx : cInitial));
				double t = kShort * std::pow(kLong / kShort, slider); // the slider's top is LONG
				const Jack &pc = jacks[size_t(j + kPortaCv)];
				if (pc.plugged)
					t *= std::clamp(pc.read(), 0.05, 12.0) / 5.0; // 5 V leaves the time as set (assumed)
				const double step = 5.0 / (t * m_fs);
				const double d = in - m_out[ch];
				m_out[ch] += std::clamp(d, -step, step);
			}
			jacks[size_t(j + kCvOut)].out = m_out[ch];
		}
		m_first = false;
	}

private:
	void name(const std::string &n, bool out)
	{
		m_names.push_back(n);
		if (out)
			addOut(m_names.back().c_str());
		else
			addIn(m_names.back().c_str());
	}
	void control(const std::string &n, double v, int steps)
	{
		m_names.push_back(n);
		addControl(m_names.back().c_str(), v, steps);
	}
	std::deque<std::string> m_names;
	double m_fs = 96000, m_out[2] = {};
	bool m_first = true;
};

} // namespace cm
