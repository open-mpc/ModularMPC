// Fundamental's Noise (built from its source without the panel code: core/rack-compat/strip.py), as the BASICS EXTRA module.
#include "up/gen_Noise.cpp"

#include "cm/hosted.h"
#include "cm/registry.h"

namespace cm {
std::unique_ptr<Module> makeExtraNoise()
{
	// the module's own parameter / input / output numbers (its enums), our names (tools/cards.py)
	return std::make_unique<Hosted>(make_Noise(), "NOISE", Hosted::Names{}, Hosted::Names{},
	    Hosted::Names{{0, "WHITE"}, {1, "PINK"}, {2, "RED"}, {3, "VIOLET"}, {4, "BLUE"}, {6, "BLACK"}});
}
} // namespace cm
