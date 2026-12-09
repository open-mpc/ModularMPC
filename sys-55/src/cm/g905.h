// 905: the reverberation unit (fig. 14; docs/circuit.md). A two-spring tank (a Gibbs unit in a measured 905) between a driver and
// a recovery amplifier, with one wet / dry control; the output is inverted against the input (modularsynthesis.com).
// The tank is modelled, not measured: each spring is a delay (about 29 and 37 ms) with feedback, a chain of first-order all-passes
// before it for a spring's dispersion (its "drip"), a low-pass at 4.5 kHz and a high-pass at 150 Hz in the loop; decay about 2 s.
#pragma once

#include <algorithm>
#include <cmath>
#include <vector>

#include "module.h"

namespace cm {

class G905 : public Module {
public:
	enum { kIn, kOut };
	enum { cMix };

	G905()
	{
		addIn("SIGNAL IN");
		addOut("SIGNAL OUT");
		addControl("REVERBERATION", 0.4);
		through("SIGNAL IN", "SIGNAL OUT");
	}
	const char *type() const override { return "905"; }
	int oversample() const override { return 1; } // (no need of twice the rate: it runs at the rack's, whatever that is)
	void prepare(double fs) override
	{
		m_fs = fs;
		static constexpr double kMs[2] = {29.3, 37.1};
		for (int s = 0; s < 2; ++s) {
			Spring &p = m_s[s];
			p.line.assign(size_t(kMs[s] * 1e-3 * fs) + 2, 0.0);
			p.at = 0;
			p.fb = std::pow(10.0, -3.0 * kMs[s] * 1e-3 / 2.8); // -60 dB in 2.8 s of the loop alone; its filters take it to about 2 s
			for (double &z : p.ap) z = 0;
			p.lp = p.hp = p.hpx = 0;
		}
		m_lpk = 1 - std::exp(-2 * M_PI * 4500 / fs);
		m_hpk = std::exp(-2 * M_PI * 150 / fs);
		m_apc = (std::tan(M_PI * 2200 / fs) - 1) / (std::tan(M_PI * 2200 / fs) + 1);
	}

	void tick(const Bus &) override
	{
		const double x = jacks[kIn].readSum(); // (a spring tank mixes: every voice of a polyphonic cable goes in, not the first alone)
		double wet = 0;
		for (Spring &p : m_s) {
			double v = p.line[p.at];
			// the loop's filters
			p.lp += m_lpk * (v - p.lp);
			const double h = m_hpk * (p.hp + p.lp - p.hpx);
			p.hpx = p.lp;
			p.hp = h;
			double in = x * 0.5 + h * p.fb;
			for (double &z : p.ap) { // dispersion: first-order all-passes
				const double y = m_apc * in + z;
				z = in - m_apc * y;
				in = y;
			}
			p.line[p.at] = std::clamp(in, -15.0, 15.0);
			p.at = (p.at + 1) % p.line.size();
			wet += h;
		}
		const double mix = c(cMix);
		jacks[kOut].out = -((1 - mix) * x + mix * wet * 1.2);
	}

private:
	struct Spring {
		std::vector<double> line;
		size_t at = 0;
		double fb = 0.7, ap[8] = {}, lp = 0, hp = 0, hpx = 0;
	};
	double m_fs = 48000, m_lpk = 0.5, m_hpk = 0.99, m_apc = 0;
	Spring m_s[2];
};

} // namespace cm
