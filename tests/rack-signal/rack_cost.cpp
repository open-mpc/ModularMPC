// What the rack's guards cost: cm::Rack::process for 24 modules in a chain (three inputs each), per host sample, built once against the rack
// as it was before the guards (bad-value check, bypass, meter) and once against the present one.   ./rack_cost [meter]
#include <chrono>
#include <cstdio>
#include <cstring>
#include <memory>

#include "rack.h"

using namespace cm;

struct Chain : Module {
	Chain() { addIn("SIG"); addIn("CV"); addIn("FREE"); addOut("OUT"); addOut("AUX"); }
	const char *type() const override { return "CHAIN"; }
	void prepare(double) override {}
	void tick(const Bus &) override
	{
		jacks[3].out = 0.5 * jacks[0].read(1.0) + 0.1 * jacks[1].read(0.0) + jacks[2].read(0.01);
		jacks[4].out = 0.9 * jacks[3].out;
	}
};

int main(int argc, char **argv)
{
	Rack r;
	r.prepare(48000);
	for (int i = 0; i < 24; ++i) r.add(std::make_unique<Chain>());
	r.add(std::make_unique<OutputModule>());
	for (int i = 1; i < 24; ++i) { r.connect(r.ref(i - 1, "OUT"), r.ref(i, "SIG")); r.connect(r.ref(i / 2, "AUX"), r.ref(i, "CV")); }
	r.connect(r.ref(23, "OUT"), r.ref(24, "L"));
#ifdef HAS_METER
	if (argc > 1) r.meter(true);
#endif
	static float l[512], rr[512];
	double best = 1e9;
	for (int round = 0; round < 7; ++round) {
		const auto a = std::chrono::steady_clock::now();
		for (int n = 0; n < 400; ++n) r.process(l, rr, 512);
		best = std::min(best, std::chrono::duration<double, std::nano>(std::chrono::steady_clock::now() - a).count() / (400.0 * 512));
	}
	std::printf("%7.1f ns a host sample (%d modules, 2x oversampled)  %s\n", best, 25, l[500] > 1e9 ? "?" : "");
}
