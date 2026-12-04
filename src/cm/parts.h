// Circuit blocks more than one module uses: the VCF board of the 110 / 121 (input amplifier, filter, cutoff converter) and the
// VCA board of the 110 / 130.
#pragma once

#include <cmath>

#include "fastmath.h"
#include "module.h"
#include "vcf110.h"

namespace cm {

// An op amp's output on +-15 V: linear to 12 V, then rounding off to 13.5 V.
inline double opRail(double v)
{
	const double a = std::fabs(v);
	if (a <= 12.0)
		return v;
	return std::copysign(12.0 + 1.5 * fastTanh((a - 12.0) / 1.5), v);
}

// a first-order high-pass (a coupling capacitor); a = exp(-2 pi f / fs)
struct Coupling {
	double a = 0, dc = 0;
	void prepare(double hz, double fs) { a = std::exp(-2 * M_PI * hz / fs); dc = 0; }
	double operator()(double x)
	{
		const double y = x - dc;
		dc = x - a * y;
		return y;
	}
};

// Controls with smoothing, and the audio-taper value of each kept ready.
class Smoothed {
public:
	void prepare(double fs)
	{
		m_k = 1 - std::exp(-1 / (0.004 * fs));
		m_first = true;
	}
	void tick(const std::vector<Control> &c)
	{
		if (m_first) {
			m_s.assign(c.size(), 0);
			m_a.assign(c.size(), 0);
			for (size_t i = 0; i < c.size(); ++i) {
				m_s[i] = c[i].value;
				m_a[i] = audioTaper(m_s[i]);
			}
			m_first = false;
			return;
		}
		for (size_t i = 0; i < c.size(); ++i) {
			const double d = c[i].value - m_s[i];
			if (c[i].steps || d == 0)
				continue;
			m_s[i] = std::fabs(d) < 1e-5 ? c[i].value : m_s[i] + m_k * d;
			m_a[i] = audioTaper(m_s[i]);
		}
	}
	double lin(int i) const { return m_s[size_t(i)]; }  // B taper
	double log(int i) const { return m_a[size_t(i)]; }  // A taper

private:
	std::vector<double> m_s, m_a;
	double m_k = 1;
	bool m_first = true;
};

// C8 / C4 -> IC7A / IC1A (27k) -> [HPF] -> the four-pole filter.
class VcfBoard {
public:
	static constexpr double kCutTop = 20000; // Hz at CUTOFF's top (the adjustment's 20 kHz)
	void prepare(double fs)
	{
		m_fs = fs;
		m_in.prepare(1.6, fs);
		m_vcf.prepare(fs);
		m_res = -1;
		m_oct = 1e9;
		m_hp = 0;
		m_hpf.prepare(1, fs);
	}
	// the 121's HPF switch: 0 off, else the series capacitor .0047 / .0022 / .001 uF into R11 33k and its input node
	void setHpf(int pos)
	{
		static constexpr double f[4] = {0, 1010, 2160, 4740};
		pos = std::clamp(pos, 0, 3);
		if (f[pos] != m_hp) {
			m_hp = f[pos];
			// bilinear high-pass at the capacitor's corner
			const double w = std::tan(M_PI * std::min(m_hp, 0.45 * m_fs) / m_fs);
			m_hpf.a = w;
		}
	}
	// sigCurrent: the SIG IN pots into IC7A's summing node; cutCurrent: all cutoff currents (CUTOFF included)
	double tick(double sigCurrent, double cutCurrent, double res)
	{
		double x = m_in(sigCurrent) * -27e3;
		if (m_hp > 0) {
			const double w = m_hpf.a, y = (x - m_hpf.dc) / (1 + w); // trapezoidal one-pole
			m_hpf.dc += 2 * w * y;
			x = y;
		}
		const double oct = cutCurrent / 10e-6 - 10.0;
		if (std::fabs(oct - m_oct) > 1e-6) {
			m_oct = oct;
			m_cut = kCutTop * std::exp2(std::clamp(oct, -20.0, 4.0));
		}
		if (std::fabs(res - m_res) > 1e-4) {
			m_res = res;
			m_vcf.setResonance(res);
		}
		return m_vcf.tick(x, m_cut);
	}
	const Vcf110 &filter() const { return m_vcf; }

private:
	double m_fs = 96000, m_res = -1, m_oct = 1e9, m_cut = 1000, m_hp = 0;
	Coupling m_in, m_hpf;
	Vcf110 m_vcf;
};

// SIG IN pots (180k each) -> C10 -> BA662 -> 33k, follower -> C12. CV: IC13 (68k // .01 uF) -> a linear current (R124 6.8k), or
// on the 130 the exponential converter (10 dB per volt).
class VcaBoard {
public:
	void prepare(double fs)
	{
		m_c10.prepare(0.2, fs);
		m_c12.prepare(0.37, fs);
		m_c13 = 1 - std::exp(-1 / (68e3 * 10e-9 * fs));
		m_cv = 0;
		m_lastCv = 1e9;
	}
	// returns the HIGH output; LOW is kLow of it
	double tick(double sigCurrent, double cvCurrent, bool exponential = false)
	{
		const double node = m_c10(sigCurrent) * 560.0;
		m_cv += m_c13 * (std::clamp(-68e3 * cvCurrent, -13.5, 13.5) - m_cv);
		double iabc;
		if (!exponential) {
			// R120 / R121 and the follower pair: a linear current out of R124, trimmed to cut off at 0 V
			iabc = std::clamp((-0.6406 * m_cv - 0.002) / 6.8e3, 0.0, 1.6e-3);
		} else {
			if (std::fabs(m_cv - m_lastCv) > 1e-5) {
				m_lastCv = m_cv;
				// R18 22k / R20 1k into the expo pair: exp(dVbe / Vt); trimmed (VR9) to the linear gain at 10 V of CV
				m_exp = kFull * fastExp((-m_cv - 6.8) * (1.0 / 23.0) / 0.025693);
			}
			iabc = std::min(m_exp, 1.6e-3);
		}
		const double iout = iabc * fastTanh(node / (2 * Vcf110::kVt));
		return m_c12(7.5 * softClip(iout * 33e3 / 7.5));
	}
	static constexpr double kLow = 3.9 / 42.9;
	static constexpr double kFull = (0.6406 * 6.8 - 0.002) / 6.8e3; // the linear current at 10 V of CV

private:
	static double softClip(double x) // flat to 0.8, then rounds off to 1
	{
		const double a = std::fabs(x);
		if (a <= 0.8)
			return x;
		return std::copysign(0.8 + 0.2 * fastTanh((a - 0.8) / 0.2), x);
	}
	Coupling m_c10, m_c12;
	double m_c13 = 1, m_cv = 0, m_lastCv = 1e9, m_exp = 0;
};

} // namespace cm
