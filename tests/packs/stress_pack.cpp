// Packs for the stress test. Built several times with -DCASE=n: 0 is a good pack (a polyphonic test module and the 921); the rest are
// broken or hostile in one way each.
#include <cstdlib>
#include "pack_export.h"
#include "poly_module.h"
#include "../../sys-55/src/cm/g921.h"

#ifndef CASE
#define CASE 0
#endif

static std::unique_ptr<cm::Module> poly() { return std::make_unique<PolyTest>(); }
static std::unique_ptr<cm::Module> vco() { return std::make_unique<cm::G921>(); }
static std::unique_ptr<cm::Module> nothing() { return nullptr; }
struct TooMany : PolyTest {
	TooMany() { for (int i = 0; i < 4000; ++i) addIn("MORE"); }
};
struct WildWiring : PolyTest {
	WildWiring() { links = {{0, 99}}; }
};
static std::unique_ptr<cm::Module> tooMany() { return std::make_unique<TooMany>(); }
static std::unique_ptr<cm::Module> wild() { return std::make_unique<WildWiring>(); }

#if CASE == 1      // no entry point
extern "C" int something_else() { return 1; }
#elif CASE == 5    // takes the process down while loading
extern "C" __attribute__((visibility("default"))) const MpkPack *mpk_pack(void) { std::abort(); }
#else
extern "C" __attribute__((visibility("default"))) const MpkPack *mpk_pack(void)
{
	static cm::Entry e[2] = {{"stress.poly", "POLY", "utilities", "", poly}, {"sys55.921", "921", "oscillators", "", vco}};
	static MpkPack p = {cm::kPackMagic, cm::abiStamp(), 2, e};
#if CASE == 2
	p.stamp = "0123456789ab; another compiler";
#elif CASE == 3
	e[0].make = tooMany;
#elif CASE == 4
	p.magic = 0x32323232u;
#elif CASE == 6
	e[0].make = wild;
#elif CASE == 7
	e[0].make = e[1].make = nothing;
#elif CASE == 8    // claims the 921's id with other jacks
	e[1].make = poly;
	p.count = 1;
	p.entries = e + 1;
#elif CASE == 9
	p.count = 100000;
#elif CASE == 10
	e[0].id = nullptr;
#elif CASE == 15
	p.entries = nullptr;
#endif
	return &p;
}
#endif
