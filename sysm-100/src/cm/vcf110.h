// The 110's VCF (docs/circuit.md): four BA662 OTA integrators on 470 pF with JFET followers. Each stage's inverting input is a
// resistor node (previous stage and own output into 560), so all four poles are equal and every stage inverts; the outer stages
// gain 68/33. Resonance: the output (through C9) into R140 10k and the RES pot, its wiper clamped by D10 / D11 and R139 10k, then
// R94 6.8k / R71 560 into the first stage's non-inverting input.
//
// Solved per sample: trapezoidal integration of the four capacitor voltages, Newton on the whole loop (the Jacobian is a ring,
// so each iteration is O(1)), retried in shorter steps when it does not converge.
#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>

#include "fastmath.h"
#include "module.h"

namespace cm {

constexpr double par(double a, double b) { return a * b / (a + b); }

class Vcf110 {
public:
	static constexpr double kVt = 0.025693;
	static constexpr double kC = 470e-12; // C4..C7, polystyrene
	// the inverting input nodes: Rin || Rfb || 560
	static constexpr double kRp1 = par(par(560.0, 33e3), 68e3); // stages 1 and 4 (33k in)
	static constexpr double kRp2 = par(par(560.0, 68e3), 68e3); // stages 2 and 3
	static constexpr double kA1 = kRp1 / 33e3, kB1 = kRp1 / 68e3;
	static constexpr double kA2 = kRp2 / 68e3, kB2 = kRp2 / 68e3;
	static constexpr double kPlus = 560.0 / (6800.0 + 560.0); // wiper to pin 3
	// the resonance network
	static constexpr double kPot = 100e3, kR66 = 100.0, kR140 = 10e3, kR139 = 10e3, kRfeed = 6800.0 + 560.0;
	static constexpr double kDiodeIs = 2.52e-9, kDiodeN = 1.752; // 1S2473
	static constexpr double kRail = 13.5;                         // the followers on +-15 V

	uint64_t retries = 0, failures = 0;

	void prepare(double fs)
	{
		m_t = 1.0 / fs;
		m_fs = fs;
		m_hp = std::exp(-2 * M_PI * 1.1 * m_t); // C9 (10 uF) into the resonance pot and the VCA input
		reset();
		setResonance(m_res);
	}
	void reset()
	{
		for (int i = 0; i < 4; ++i)
			m_v[i] = m_f[i] = 0;
		m_dc = m_w = 0;
		m_hz = -1;
		m_seed = 0x2545F491u;
	}

	// res: the RES slider 0..1
	void setResonance(double res)
	{
		m_res = res;
		const double a = reverseAudioTaper(res);
		const double rt = kR140 + (1 - a) * kPot, rb = a * kPot + kR66, rl = par(kR139, kRfeed);
		m_gt = 1 / rt;
		m_rth = 1 / (1 / rt + 1 / rb + 1 / rl);
	}

	// in: IC7A's output (V); hz: the cutoff. Returns the last follower's output after C9.
	double tick(double in, double hz)
	{
		hz = std::clamp(hz, 1.0, 0.45 * m_fs);
		if (std::fabs(hz - m_hz) > 1e-4 * hz) {
			m_hz = hz;
			// small-signal pole of one stage: w = I / (2 Vt) beta / C; prewarped for the trapezoidal rule
			m_k = 2 / m_t * std::tan(M_PI * hz * m_t) * 2 * kVt / kB1; // I / C, in volts per second
		}
		const double k = m_k;
		// the input resistors' and OTA's noise, which is what starts the self-oscillation (level assumed, about -100 dB)
		m_seed ^= m_seed << 13;
		m_seed ^= m_seed >> 17;
		m_seed ^= m_seed << 5;
		in += (double(m_seed) / 4294967296.0 - 0.5) * 4e-5;
		double v[4] = {m_v[0], m_v[1], m_v[2], m_v[3]}, f[4];
		if (!step(in, k, m_t, v, m_f, f)) {
			++retries;
			bool ok = false;
			for (int parts = 4; parts <= 64 && !ok; parts *= 4) {
				double fp[4] = {m_f[0], m_f[1], m_f[2], m_f[3]};
				for (int i = 0; i < 4; ++i)
					v[i] = m_v[i];
				ok = true;
				for (int s = 0; s < parts; ++s) {
					ok = step(in, k, m_t / parts, v, fp, f) && ok;
					for (int i = 0; i < 4; ++i)
						fp[i] = f[i];
				}
			}
			if (!ok)
				++failures;
		}
		for (int i = 0; i < 4; ++i) {
			m_v[i] = std::isfinite(v[i]) ? v[i] : 0;
			m_f[i] = std::isfinite(f[i]) ? f[i] : 0;
		}
		const double out = m_v[3] - m_dc;
		m_dc = m_v[3] - m_hp * out;
		return out;
	}

private:
	// tanh by Lambert's continued fraction (7th / 6th order), within 3e-6 to 3.5; held at 1 from 4.97 (as Jupe-6)
	static double tanhCf(double x)
	{
		if (x > 4.97)
			return 1.0;
		if (x < -4.97)
			return -1.0;
		const double x2 = x * x;
		return x * (135135 + x2 * (17325 + x2 * (378 + x2))) / (135135 + x2 * (62370 + x2 * (3150 + x2 * 28)));
	}
	// wiper voltage for the filter's output o, and its slope
	double wiper(double o, double &dw)
	{
		const double th = o * m_gt * m_rth, nvt = kDiodeN * kVt;
		if (std::fabs(th) < 0.25) { // the diodes pass under 1 uA here
			m_w = th;
			dw = m_gt * m_rth;
			return th;
		}
		double w = std::clamp(m_w, -0.8, 0.8);
		double d = 1;
		for (int i = 0; i < 30; ++i) {
			const double e = fastExp(w / nvt), ei = 1 / e;
			const double F = w + m_rth * kDiodeIs * (e - ei) - th;
			d = 1 + m_rth * kDiodeIs * (e + ei) / nvt;
			const double s = F / d;
			w -= std::clamp(s, -0.1, 0.1);
			if (std::fabs(s) < 1e-5)
				break;
		}
		m_w = w;
		dw = m_gt * m_rth / d;
		return w;
	}

