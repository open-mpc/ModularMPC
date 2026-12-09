// Packs for the stress test. Built several times with -DCASE=n: 0 is a good pack (a polyphonic test module and the 921); the rest are
// broken or hostile in one way each.
#include <cstdlib>
#include "pack_export.h"
#include "poly_module.h"
#include "../../sys-55/src/cm/g921.h"

#ifndef CASE
#define CASE 0
#endif

static std::unique_ptr<cm::Module> poly() { return std::unique_ptr<cm::Module>(new PolyTest()); }
static std::unique_ptr<cm::Module> vco() { return std::unique_ptr<cm::Module>(new cm::G921()); }

#if CASE == 1      // no entry point
extern "C" int something_else() { return 1; }
#elif CASE == 5    // takes the process down while loading
extern "C" __attribute__((visibility("default"))) const MpkPack *mpk_pack(void) { std::abort(); }
#else
extern "C" __attribute__((visibility("default"))) const MpkPack *mpk_pack(void)
{
#if CASE == 8      // claims the 921's id with other jacks
	return mpk::make({{"sys55.921", "921", poly}});
#else
	static MpkPack copy = *mpk::make({{"stress.poly", "POLY", poly}, {"sys55.921", "921", vco}});
	static MpkModule mods[2] = {copy.modules[0], copy.modules[1]};
	copy.modules = mods;
#if CASE == 2
	copy.abi = MPK_ABI + 1;
#elif CASE == 3
	mods[0].nJacks = 4000;
#elif CASE == 4
	copy.tick = nullptr;
#elif CASE == 6
	static const int32_t wild[] = {2, 0, 99};
	mods[0].nLinks = 1;
	mods[0].links = wild;
#elif CASE == 7
	copy.create = [](uint32_t) -> void * { return nullptr; };
#elif CASE == 9
	copy.count = 100000;
#elif CASE == 10
	mods[0].id = nullptr;
#endif
	return &copy;
#endif
}
#endif
