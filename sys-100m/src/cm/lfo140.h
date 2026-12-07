// The LFO of the 140 and 150 (Service Notes p.8 / p.9, the same circuit; docs/circuit.md): the triangle core's frequency from the
// summing currents (1 V/oct), the sine by two diodes, the delayed fade-in and the key trigger.
#pragma once

#include <algorithm>
#include <cmath>

#include "fastmath.h"
#include "module.h"

namespace cm {

class Lfo140 {
public:
	enum { kSine, kTriangle, kSquare, kRampUp, kSawDown }; // WAVEFORM
	static constexpr double kThreshold = 3.25;             // the bus gate
	static constexpr double kTopHz = 30.0;                 // FREQ at 10 on H (the adjustment)

	void prepare(double fs)
	{
		m_fs = fs;
		m_phase = 0.25; // the triangle at 0, rising
		m_fade = 1;
		m_gate = false;
		m_cur = 1e9;
		m_sine = 0;
		m_delay = -1;
		m_c5 = 1 - std::exp(-1 / (100e3 * 47e-9 * fs)); // C5 across R85
	}

	// range: 0 L, 1 M, 2 H; cvVolts: FREQ CV IN; full: OUTPUT LEVEL x1
	double tick(bool gate, int range, double freq, double cvVolts, int wave, double delay, bool full, bool keyTrig)
	{
		if (gate && !m_gate) {
			if (keyTrig)
				m_phase = 0.25;
			m_fade = 0;
		}
		m_gate = gate;
		const double iRange = range == 2 ? 15.0 / 270e3 : range == 1 ? 15.0 / 470e3 : 0.0;
		const double i = iRange + potCurrent(15.0, freq, 100e3, 390e3) + cvVolts / 100e3;
		if (std::fabs(i - m_cur) > 1e-11) {
			m_cur = i;
			const double oct = (i - 15.0 / 270e3 - 15.0 / 390e3) / 10e-6;
			m_hz = kTopHz * std::exp2(std::clamp(oct, -14.0, 8.0));
		}
		m_phase += m_hz / m_fs;
		m_phase -= std::floor(m_phase);
		const double p = m_phase;
		const double tri = p < 0.5 ? 4 * p - 1 : 3 - 4 * p; // -1 .. 1, at 0 and rising at p = 0.25
		double v = 0;
		switch (wave) {
		case kSine: { // IC6A: gain 11, falling to 1 above C5's corner
			const double x = shape(tri);
			m_sine += m_c5 * (x - m_sine);
			v = 5 * (x + 10 * m_sine) / 11;
			break;
		}
		case kTriangle: v = 5 * tri; break;
		case kSquare: v = (p >= 0.25 && p < 0.75) ? 10 : 0; break;
		case kRampUp: v = 10 * (p >= 0.25 ? p - 0.25 : p + 0.75); break;
		default: v = 10 - 10 * (p >= 0.25 ? p - 0.25 : p + 0.75); break;
		}
		// DELAY: C7 recharges through the pot after a key; the level follows it through Q30 (law assumed: half at "7 s" at 10)
		if (delay != m_delay) {
			m_delay = delay;
			m_kf = m_delay <= 0.001 ? 1.0 : 1 - std::exp(-1 / (audioTaper(m_delay) * 2e6 * 4.7e-6 * m_fs));
		}
		m_fade += m_kf * (1 - m_fade);
		return v * std::clamp((m_fade - 0.35) / 0.36, 0.0, 1.0) * (full ? 1.0 : 5.6 / 52.6);
	}

	double hz() const { return m_hz; }
	bool lamp() const { return m_phase >= 0.25 && m_phase < 0.75; } // the core's positive half

private:
	// D17 / D18 on the triangle through R82 47k / R83 3.3k, scaled to +-1 at the peaks
	static double diode(double th)
	{
		constexpr double r = 47e3 * 3.3e3 / 50.3e3, is = 2.52e-9, nvt = 1.752 * 0.025693;
		double v = std::clamp(th, -0.5, 0.5);
		for (int k = 0; k < 20; ++k) {
			const double e = fastExp(v / nvt);
			const double s = (v + r * is * (e - 1 / e) - th) / (1 + r * is * (e + 1 / e) / nvt);
			v -= std::clamp(s, -0.05, 0.05);
			if (std::fabs(s) < 1e-7)
				break;
		}
		return v;
	}
	static double shape(double tri)
	{
		constexpr double peak = 9.2 * 3.3 / 50.3; // the core's +-9.2 V (R89 / R90) at the divider
		static const double top = diode(peak);
		return diode(tri * peak) / top;
	}

	double m_fs = 96000, m_phase = 0.25, m_fade = 1, m_cur = 1e9, m_hz = 1, m_sine = 0, m_c5 = 1, m_delay = -1, m_kf = 1;
	bool m_gate = false;
};

} // namespace cm
