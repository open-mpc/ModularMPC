// Module 165: dual portamento controller (165/173/174 Service Notes p.2-4; docs/circuit.md). Not an RC lag: a comparator sees which
// way CV OUT must go and an OTA integrator (BA662 into C5 0.1 uF) ramps at a set rate, so the glide is linear. The rate's current is
// linear (IC4A / Q6): a floor from the MAX TIME trimmer plus the INITIAL or MPX pot (100k A, 1k across its lower part, 220 to ground
// at the LONG end), picked by MPX IN (a gate above 3.5 V selects MPX; lamps). The pots are fed from a pulse that PORTAMENTO CV IN
// shrinks: IC2A's diode network makes about 4.5 / V of it, an OTA (IC1) turns that into the pots' supply. The empty jack is grounded,
// so 0 V is the same as unplugged, and more volts glide longer. Trimmed as the notes say: at INITIAL 10, 0 -> 5 V takes 1 s with 0 V
// on PORTAMENTO CV IN and 5 s with 10 V. CV IN is normalled to the keyboard bus. EFFECT OFF passes CV IN straight through.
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

	static constexpr double kTop1 = 1.0, kTop2 = 5.0; // seconds for 5 V at the slider's top (LONG), PORTAMENTO CV 0 V / 10 V

	// IC2A's output for v volts on PORTAMENTO CV IN: R23 100k in, R50 1.5M to -15 V, R44 2.2M and four diode legs to -15 V as
	// feedback (each starts to conduct as the output falls past its threshold), about 4.5 / v; the op-amp stops at +13.5 V.
	static double divider(double v)
	{
		static constexpr double rf[4] = {27e3, 33e3, 120e3, 680e3}, rp[4] = {270e3, 259e3, 470e3, 1.2e6};
		const double i = std::clamp(v, -0.6, 10.8) / 100e3 - 15 / 1.5e6; // the input clamps: D7, D8
		bool on[4] = {};
		double vo = -i * 2.2e6;
		for (int pass = 0; pass < 4; ++pass) {
			double num = -i, den = 1 / 2.2e6;
			for (int d = 0; d < 4; ++d) {
				if (vo < -0.6 * (1 + rf[d] / rp[d]) + 15 * rf[d] / rp[d])
					on[d] = true;
				if (on[d]) {
					num += 14.4 / rp[d] - 0.6 / rf[d];
					den += 1 / rf[d];
				}
			}
			vo = num / den;
		}
		return std::min(vo, 13.5);
	}
	// The pots' supply relative to its value at 0 V: IC1 (BA662) sees IC2A through 100k / 470.
	static double supply(double v)
	{
		auto ota = [](double vo) { return std::tanh(std::max(0.0, vo) * (470.0 / 100470.0) / 0.0517); };
		return ota(divider(v)) / ota(divider(0));
	}
	// The wiper's share of that supply, x = 0 SHORT .. 1 LONG.
	static double wiper(double x)
	{
		const double low = 100e3 * audioTaper(1 - x), shunted = low * 1e3 / (low + 1e3);
		return (shunted + 220) / (100e3 - low + shunted + 220);
	}
	// Seconds for 5 V.
	static double glide(double x, double portaCv)
	{
		static const double g10 = supply(10), pot = (1 / kTop1 - 1 / kTop2) / (1 - g10), floor = 1 / kTop1 - pot; // the two trimmers
		return 1 / (supply(portaCv) * pot * wiper(x) / wiper(1) + floor);
	}

	// n = 1: the single version (the first half alone, half the rack space)
	explicit Module165(int count = 2) : m_n(count)
	{
		for (int h = 0; h < m_n; ++h) {
			const std::string p = h ? "CH-2 " : "CH-1 ";
			name(p + "CV IN", false);
			name(p + "CV OUT", true);
			name(p + "PORTAMENTO CV IN", false);
			name(p + "MPX IN", false);
		}
		for (int h = 0; h < m_n; ++h) {
			const std::string p = h ? "CH-2 " : "CH-1 ";
			control(p + "EFFECT", 1, 2);
			control(p + "INITIAL", 0.4, 0);
			control(p + "MPX", 0.7, 0);
		}
		addLamps({"CH-1 INITIAL LED", "CH-1 MPX LED"});
		if (m_n == 2)
			addLamps({"CH-2 INITIAL LED", "CH-2 MPX LED"});
	}
	const char *type() const override { return m_n == 2 ? "165" : "165S"; }

	// the MPX IN gate lights MPX, else INITIAL
	unsigned lamps() const override
	{
		unsigned b = 0;
		for (int ch = 0; ch < m_n; ++ch)
			b |= (jacks[size_t(ch * kJacks + kMpx)].read() > 3.5 ? 2u : 1u) << (2 * ch);
		return b;
	}

	void prepare(double fs) override
	{
		m_fs = fs;
		m_out[0] = m_out[1] = 0;
		m_slider[0] = m_slider[1] = -1;
		m_first = true;
	}

	void tick(const Bus &bus) override
	{
		for (int ch = 0; ch < m_n; ++ch) {
			const int j = ch * kJacks, k = ch * kControls;
			const double in = jacks[size_t(j + kCvIn)].read(bus.cv);
			if (m_first)
				m_out[ch] = in;
			if (c(k + cOn) < 0.5) {
				m_out[ch] = in;
			} else {
				const bool mpx = jacks[size_t(j + kMpx)].read() > 3.5;
				const double slider = c(k + (mpx ? cMpx : cInitial));
				const double v = jacks[size_t(j + kPortaCv)].read(); // the empty jack is grounded
				if (slider != m_slider[ch] || std::fabs(v - m_porta[ch]) > 0.005) {
					m_slider[ch] = slider;
					m_porta[ch] = v;
					m_rate[ch] = 5.0 / glide(slider, v);
				}
				const double step = m_rate[ch] / m_fs;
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
	int m_n;
	std::deque<std::string> m_names;
	double m_fs = 96000, m_out[2] = {}, m_slider[2] = {-1, -1}, m_porta[2] = {}, m_rate[2] = {};
	bool m_first = true;
};

} // namespace cm
