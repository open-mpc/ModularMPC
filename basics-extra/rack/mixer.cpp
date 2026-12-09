// Fundamental's VCMixer (built from its source without the panel code: core/rack-compat/strip.py), as the BASICS EXTRA module.
#include "up/gen_VCMixer.cpp"

#include "cm/hosted.h"
#include "cm/registry.h"

namespace cm {
std::unique_ptr<Module> makeExtraMixer()
{
	// the module's own parameter / input / output numbers (its enums), our names (tools/cards.py)
	return std::make_unique<Hosted>(make_VCMixer(), "MIXER",
	    Hosted::Names{{1, "LEVEL 1"}, {2, "LEVEL 2"}, {3, "LEVEL 3"}, {4, "LEVEL 4"}, {0, "MIX"}},
	    Hosted::Names{{1, "IN 1"}, {2, "IN 2"}, {3, "IN 3"}, {4, "IN 4"}, {5, "CV 1"}, {6, "CV 2"}, {7, "CV 3"}, {8, "CV 4"}, {0, "MIX CV"}},
	    Hosted::Names{{0, "MIX OUT"}});
}
} // namespace cm
