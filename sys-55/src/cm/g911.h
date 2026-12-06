// 911: the envelope generator (fig. 17). docs/circuit.md.
// A trigger (a gate over 2 V) starts T1, the attack; T2, the decay, falls to ESUS; the end of the gate starts T3, the release.
// Times run 2 ms to 10 s (the alignment sets T1 and T3 to 10 s, T2 to 2 ms at their ends). Output 0 .. +5.5 V (Emax, the peak where T2 begins: 5.5 V +-10 %, as quoted from the manual).
// The attack is the charge of a capacitor towards a level above the peak, cut off at the peak (as the circuit does), so it rises
// fast and rounds off; decay and release are exponentials.
#pragma once

#include <algorithm>
#include <cmath>

#include "module.h"

namespace cm {

class G911 : public Module {
public:
	enum { kTrig, kOut };
	enum { cAttack, cDecay, cSustain, cRelease };
	static constexpr double kPeak = 5.5, kMin = 0.002, kMax = 10.0, kOver = 1.2;
	enum Stage { kIdle, kAttack, kDecay, kRelease };

	G911()
	{
		addIn("TRIGGER IN");
		addOut("OUTPUT");
		addControl("T1 ATTACK", 0.2);
		addControl("T2 DECAY", 0.4);
		addControl("E SUS", 0.5);
		addControl("T3 RELEASE", 0.4);
	}
	const char *type() const override { return "911"; }
	void prepare(double fs) override { m_fs = fs; m_stage = kIdle; m_x = 0; m_high = false; }
	static double seconds(double knob) { return kMin * std::pow(kMax / kMin, std::clamp(knob, 0.0, 1.0)); }
	unsigned lamps() const override { return 0; }

	void tick(const Bus &) override
	{
		const bool gate = jacks[kTrig].read(0.0) > 2.0;
		if (gate && !m_high)
			m_stage = kAttack;
		if (!gate && m_high && m_stage != kIdle)
			m_stage = kRelease;
		m_high = gate;
		const double sus = c(cSustain);
		switch (m_stage) {
		case kAttack:
			m_x += (kOver - m_x) * (1.0 - std::exp(-std::log(6.0) / (seconds(c(cAttack)) * m_fs))); // reaches 1 in T1
			if (m_x >= 1.0) { m_x = 1.0; m_stage = kDecay; }
			break;
		case kDecay:
			m_x += (sus - m_x) * (1.0 - std::exp(-3.0 / (seconds(c(cDecay)) * m_fs)));
			break;
		case kRelease:
			m_x -= m_x * (1.0 - std::exp(-3.0 / (seconds(c(cRelease)) * m_fs)));
			if (m_x < 1e-5) { m_x = 0; m_stage = kIdle; }
			break;
		case kIdle: break;
		}
		jacks[kOut].out = kPeak * m_x;
	}

private:
	double m_fs = 96000, m_x = 0;
	Stage m_stage = kIdle;
	bool m_high = false;
};

} // namespace cm
