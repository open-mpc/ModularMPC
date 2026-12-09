// What a module costs, and proof that an optimisation changed nothing. Built by perf.py against a pack's registry.
//   perf cost          ns a tick of each module at the rack's rate (96 kHz), every input fed, polyphonic ones too
//   perf fingerprint   a checksum of every output sample (exact bits) over a long run with knobs moving, inputs fed and gates: the same
//                      before and after an optimisation if, and only if, the sound is bit for bit the same
#include <chrono>
#include <cstdio>
#include <cstring>
#include <memory>
#include <string>
#include <vector>

#include PACK_ENTRIES

namespace {

std::vector<cm::Entry> registry()
{
	std::vector<cm::Entry> v;
	cm::PACK_ADD(v);
	return v;
}

void cost(const cm::Entry &e)
{
	cm::Jack src[2];
	for (auto &s : src) s.isOutput = true;
	double best = 1e9;
	for (int round = 0; round < 3; ++round) {
		std::vector<std::unique_ptr<cm::Module>> v;
		for (int i = 0; i < 8; ++i) { // eight at once: the data of one module is not all the cache holds
			v.push_back(e.make());
			v.back()->prepare(96000);
			for (auto &c : v.back()->controls)
				if (!c.steps) c.value = 0.6;
			int k = 0;
			for (auto &j : v.back()->jacks)
				if (!j.isOutput) { j.plugged = true; j.net.assign(1, &src[k++ & 1]); }
		}
		const int N = 24000;
		const auto a = std::chrono::steady_clock::now();
		for (int n = 0; n < N; ++n) {
			src[0].out = ((n * 7) % 219) / 22.0 - 5; // a moving signal: a constant one lets a lazy module skip its work
			src[1].out = (n % 4000) < 2000 ? 10 : 0;
			cm::Bus b;
			b.gate = src[1].out;
			for (auto &m : v) m->tick(b);
		}
		best = std::min(best, std::chrono::duration<double, std::nano>(std::chrono::steady_clock::now() - a).count() / (N * 8.0));
	}
	std::printf("%-28s %-12s %8.1f ns a tick   %5.2f %% of a core at 96 kHz\n", e.id, e.type, best, best * 96000 / 1e7);
}

void fingerprint(const cm::Entry &e)
{
	cm::Jack src[3];
	for (auto &s : src) s.isOutput = true;
	src[2].channels = 4;
	auto m = e.make();
	m->prepare(96000);
	m->seed(1234);
	int k = 0;
	for (auto &j : m->jacks)
		if (!j.isOutput) { j.plugged = (k % 4) != 3; j.net.assign(1, &src[k++ % 3]); } // (one input in four is left unpatched)
	unsigned long long h = 1469598103934665603ull;
	unsigned rng = 99;
	for (int n = 0; n < 96000; ++n) {
		src[0].out = ((n * 7) % 219) / 22.0 - 5;
		src[1].out = (n % 9000) < 4500 ? 10 : 0;
		for (int c = 0; c < 4; ++c) src[2].setVoltage(c, ((n * (c + 3)) % 500) / 100.0 - 2);
		if (n % 4000 == 0) // every control to a new place, so every path through the module is walked
			for (auto &c : m->controls) {
				rng = rng * 1664525u + 1013904223u;
				c.value = c.steps ? double((rng >> 10) % unsigned(c.steps)) : double(rng >> 8) / 16777216.0;
			}
		cm::Bus b;
		b.gate = src[1].out;
		b.cv = src[0].out / 5;
		m->tick(b);
		for (auto &j : m->jacks)
			if (j.isOutput)
				for (int c = 0; c < j.channels; ++c) {
					double v = j.voltage(c);
					unsigned long long u;
					std::memcpy(&u, &v, 8);
					h = (h ^ u) * 1099511628211ull;
				}
		h = (h ^ m->lamps()) * 1099511628211ull;
	}
	std::printf("%-28s %016llx\n", e.id, h);
}

} // namespace

int main(int argc, char **argv)
{
	const std::string what = argc > 1 ? argv[1] : "";
	if (what != "cost" && what != "fingerprint") {
		std::fprintf(stderr, "usage: perf cost|fingerprint\n");
		return 2;
	}
	for (const cm::Entry &e : registry()) what == "cost" ? cost(e) : fingerprint(e);
	return 0;
}
