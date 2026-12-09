// Fundamental's LFO (built from its source without the panel code: core/rack-compat/strip.py), as the BASICS EXTRA module.
#include "up/gen_LFO.cpp"

#include "cm/hosted.h"
#include "cm/registry.h"

namespace cm {
std::unique_ptr<Module> makeExtraLfo()
{
	// the module's own parameter / input / output numbers (its enums), our names (tools/cards.py)
	return std::make_unique<Hosted>(make_LFO(), "POLY LFO",
	    Hosted::Names{{2, "FREQ"}, {3, "FM"}, {5, "PW"}, {6, "PW CV"}, {0, "RANGE"}, {1, "INVERT"}},
	    Hosted::Names{{0, "FM IN"}, {4, "CLOCK"}, {2, "RESET"}, {3, "PW IN"}},
	    Hosted::Names{{0, "SIN"}, {1, "TRI"}, {2, "SAW"}, {3, "SQR"}});
}
} // namespace cm
