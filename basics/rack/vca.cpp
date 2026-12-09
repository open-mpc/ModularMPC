// Fundamental's VCA (built from its source without the panel code: core/rack-compat/strip.py), as the BASICS module.
#include "up/gen_VCA_1.cpp"

#include "cm/hosted.h"
#include "cm/registry.h"

namespace cm {
std::unique_ptr<Module> makeBasicsVca()
{
	// the module's own parameter / input / output numbers (its enums), our names (tools/cards.py)
	auto m = std::make_unique<Hosted>(make_VCA_1(), "VCA",
	    Hosted::Names{{0, "LEVEL"}, {1, "RESPONSE"}},
	    Hosted::Names{{0, "CV"}, {1, "IN"}},
	    Hosted::Names{{0, "OUT"}});
	m->through("IN", "OUT");
	return m;
}
} // namespace cm
