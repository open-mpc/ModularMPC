// 984: the four-channel mixer (fig. 36). docs/circuit.md.
// Four inputs with audio-taper level controls, a master, and the sum out twice: as it is and inverted (the panel's (+) and (-)
// outputs). Unity gain with every control at 10. Not clipped (the op amps' rails are far above the rack's levels).
#pragma once

#include <cmath>

#include "module.h"

namespace cm {

class G984 : public Module {
public:
	enum { kIn1, kIn2, kIn3, kIn4, kOut, kOutInv };
	enum { cLevel1, cLevel2, cLevel3, cLevel4, cMaster };

	G984()
	{
		for (const char *n : {"INPUT 1", "INPUT 2", "INPUT 3", "INPUT 4"}) addIn(n);
		addOut("OUTPUT +");
		addOut("OUTPUT -");
		for (const char *n : {"LEVEL 1", "LEVEL 2", "LEVEL 3", "LEVEL 4"}) addControl(n, 0.7);
		addControl("MASTER", 1.0);
	}
	const char *type() const override { return "984"; }
	void prepare(double fs) override { m_k = 1 - std::exp(-1 / (0.004 * fs)); for (double &s : m_s) s = -1; }

	void tick(const Bus &) override
	{
		double sum = 0;
		for (int i = 0; i < 5; ++i) {
			if (m_s[i] < 0) m_s[i] = c(i);
			m_s[i] += m_k * (c(i) - m_s[i]);
		}
		for (int i = 0; i < 4; ++i)
			sum += jacks[size_t(kIn1 + i)].read() * audioTaper(m_s[i]);
		sum *= audioTaper(m_s[4]);
		jacks[kOut].out = sum;
		jacks[kOutInv].out = -sum;
	}

private:
	double m_k = 0.05, m_s[5] = {};
};

} // namespace cm
