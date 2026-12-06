// 995: three attenuators (fig. 38): a 25 k linear pot each across its input, for signals and control voltages alike.
// Used between a control source and a control input, as the panel's controllers 992 do for the 904s.
#pragma once

#include "module.h"

namespace cm {

class G995 : public Module {
public:
	G995()
	{
		for (const char *n : {"INPUT 1", "INPUT 2", "INPUT 3"}) addIn(n);
		for (const char *n : {"OUTPUT 1", "OUTPUT 2", "OUTPUT 3"}) addOut(n);
		for (const char *n : {"LEVEL 1", "LEVEL 2", "LEVEL 3"}) addControl(n, 1.0);
	}
	const char *type() const override { return "995"; }
	void prepare(double) override {}
	void tick(const Bus &) override
	{
		for (int i = 0; i < 3; ++i)
			jacks[size_t(3 + i)].out = jacks[size_t(i)].read() * c(i);
	}
};

} // namespace cm
