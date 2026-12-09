// Would Rack's way of passing signals cost less than ours?
//   Ours: an input holds pointers to the outputs on its net and reads through them (Jack::read).
//   Rack's: the engine copies (and sums) each cable into the input before the module runs, and the module reads its own array.
// 24 modules in a chain, three inputs each (a signal, a CV from further back, one unpatched), little DSP, so the passing shows.
// Build for the device with the SDK's zig, run on a slow and a fast core:  ./bench [voices]
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <memory>
#include <vector>

#include "rack.h"

using namespace cm;

template <bool Copied> struct Chain : Module {
	Chain()
	{
		addIn("SIG");
		addIn("CV");
		addIn("FREE");
		addOut("OUT");
	}
	const char *type() const override { return "CHAIN"; }
	void prepare(double) override {}
	double in(int j, int c, double normal) const
	{
		const Jack &k = jacks[size_t(j)];
		if (Copied)
			return k.plugged ? k.voltage(c) : normal;
		return k.channels > 0 && c == 0 ? k.read(normal) : k.readVoice(c, normal);
	}
	void tick(const Bus &) override
	{
		int n = Copied ? jacks[0].channels : jacks[0].netChannels();
		n = n < 1 ? 1 : n;
		jacks[3].channels = n;
		for (int c = 0; c < n; ++c)
			jacks[3].setVoltage(c, 0.5 * in(0, c, 1.0) + 0.1 * in(1, c, 0.0) + in(2, c, 0.01));
	}
};
struct Src : Module {
	int n = 1;
	Src() { addOut("OUT"); }
	const char *type() const override { return "SRC"; }
	void prepare(double) override {}
	void tick(const Bus &) override
	{
		jacks[0].channels = n;
		for (int c = 0; c < n; ++c)
			jacks[0].setVoltage(c, 1);
	}
};

template <bool Copied> double run(int voices)
{
	constexpr int N = 24;
	std::vector<std::unique_ptr<Module>> m;
	auto s = std::make_unique<Src>();
	s->n = voices;
	m.push_back(std::move(s));
	for (int i = 0; i < N; ++i)
		m.push_back(std::make_unique<Chain<Copied>>());
	struct C { const Jack *from; Jack *to; };
	std::vector<std::vector<C>> cables(m.size());
	for (int i = 1; i <= N; ++i) {
		for (int j = 0; j < 2; ++j) {
			Jack &to = m[size_t(i)]->jacks[size_t(j)];
			const Jack *from = &m[size_t(j == 0 ? i - 1 : i / 2)]->jacks.back();
			to.plugged = true;
			to.net = {from};
			cables[size_t(i)].push_back({from, &to});
		}
	}
	const Bus bus;
	double sum = 0;
	const int samples = 400000;
	const auto t0 = std::chrono::steady_clock::now();
	for (int k = 0; k < samples; ++k) {
		for (size_t i = 0; i < m.size(); ++i) {
			if (Copied)
				for (const C &c : cables[i]) {
					c.to->channels = c.from->channels;
					for (int v = 0; v < c.from->channels; ++v)
						c.to->setVoltage(v, c.from->voltage(v));
				}
			m[i]->tick(bus);
		}
		sum += m.back()->jacks.back().out;
	}
	const double ns = std::chrono::duration<double, std::nano>(std::chrono::steady_clock::now() - t0).count() / samples / N;
	if (sum == 123) std::puts("");
	return ns;
}

int main(int argc, char **argv)
{
	for (const int voices : {1, 4, 16}) {
		if (argc > 1 && voices != std::atoi(argv[1])) continue;
		const double a = run<false>(voices), b = run<true>(voices), a2 = run<false>(voices), b2 = run<true>(voices);
		std::printf("%2d voice(s): ours %6.1f ns a module, Rack's way %6.1f\n", voices, a < a2 ? a : a2, b < b2 ? b : b2);
	}
}
