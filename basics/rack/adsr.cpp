// Fundamental's ADSR (built from its source without the panel code: core/rack-compat/strip.py), as the BASICS module.
#include "up/gen_ADSR.cpp"

#include "cm/hosted.h"
#include "cm/registry.h"

namespace cm {
std::unique_ptr<Module> makeBasicsAdsr()
{
	// the module's own parameter / input / output numbers (its enums), our names (tools/cards.py)
	return std::make_unique<Hosted>(make_ADSR(), "ADSR",
	    Hosted::Names{{0, "ATTACK"}, {1, "DECAY"}, {2, "SUSTAIN"}, {3, "RELEASE"}, {4, "ATT CV"}, {5, "DEC CV"}, {6, "SUS CV"}, {7, "REL CV"}, {8, "PUSH"}},
	    Hosted::Names{{0, "A IN"}, {1, "D IN"}, {2, "S IN"}, {3, "R IN"}, {4, "GATE"}, {5, "RETRIG"}},
	    Hosted::Names{{0, "ENV"}});
}
} // namespace cm
