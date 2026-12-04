// Module 150: ring modulator, noise, sample and hold with its clock, and the LFO (Service Notes p.9; docs/circuit.md).
// Normals: WHITE noise -> ring X, LFO -> ring Y; the S&H input by its switch (EXT / LFO / NOISE); internal clock -> EXT CLOCK IN.
#pragma once

#include <cstdint>

#include "lfo140.h"
#include "module.h"
#include "parts.h"

namespace cm {

class Module150 : public Module {
public:
	enum { kRingX, kRingY, kRingOut, kWhite1, kWhite2, kPink1, kPink2, kShIn, kClockOut, kShOut, kClockIn, kFreqCv, kLfo1, kLfo2 };
	enum { cShSource, cClock, cLag, cRange, cFreq, cDelay, cWave, cLevel, cKeyTrig };
	enum { kNoise, kLfo, kExt }; // the S&H switch

	static constexpr double kNoiseRms = 3.0;     // WHITE: "18 Vp-p" (adjustment), taken as +-3 sigma
	static constexpr double kPulse = 0.0005;     // CLOCK OUT's width, s (C10 / R46 differentiate it; assumed)

	Module150()
	{
		addIn("RING X");
		addIn("RING Y");
		addOut("RING MOD OUT");
		addOut("WHITE 1");
		addOut("WHITE 2");
		addOut("PINK 1");
		addOut("PINK 2");
		addIn("S&H EXT SIG");
		addOut("CLOCK OUT");
		addOut("S&H OUT");
		addIn("EXT CLOCK IN");
		addIn("FREQ CV IN");
		addOut("LFO OUT 1");
		addOut("LFO OUT 2");
		addControl("S&H SOURCE", kNoise, 3);
		addControl("CLOCK RATE", 0.6);
		addControl("LAG TIME", 0);
		addControl("FREQ RANGE", 1, 3);
		addControl("FREQ", 0.5);
		addControl("DELAY", 0);
		addControl("WAVEFORM", Lfo140::kTriangle, 5);
		addControl("OUTPUT LEVEL", 1, 2);
		addControl("KYBD TRIG", 0, 2);
	}
	const char *type() const override { return "150"; }

	// two 150s need two noise sources
	void seed(uint32_t s) { m_seed = s ? s : 1; }

	void prepare(double fs) override
	{
		m_fs = fs;
		m_lfo.prepare(fs);
		m_x.prepare(15.9, fs);       // C1 0.1 uF into R1 100k
		m_y.prepare(15.9, fs);       // C2 0.1 uF
		m_out.prepare(0.35, fs);     // C21
		m_noiseAc.prepare(14.6, fs); // C4 .033 uF into R27 330k
		m_white.prepare(796, fs);    // C5 .001 uF into R29 + R30 (as drawn)
		m_pinkK = 1 - std::exp(-1 / (9.09e3 * 10e-9 * fs)); // R33 10k || R34 100k with C6 .01 uF
		m_pink = 0;
		m_clk = m_held = m_lagged = 0;
		m_high = true;
		m_clockWas = false;
		m_pulse = 0;
		m_rate = m_lag = -1;
	}

	void tick(const Bus &bus) override
	{
		// ---- LFO
		const double lfo = m_lfo.tick(bus.gate > Lfo140::kThreshold, int(c(cRange)), c(cFreq), jacks[kFreqCv].read(), int(c(cWave)), c(cDelay),
		                              c(cLevel) > 0.5, c(cKeyTrig) > 0.5);
		jacks[kLfo1].out = jacks[kLfo2].out = lfo;

		// ---- noise: a flat source, WHITE through C5, PINK through R33 / C6
		const double n = m_noiseAc(gauss() * m_scale);
		const double white = std::clamp(m_white(n), -12.0, 12.0);
		m_pink += m_pinkK * (n - m_pink);
		jacks[kWhite1].out = jacks[kWhite2].out = white;
		jacks[kPink1].out = jacks[kPink2].out = m_pink * 1.82; // (R34 / (R33 + R34), against WHITE's R30 / (R29 + R30))

		// ---- ring modulator: LM1496, X into the carrier port through 100k / 500 ohm, Y into the degenerated port
		const double x = m_x(jacks[kRingX].read(white)), y = m_y(jacks[kRingY].read(lfo));
		const double sw = fastTanh(x * (500.0 / 100500.0) / (2 * 0.025693)) / m_swFull;
		jacks[kRingOut].out = m_out(std::clamp(sw * y, -12.0, 12.0)); // +-5 V by +-5 V gives +-5 V (gain assumed)

		// ---- clock: IC3A relaxation oscillator, C11 1 uF, CLOCK RATE 1M (A, as a rheostat) + R51 6.8k, R52 / R53
		if (c(cClock) != m_rate) {
			m_rate = c(cClock);
			m_clockK = 1 - std::exp(-1 / ((6.8e3 + audioTaper(1 - m_rate) * 1e6) * 1e-6 * m_fs));
		}
		constexpr double beta = 100.0 / 133.0;
		m_clk += m_clockK * ((m_high ? 1.0 : -1.0) - m_clk);
		if (m_high ? m_clk >= beta : m_clk <= -beta) {
			m_high = !m_high;
			if (m_high)
				m_pulse = int(kPulse * m_fs);
		}
		const double clock = m_pulse > 0 ? 10.0 : 0.0;
		if (m_pulse > 0)
			--m_pulse;
		jacks[kClockOut].out = clock;

		// ---- sample and hold, then the lag (LAG TIME 1M (A) into C9 2.2 uF)
		const bool high = jacks[kClockIn].read(clock) > 2.0;
		const int src = int(c(cShSource));
		if (high && !m_clockWas)
			m_held = std::clamp(src == kExt ? jacks[kShIn].read() : src == kLfo ? lfo : white, -13.5, 13.5);
		m_clockWas = high;
		if (c(cLag) != m_lag) {
			m_lag = c(cLag);
			const double r = audioTaper(m_lag) * 1e6 + 100;
			m_lagK = 1 - std::exp(-1 / (r * 2.2e-6 * m_fs));
		}
		m_lagged += m_lagK * (m_held - m_lagged);
		jacks[kShOut].out = m_lagged;
	}

	double lfoHz() const { return m_lfo.hz(); }

private:
	double gauss() // a sum of four uniforms: near enough to Gaussian, unit variance
	{
		double s = 0;
		for (int i = 0; i < 4; ++i) {
			m_seed ^= m_seed << 13;
			m_seed ^= m_seed >> 17;
			m_seed ^= m_seed << 5;
			s += double(m_seed) / 4294967296.0 - 0.5;
		}
		return s * 1.7320508;
	}
	const double m_scale = kNoiseRms * 1.03; // (what C5 takes off a flat source at 96 kHz)
	const double m_swFull = std::tanh(5.0 * (500.0 / 100500.0) / (2 * 0.025693));
	double m_fs = 96000, m_pinkK = 0, m_pink = 0, m_clk = 0, m_clockK = 0, m_held = 0, m_lagged = 0, m_lagK = 1, m_rate = -1, m_lag = -1;
	bool m_high = true, m_clockWas = false;
	int m_pulse = 0;
	uint32_t m_seed = 0x9E3779B9u;
	Lfo140 m_lfo;
	Coupling m_x, m_y, m_out, m_noiseAc, m_white;
};

} // namespace cm
