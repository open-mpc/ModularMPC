// The 110's VCO (docs/circuit.md): a uA726 exponential converter charging an integrator whose saw runs 0..5 V and is reset by a
// comparator at 5 V; the output stages derive the three waves from that saw:
//   saw    IC5B: 5 - 2 s (falls, +-5 V)
//   pulse  IC5A: a comparator on the saw against the PW current, clamped by D2: -0.6 / +9.4 V
//   tri    Q4 / Q5 fold the saw (slopes -0.657 and +0.758 per volt, as their resistors set), IC3B scales it: +-5 V
// Band limiting: 2-point polyBLEP at steps, polyBLAMP at the triangle's corners; the output is one sample late.
#pragma once

#include <algorithm>
#include <cmath>

namespace cm {

class Vco110 {
public:
	struct Waves {
		double tri = 0, saw = 0, pulse = 0;
	};

	static constexpr double kSawPk = 5.0;                    // the core saw's top (R25 / R26 on +10 V)
	static constexpr double kHigh = 9.4, kLow = -0.6;        // pulse: R51 / R52 from the op amp's high; D2
	static constexpr double kFoldDown = 0.657, kFoldUp = 0.758; // the fold's two slopes at Q5's collector
	static constexpr double kFoldAt = kFoldUp / (kFoldDown + kFoldUp); // phase of the fold (53.6 %)

	void reset(double phase = 0)
	{
		m_p = phase;
		m_duty = 0.5;
		m_high = m_p < m_duty;
		m_held = naive();
		m_next = Waves();
	}

	// dt: cycles per sample; duty: the pulse's high fraction.
	Waves tick(double dt, double duty)
	{
		dt = std::clamp(dt, 0.0, 0.45);
		duty = std::clamp(duty, 0.0, 1.0);
		const double p0 = m_p, d0 = m_duty;
		double p1 = p0 + dt;
		const double slopeUp = 10.0 / kFoldAt * dt, slopeDown = -10.0 / (1 - kFoldAt) * dt; // triangle, V per sample
		if (p0 < kFoldAt && p1 >= kFoldAt)
			blamp(m_held.tri, m_next.tri, (kFoldAt - p0) / dt, slopeDown - slopeUp);
		if (p1 >= 1.0) {
			const double tw = (1.0 - p0) / dt;
			const double dw = d0 + (duty - d0) * tw;
			comparator(p0 - d0, 1.0 - dw, 0.0, tw);
			// the reset: saw jumps back, the triangle turns, the comparator sees phase 0
			blep(m_held.saw, m_next.saw, tw, 10.0);
			blamp(m_held.tri, m_next.tri, tw, slopeUp - slopeDown);
			if (!m_high && dw > 0)
				flip(true, tw);
			p1 -= 1.0;
			comparator(-dw, p1 - duty, tw, 1.0);   // (dt <= 0.45: the fold cannot follow in the same sample)
		} else {
			comparator(p0 - d0, p1 - duty, 0.0, 1.0);
		}
		m_p = p1;
		m_duty = duty;
		const Waves out = m_held;
		const Waves n = naive();
		m_held = {n.tri + m_next.tri, n.saw + m_next.saw, n.pulse + m_next.pulse};
		m_next = Waves();
		return out;
	}

private:
	Waves naive() const
	{
		Waves w;
		w.saw = 5.0 - 10.0 * m_p;
		w.tri = m_p < kFoldAt ? -5.0 + 10.0 * m_p / kFoldAt : 5.0 - 10.0 * (m_p - kFoldAt) / (1 - kFoldAt);
		w.pulse = m_high ? kHigh : kLow;
		return w;
	}
	static void blep(double &held, double &next, double te, double h)
	{
		const double a = 1 - te, b = te;
		held += h * a * a * 0.5;
		next -= h * b * b * 0.5;
	}
	static void blamp(double &held, double &next, double te, double ds)
	{
		const double a = 1 - te, b = te;
		held += ds * a * a * a / 6;
		next += ds * b * b * b / 6;
	}
	void flip(bool high, double te)
	{
		m_high = high;
		blep(m_held.pulse, m_next.pulse, te, high ? kHigh - kLow : kLow - kHigh);
	}
	// phase - duty runs from g0 to g1 over [t0, t1]: the pulse is high while it is below 0
	void comparator(double g0, double g1, double t0, double t1)
	{
		const bool high = g1 < 0;
		if (high == m_high)
			return;
		const double f = g0 != g1 ? std::clamp(g0 / (g0 - g1), 0.0, 1.0) : 0.5;
		flip(high, t0 + (t1 - t0) * f);
	}

	double m_p = 0, m_duty = 0.5;
	bool m_high = true;
	Waves m_held, m_next;
};

} // namespace cm