	// one trapezoidal step of length h from (v, f0); v and f get the new state. False if Newton did not converge.
	bool step(double in, double k, double h, double v[4], const double f0[4], double f[4])
	{
		const double x0[4] = {v[0], v[1], v[2], v[3]};
		double x[4] = {v[0], v[1], v[2], v[3]};
		const double g = 1 / (2 * kVt), hk = 0.5 * h * k;
		for (int it = 0; it < 24; ++it) {
			double dw;
			const double o = x[3] - m_dc; // C9: the resonance path sees the output without its offset
			const double wp = wiper(o, dw);
			const double d[4] = {wp * kPlus - (kA1 * in + kB1 * x[0]), -(kA2 * x[0] + kB2 * x[1]), -(kA2 * x[1] + kB2 * x[2]),
			                     -(kA1 * x[2] + kB1 * x[3])};
			double t[4], s[4];
			for (int i = 0; i < 4; ++i) {
				t[i] = tanhCf(d[i] * g);
				s[i] = (1 - t[i] * t[i]) * g;
				f[i] = k * t[i];
			}
			double r[4];
			for (int i = 0; i < 4; ++i)
				r[i] = x[i] - x0[i] - 0.5 * h * (f[i] + f0[i]);
			// J = I - h/2 df/dx: diagonal a, subdiagonal c, and b in the corner (stage 1 from stage 4)
			const double a0 = 1 + hk * s[0] * kB1, a1 = 1 + hk * s[1] * kB2, a2 = 1 + hk * s[2] * kB2, a3 = 1 + hk * s[3] * kB1;
			const double b = -hk * s[0] * kPlus * dw;
			const double c1 = hk * s[1] * kA2, c2 = hk * s[2] * kA2, c3 = hk * s[3] * kA1;
			// delta_i = p_i + q_i delta_0, closed round the ring
			const double p1 = r[1] / a1, q1 = -c1 / a1;
			const double p2 = (r[2] - c2 * p1) / a2, q2 = -c2 * q1 / a2;
			const double p3 = (r[3] - c3 * p2) / a3, q3 = -c3 * q2 / a3;
			const double den = a0 + b * q3;
			const double e0 = (r[0] - b * p3) / den;
			const double e[4] = {e0, p1 + q1 * e0, p2 + q2 * e0, p3 + q3 * e0};
			double big = 0;
			for (int i = 0; i < 4; ++i) {
				x[i] = std::clamp(x[i] - std::clamp(e[i], -2.0, 2.0), -kRail, kRail);
				big = std::max(big, std::fabs(e[i]));
			}
			if (big < 1e-4) { // quadratic convergence: what is left is far smaller
				// how far each stage's drive moved with the correction (x was x - e)
				const double dd[4] = {s[0] * (kPlus * dw * e[3] - kB1 * e[0]), -s[1] * (kA2 * e[0] + kB2 * e[1]),
				                      -s[2] * (kA2 * e[1] + kB2 * e[2]), -s[3] * (kA1 * e[2] + kB1 * e[3])};
				for (int i = 0; i < 4; ++i)
					f[i] -= k * dd[i];
				for (int i = 0; i < 4; ++i)
					v[i] = x[i];
				return true;
			}
		}
		for (int i = 0; i < 4; ++i)
			v[i] = x[i];
		return false;
	}

	uint32_t m_seed = 1;
	double m_hz = -1, m_k = 0;
	double m_t = 1.0 / 96000, m_fs = 96000, m_hp = 0, m_dc = 0, m_w = 0, m_res = 0, m_gt = 0, m_rth = 1;
	double m_v[4] = {}, m_f[4] = {};
};

} // namespace cm
