// CPU of the engine on a device: % of one core at 48 kHz (the rack runs at 2x inside), per patch. Mean and worst 128-frame block.
#include <algorithm>
#include <chrono>
#include <cstdio>
#include <memory>
#include <vector>

#include "cm/m110.h"
#include "cm/m140.h"
#include "cm/rack.h"

using namespace cm;

static void run(const char *name, int voices, bool env, double res)
{
	Rack rack;
	rack.prepare(48000);
	auto *midi = new MidiCv();
	rack.add(std::unique_ptr<Module>(midi));
	const int o = rack.add(std::make_unique<OutputModule>());
	for (int i = 0; i < voices; ++i) {
		const int v = rack.add(std::make_unique<Module110>());
		rack.module(v).set("RES", res);
		rack.module(v).set("CUTOFF", 0.5);
		rack.module(v).set("VCA MOD 1", 0.9);
		rack.connect(rack.ref(v, "VCA OUT HIGH"), rack.ref(o, "MONO"));
		if (env) {
			const int e = rack.add(std::make_unique<Module140>());
			rack.connect(rack.ref(e, "ENV-1 OUT 1"), rack.ref(v, "VCF MOD IN 2"));
			rack.module(v).set("VCF MOD 2", 0.5);
		}
	}
	float l[128], r[128];
	double total = 0, worst = 0;
	const int blocks = 48000 * 4 / 128;
	for (int b = 0; b < blocks; ++b) {
		if (b % 94 == 0)
			midi->noteOn(40 + (b / 94) % 24, 100);
		if (b % 94 == 70)
			midi->noteOff(40 + (b / 94) % 24);
		const auto t0 = std::chrono::steady_clock::now();
		rack.process(l, r, 128);
		const double s = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
		total += s;
		worst = std::max(worst, s);
	}
	const double block = 128.0 / 48000;
	std::printf("%-34s mean %6.1f %%   worst block %6.1f %%\n", name, 100 * total / (blocks * block), 100 * worst / block);
}

int main()
{
	run("1 x 110, RES 3", 1, false, 0.3);
	run("1 x 110 + 140, RES 3", 1, true, 0.3);
	run("1 x 110 + 140, RES 9 (oscillating)", 1, true, 0.9);
	run("4 x (110 + 140), RES 3", 4, true, 0.3);
	return 0;
}
