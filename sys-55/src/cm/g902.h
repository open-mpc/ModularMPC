// 902: the voltage-controlled amplifier. docs/circuit.md.
// Two signal inputs are mixed, three control inputs and the FIXED CONTROL VOLTAGE are summed (0 .. +6 V). LINEAR: the gain is
// the control voltage over 6 (1 at +6 V). EXPONENTIAL: 6 dB per volt, unity at +6 V (the figure is assumed: the notes' test
// figures were not legible), faded to nothing below half a volt so that no control voltage means silence.
#pragma once

#include <algorithm>
#include <cmath>

#include "module.h"

namespace cm {

class G902 : public Module {
public:
	enum { kSig1, kSig2, kCv1, kCv2, kCv3, kOut };
	enum { cFixed, cResponse };
	enum { kLinear, kExponential };

	G902()
	{
		addIn("SIGNAL IN 1");
		addIn("SIGNAL IN 2");
		addIn("CONTROL IN 1");
		addIn("CONTROL IN 2");
		addIn("CONTROL IN 3");
		addOut("OUTPUT");
		addControl("FIXED CONTROL VOLTAGE", 0);
		addControl("RESPONSE", kExponential, 2);
	}
	const char *type() const override { return "902"; }
	void prepare(double fs) override { m_k = 1 - std::exp(-1 / (0.0008 * fs)); m_gain = 0; }

	static double gainFor(double volts, bool exponential)
	{
		const double v = std::clamp(volts, -1.0, 9.0);
		if (!exponential)
			return std::max(0.0, v) / 6.0;
		return std::pow(10.0, (v - 6.0) * 6.0 / 20.0) * std::clamp(v / 0.5, 0.0, 1.0);
	}

	void tick(const Bus &) override
	{
		const double v = c(cFixed) * 6.0 + jacks[kCv1].read() + jacks[kCv2].read() + jacks[kCv3].read();
		m_gain += m_k * (gainFor(v, c(cResponse) > 0.5) - m_gain); // (a little smoothing: the control path has finite bandwidth)
		jacks[kOut].out = (jacks[kSig1].read() + jacks[kSig2].read()) * m_gain;
	}

private:
	double m_k = 0.05, m_gain = 0;
};

} // namespace cm
