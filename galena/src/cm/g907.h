// 907: the fixed filter bank (fig. 15). docs/circuit.md.
// Ten parallel sections on one input: a low-pass, eight band-pass filters tuned to 250, 350, 500, 700, 1000, 1400, 2000 and
// 2800 Hz (the inductor values on the schematic), and a high-pass, each with a level control, summed to one output.
// The sections are LC filters in the original; here second-order band-passes of the same centres with a width of half an octave
// (Q 2.9), a low-pass at 200 Hz and a high-pass at 3.5 kHz. The widths and corners are estimates.
#pragma once

#include <algorithm>
#include <cmath>
#include <string>

#include "module.h"

namespace cm {

class G907 : public Module {
public:
	enum { kIn, kOut };
	static constexpr int kBands = 8;
	static constexpr double kCentre[kBands] = {250, 350, 500, 700, 1000, 1400, 2000, 2800};

	G907()
	{
		addIn("SIGNAL IN");
		addOut("SIGNAL OUT");
		addControl("LOW PASS", 0.5);
		for (int i = 0; i < kBands; ++i) { m_name[i] = std::to_string(int(kCentre[i])) + " HZ"; addControl(m_name[i].c_str(), 0.5); }
		addControl("HIGH PASS", 0.5);
	}
	const char *type() const override { return "907"; }
	void prepare(double fs) override
	{
		m_k = 1 - std::exp(-1 / (0.004 * fs));
		m_lp = Bq::lowpass(200, 0.707, fs);
		m_hp = Bq::highpass(3500, 0.707, fs);
		for (int i = 0; i < kBands; ++i) m_bp[i] = Bq::bandpass(kCentre[i], 2.9, fs);
		for (double &s : m_s) s = -1;
	}

	void tick(const Bus &) override
	{
		const double x = jacks[kIn].read();
		double y = 0;
		for (int i = 0; i < 10; ++i) {
			if (m_s[i] < 0) m_s[i] = c(i);
			m_s[i] += m_k * (c(i) - m_s[i]);
		}
		y += audioTaper(m_s[0]) * m_lp.run(x, 0);
		for (int i = 0; i < kBands; ++i)
			y += audioTaper(m_s[1 + i]) * m_bp[i].run(x, 0);
		y += audioTaper(m_s[9]) * m_hp.run(x, 0);
		jacks[kOut].out = y;
	}

private:
	struct Bq { // a biquad (transposed direct form II)
		double b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0, z1 = 0, z2 = 0;
		static Bq make(double b0, double b1, double b2, double a0, double a1, double a2)
		{
			Bq q; q.b0 = b0 / a0; q.b1 = b1 / a0; q.b2 = b2 / a0; q.a1 = a1 / a0; q.a2 = a2 / a0; return q;
		}
		static Bq lowpass(double f, double Q, double fs)
		{
			const double w = 2 * M_PI * f / fs, al = std::sin(w) / (2 * Q), co = std::cos(w);
			return make((1 - co) / 2, 1 - co, (1 - co) / 2, 1 + al, -2 * co, 1 - al);
		}
		static Bq highpass(double f, double Q, double fs)
		{
			const double w = 2 * M_PI * f / fs, al = std::sin(w) / (2 * Q), co = std::cos(w);
			return make((1 + co) / 2, -(1 + co), (1 + co) / 2, 1 + al, -2 * co, 1 - al);
		}
		static Bq bandpass(double f, double Q, double fs) // constant 0 dB peak
		{
			const double w = 2 * M_PI * f / fs, al = std::sin(w) / (2 * Q), co = std::cos(w);
			return make(al, 0, -al, 1 + al, -2 * co, 1 - al);
		}
		double run(double x, int)
		{
			const double y = b0 * x + z1;
			z1 = b1 * x - a1 * y + z2;
			z2 = b2 * x - a2 * y;
			return y;
		}
	};
	Bq m_lp, m_hp, m_bp[kBands];
	std::string m_name[kBands];
	double m_k = 0.05, m_s[10] = {};
};

} // namespace cm
