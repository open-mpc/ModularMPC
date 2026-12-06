// 903A: the random signal source (fig. 10). docs/circuit.md.
// White noise from a transistor's reverse-biased junction, amplified; pink noise from the same through the RC ladder of the
// second section (10 k in, then branches of 6.8 k + 0.27 uF, 2.7 k + 0.12 uF, 820 + 0.039 uF, 330 + 0.018 uF and 5 nF to ground),
// solved here node by node. Levels are ours: the white about 1.8 V rms, the pink the same.
#pragma once

#include <cmath>
#include <cstdint>

#include "module.h"

namespace cm {

class G903 : public Module {
public:
	enum { kWhite, kPink };
	enum { cLevel };

	G903()
	{
		addOut("WHITE NOISE");
		addOut("PINK NOISE");
		addControl("LEVEL", 1.0);
	}
	const char *type() const override { return "903A"; }
	void seed(unsigned s) override { m_rng = (0x9E3779B97F4A7C15ull ^ (uint64_t(s) * 0xD1B54A32D192ED03ull)) | 1; }
	void prepare(double fs) override
	{
		m_dt = 1.0 / fs;
		for (double &v : m_v) v = 0;
		m_node = 0;
		m_gain = 1;
		double sum = 0, n = 0;       // the pink's own level: run it for a second and set its gain to the white's
		for (int i = 0; i < int(fs); ++i) {
			const double p = pinkStep(white());
			if (i > 2000) { sum += p * p; n += 1; }
		}
		m_gain = kRms / std::sqrt(sum / n);
		for (double &v : m_v) v = 0;
		m_node = 0;
	}

	void tick(const Bus &) override
	{
		const double w = white();
		jacks[kWhite].out = w * c(cLevel);
		jacks[kPink].out = pinkStep(w) * m_gain * c(cLevel);
	}

private:
	static constexpr double kRms = 1.8;
	double white()
	{
		double s = 0; // 4 uniforms: close enough to Gaussian for noise
		for (int i = 0; i < 4; ++i) {
			m_rng ^= m_rng << 13; m_rng ^= m_rng >> 7; m_rng ^= m_rng << 17;
			s += double(m_rng >> 11) * (1.0 / 9007199254740992.0) - 0.5;
		}
		return s * kRms * std::sqrt(3.0); // (four uniforms of variance 1/12: sd = sqrt(1/3))
	}
	double pinkStep(double vin)
	{
		static constexpr double R[4] = {6800, 2700, 820, 330}, C[4] = {0.27e-6, 0.12e-6, 0.039e-6, 0.018e-6}, Rs = 10e3, Cs = 5e-9;
		double a = Cs / m_dt + 1 / Rs, b = Cs * m_node / m_dt + vin / Rs;
		for (int k = 0; k < 4; ++k) {
			const double beta = m_dt / (C[k] * R[k]), f = 1 / (R[k] * (1 + beta));
			a += f;
			b += m_v[k] * f;
		}
		const double v = b / a;
		for (int k = 0; k < 4; ++k) {
			const double beta = m_dt / (C[k] * R[k]);
			m_v[k] = (m_v[k] + beta * v) / (1 + beta);
		}
		m_node = v;
		return v;
	}
	double m_dt = 1.0 / 96000, m_v[4] = {}, m_node = 0, m_gain = 1;
	uint64_t m_rng = 88172645463325252ull;
};

} // namespace cm
