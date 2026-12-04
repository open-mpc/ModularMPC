// The VCO of the 110 and 112 (docs/circuit.md): a uA726 exponential converter charging an integrator whose saw runs 0..5 V and is
// reset by a comparator at 5 V; the output stages derive the three waves from that saw:
//   saw    IC5B: 5 - 2 s (falls, +-5 V)
//   pulse  IC5A: a comparator on the saw against the PW current, clamped by D2: -0.6 / +9.4 V
//   tri    Q4 / Q5 fold the saw (slopes -0.657 and +0.758 per volt, as their resistors set), IC3B scales it: +-5 V
// Sync (112) pulls the reset comparator's reference down: to ground (STRONG) or through 15k to 3.75 V (WEAK), so the saw
// resets if it is already above that.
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
	static constexpr double kSyncStrong = 0.02, kSyncWeak = 3.75 / 5.0; // the lowest phase a sync pulse resets

	void reset(double phase = 0)
	{
		m_p = phase;
		m_duty = 0.5;
		m_high = m_p < m_duty;
		m_held = naive();
		m_next = Waves();
	}

	// dt: cycles per sample; duty: the pulse's high fraction; syncAt: a sync pulse within this sample (0..1), or < 0.
	Waves tick(double dt, double duty, double syncAt = -1, double syncMin = kSyncStrong)
	{
		dt = std::clamp(dt, 0.0, 0.45);
		duty = std::clamp(duty, 0.0, 1.0);
		const double d0 = m_duty;
		double t = 0;
		if (syncAt >= 0 && syncAt <= 1) {
			advance(t, syncAt, dt, d0, duty);
			if (m_p >= syncMin)
				restart(syncAt, dt, d0 + (duty - d0) * syncAt);
			t = syncAt;
		}
		advance(t, 1.0, dt, d0, duty);
		m_duty = duty;
		const Waves out = m_held;
		const Waves n = naive();
		m_held = {n.tri + m_next.tri, n.saw + m_next.saw, n.pulse + m_next.pulse};
		m_next = Waves();
		return out;
	}

private:
	static double triAt(double p) { return p < kFoldAt ? -5.0 + 10.0 * p / kFoldAt : 5.0 - 10.0 * (p - kFoldAt) / (1 - kFoldAt); }
	Waves naive() const { return {triAt(m_p), 5.0 - 10.0 * m_p, m_high ? kHigh : kLow}; }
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
	// the capacitor is discharged at time te: saw and triangle jump to their starts, the comparator sees phase 0
	void restart(double te, double dt, double duty)
	{
		const double up = 10.0 / kFoldAt * dt, down = -10.0 / (1 - kFoldAt) * dt; // the triangle, V per sample
		blep(m_held.saw, m_next.saw, te, 10.0 * m_p);
		blep(m_held.tri, m_next.tri, te, -5.0 - triAt(m_p));
		if (m_p >= kFoldAt)
			blamp(m_held.tri, m_next.tri, te, up - down);
		m_p = 0;
		if (!m_high && duty > 0)
			flip(true, te);
	}
	// run the integrator from time t0 to t1 of this sample (dt <= 0.45: at most one reset, and no fold right after it)
	void advance(double t0, double t1, double dt, double d0, double d1)
	{
		const double p0 = m_p, p1 = p0 + dt * (t1 - t0);
		const double da = d0 + (d1 - d0) * t0, db = d0 + (d1 - d0) * t1;
		const double up = 10.0 / kFoldAt * dt, down = -10.0 / (1 - kFoldAt) * dt;
		if (p0 < kFoldAt && p1 >= kFoldAt)
			blamp(m_held.tri, m_next.tri, t0 + (kFoldAt - p0) / dt, down - up);
		if (p1 >= 1.0) {
			const double tw = t0 + (1.0 - p0) / dt, dw = d0 + (d1 - d0) * tw;
			comparator(p0 - da, 1.0 - dw, t0, tw);
			blep(m_held.saw, m_next.saw, tw, 10.0);
			blamp(m_held.tri, m_next.tri, tw, up - down);
			if (!m_high && dw > 0)
				flip(true, tw);
			m_p = p1 - 1.0;
			comparator(-dw, m_p - db, tw, t1);
		} else {
			comparator(p0 - da, p1 - db, t0, t1);
			m_p = p1;
		}
	}

	double m_p = 0, m_duty = 0.5;
	bool m_high = true;
	Waves m_held, m_next;
};

// The summing side shared by the 110 and 112: volts per octave currents and RANGE / PITCH to cycles per second, cached.
class VcoPitch {
public:
	static constexpr double kC8 = 65.406; // Hz at 8' with 0 V (1 V = 130.8 Hz, the adjustment's reference)
	void reset() { m_oct = 1e9; }
	// modCurrent: into the converter's summing node (10 uA = 1 octave); range: 0..4 = 32'..2'; pitch: the knob 0..1
	double hz(double modCurrent, int range, double pitch)
	{
		const double i = (2 * pitch - 1) * 15.0 / 2.2e6; // VR3 across the rails into R3 2.2M
		const double oct = double(range - 2) + (modCurrent + i) / 10e-6;
		if (std::fabs(oct - m_oct) > 1e-6) {
			m_oct = oct;
			m_hz = std::clamp(kC8 * std::exp2(std::clamp(oct, -20.0, 20.0)), 0.5, 30000.0);
		}
		return m_hz;
	}

private:
	double m_oct = 1e9, m_hz = 0;
};

} // namespace cm
