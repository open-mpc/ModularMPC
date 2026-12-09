// The rack's guards: a module that sends infinity or not-a-number, bypass, and the per-module meter.
//   g++ -std=c++17 -O2 -I core/src/cm core/tests/guard_test.cpp -o guard_test && ./guard_test
#include <cmath>
#include <cstdio>
#include <limits>
#include <memory>
#include <vector>

#include "rack.h"

using namespace cm;
static int fails = 0;
static void check(const char *what, bool ok)
{
	std::printf("%s %s\n", ok ? "PASS" : "FAIL", what);
	fails += !ok;
}

struct Source : Module { // 1 V, or `v` on demand; two voices
	double v = 1;
	Source() { addOut("OUT"); }
	const char *type() const override { return "SRC"; }
	void prepare(double) override {}
	void tick(const Bus &) override
	{
		jacks[0].channels = 2;
		jacks[0].out = v;
		jacks[0].setVoltage(1, v);
	}
};
struct Double : Module { // out = 2 x in; remembers if it was ever fed something bad; passes through when bypassed
	bool poisoned = false;
	Double()
	{
		addIn("IN");
		addOut("OUT");
		addOut("OTHER");
		through("IN", "OUT");
	}
	const char *type() const override { return "X2"; }
	void prepare(double) override {}
	void tick(const Bus &) override
	{
		const double x = jacks[0].read();
		poisoned |= badValue(x) || badValue(jacks[0].readVoice(1));
		jacks[1].out = 2 * x;
		jacks[2].out = 5;
	}
};

int main()
{
	Rack r;
	r.prepare(48000);
	auto *src = new Source();
	auto *x2 = new Double();
	r.add(std::unique_ptr<Module>(src));
	r.add(std::unique_ptr<Module>(x2));
	r.add(std::make_unique<OutputModule>());
	r.connect(r.ref(0, "OUT"), r.ref(1, "IN"));
	r.connect(r.ref(1, "OUT"), r.ref(2, "L"));
	std::vector<float> L(512), R(512);
	r.process(L.data(), R.data(), 512);
	check("a working patch is heard", std::fabs(L[500]) > 0.01f);
	check("no faults", r.takeFaults() == 0);

	for (const double bad : {std::numeric_limits<double>::quiet_NaN(), std::numeric_limits<double>::infinity()}) {
		src->v = bad;
		r.process(L.data(), R.data(), 512);
		bool finite = true;
		for (float s : L) finite = finite && std::isfinite(s);
		check("a bad value never reaches the next module", !x2->poisoned);
		check("nor the output", finite);
		check("the module that sent it is named", r.takeFaults() == 1u);
		src->v = 1;
		r.process(L.data(), R.data(), 512);
		check("and the patch plays again", std::fabs(L[500]) > 0.01f);
	}

	r.setBypass(1, true);
	r.process(L.data(), R.data(), 512);
	check("bypassed: the input goes to the routed output, every voice", x2->jacks[1].out == 1 && x2->jacks[1].channels == 2 && x2->jacks[1].voltage(1) == 1);
	check("bypassed: other outputs are silent", x2->jacks[2].out == 0);
	r.setBypass(1, false);
	r.process(L.data(), R.data(), 512);
	check("back in", x2->jacks[1].out == 2);
	r.setBypass(2, true);
	r.process(L.data(), R.data(), 512);
	check("a bypassed output module is silent", std::fabs(L[511]) < 1e-4f);
	r.setBypass(2, false);
	r.setBypass(1, true);
	r.setModule(1, std::make_unique<Double>());
	check("a new module in the slot is not bypassed", !r.bypassed(1));

	r.meter(true);
	for (int i = 0; i < 200; ++i)
		r.process(L.data(), R.data(), 512);
	check("the meter times the modules", r.tickNs(0) > 0 && r.tickNs(1) > 0 && r.tickNs(0) < 100000);
	r.meter(false);

	std::printf(fails ? "FAILED\n" : "PASSED\n");
	return fails ? 1 : 0;
}
