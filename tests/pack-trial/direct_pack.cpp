// Rack's way: the pack hands over real cm::Module objects, built against the same headers.
#include "module.h"
#include "poly_module.h"
#include "../../sys-55/src/cm/g921.h"
extern "C" __attribute__((visibility("default"))) cm::Module *mpk_direct(int which)
{
	if (which == 0) return new cm::G921();
	return new PolyTest();
}
