// Fundamental's VCF (built from its source without the panel code: core/rack-compat/strip.py), as the BASICS module.
#include "up/gen_VCF.cpp"

#include "cm/hosted.h"
#include "cm/registry.h"

namespace cm {
std::unique_ptr<Module> makeBasicsVcf()
{
	// the module's own parameter / input / output numbers (its enums), our names (tools/cards.py)
	auto m = std::make_unique<Hosted>(make_VCF(), "VCF",
	    Hosted::Names{{0, "CUTOFF"}, {2, "RES"}, {4, "DRIVE"}, {3, "FREQ CV"}, {5, "RES CV"}, {6, "DRIVE CV"}},
	    Hosted::Names{{3, "IN"}, {0, "FREQ IN"}, {1, "RES IN"}, {2, "DRIVE IN"}},
	    Hosted::Names{{0, "LPF"}, {1, "HPF"}});
	m->through("IN", "LPF");
	m->through("IN", "HPF");
	return m;
}
} // namespace cm
