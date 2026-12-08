// Offline: a module from a pack gives the same samples as the one built in, and what the extra step costs.
#include <chrono>
#include <cmath>
#include <cstdio>
#include <string>
#include <vector>

#include "pack_host.h"
#include "../../sys-55/src/cm/g921.h"

static int failed = 0;
static void check(const char *what, bool ok, const std::string &more = "") { std::printf("%s %-66s %s\n", ok ? "PASS" : "FAIL", what, more.c_str()); failed += !ok; }

int main(int argc, char **argv)
{
	cm::loadPacks(argv[1]);
	for (const auto &l : cm::packs().log) std::printf("%s\n", l.c_str());
	auto pm = cm::makeFromPack("sys55.921");
	check("the pack loads and has the module", pm != nullptr);
	if (!pm) return 1;
	check("an id the pack lacks gives nothing", cm::makeFromPack("sys55.904a") == nullptr);
	cm::G921 own;
	bool same = pm->jacks.size() == own.jacks.size() && pm->controls.size() == own.controls.size() && pm->oversample() == own.oversample();
	for (size_t i = 0; same && i < own.jacks.size(); ++i) same = std::string(own.jacks[i].name) == pm->jacks[i].name && own.jacks[i].isOutput == pm->jacks[i].isOutput;
	for (size_t i = 0; same && i < own.controls.size(); ++i) same = std::string(own.controls[i].name) == pm->controls[i].name && own.controls[i].steps == pm->controls[i].steps && own.controls[i].value == pm->controls[i].value;
	check("same jacks, controls, defaults and rate", same);

	cm::Jack lfo; // a cable into every input, from one source that moves
	lfo.isOutput = true;
	own.prepare(96000); pm->prepare(96000); own.seed(3); pm->seed(3);
	const int N = 96000 * 4;
	double worst = 0, loud = 0;
	for (int n = 0; n < N; ++n) {
		lfo.out = std::sin(n * 0.0003) + (n % 5000 < 100 ? 5.0 : 0.0);
		const bool plugged = (n / 48000) % 2 == 0;      // pulled and put back every half second
		for (cm::Module *m : {static_cast<cm::Module *>(&own), pm.get()}) {
			for (auto &j : m->jacks)
				if (!j.isOutput) { j.plugged = plugged; j.net.assign(plugged ? 1 : 0, &lfo); }
			m->controls[0].value = own.controls[0].steps > 1 ? double((n / 30000) % own.controls[0].steps) : double(n % 30000) / 30000;
			m->tick(cm::Bus{});
		}
		for (size_t i = 0; i < own.jacks.size(); ++i)
			if (own.jacks[i].isOutput) { worst = std::max(worst, std::fabs(own.jacks[i].out - pm->jacks[i].out)); loud = std::max(loud, std::fabs(own.jacks[i].out)); }
	}
	check("every output sample is the same as the built-in module's", worst == 0 && loud > 1, "largest difference " + std::to_string(worst) + " V, peak " + std::to_string(loud) + " V");

	auto time = [&](cm::Module &m) {
		for (auto &j : m.jacks)
			if (!j.isOutput) { j.plugged = true; j.net.assign(1, &lfo); }
		const auto a = std::chrono::steady_clock::now();
		for (int n = 0; n < N * 5; ++n) m.tick(cm::Bus{});
		return std::chrono::duration<double, std::nano>(std::chrono::steady_clock::now() - a).count() / (N * 5);
	};
	const double t0 = time(own), t1 = time(*pm);
	std::printf("per sample on this computer: built in %.1f ns, from the pack %.1f ns (+%.1f ns)\n", t0, t1, t1 - t0);
	std::printf("%s\n", failed ? "FAILED" : "PASSED");
	return failed ? 1 : 0;
}
