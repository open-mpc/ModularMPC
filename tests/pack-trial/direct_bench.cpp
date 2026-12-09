// Rack-style packs: the cost of a module the pack hands over as a real cm::Module (built against the same headers). With direct_pack.cpp:
//   zig c++ ... -shared direct_pack.cpp -o direct.so; zig c++ ... direct_bench.cpp -o direct -ldl; ./direct ./direct.so
#include <dlfcn.h>
#include <chrono>
#include <cstdio>
#include <memory>
#include <vector>
#include "module.h"
#include "poly_module.h"
#include "../../sys-55/src/cm/g921.h"
int main(int, char **argv)
{
	void *h = dlopen(argv[1], RTLD_NOW | RTLD_LOCAL);
	if (!h) { std::puts(dlerror()); return 1; }
	auto make = reinterpret_cast<cm::Module *(*)(int)>(dlsym(h, "mpk_direct"));
	for (int which = 0; which < 2; ++which)
		for (int fromPack = 0; fromPack < 2; ++fromPack) {
			std::vector<std::unique_ptr<cm::Module>> rack;
			cm::Jack src; src.isOutput = true;
			for (int i = 0; i < 24; ++i) {
				rack.emplace_back(fromPack ? make(which) : which == 0 ? static_cast<cm::Module *>(new cm::G921()) : new PolyTest());
				rack.back()->prepare(96000);
				for (auto &j : rack.back()->jacks) if (!j.isOutput) { j.plugged = true; j.net.assign(1, &src); }
			}
			double best = 1e9;
			for (int r = 0; r < 4; ++r) {
				const auto a = std::chrono::steady_clock::now();
				for (int n = 0; n < 48000; ++n) { src.out = (n & 255) / 256.0; for (auto &m : rack) m->tick(cm::Bus{}); }
				best = std::min(best, std::chrono::duration<double, std::nano>(std::chrono::steady_clock::now() - a).count() / (48000.0 * 24));
			}
			std::printf("%-6s %-9s %6.1f ns a module-sample\n", which ? "poly" : "921", fromPack ? "pack" : "built in", best);
		}
}
