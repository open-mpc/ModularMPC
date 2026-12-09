// BASICS EXTRA's modules (VCV Fundamental's LFO, VCMixer, Noise) behave as the originals do: loaded from the pack's own library.
//   extra_modules_test <plugin folder with Packs/basics-extra-native.so>   (built with make_pack.py --native-gcc)
#include <cmath>
#include <cstdio>
#include <string>

#include "pack_host.h"

static int fails = 0;
static void check(const char *what, bool ok, const std::string &more = "")
{
	std::printf("%s %-62s %s\n", ok ? "PASS" : "FAIL", what, more.c_str());
	fails += !ok;
}

int main(int argc, char **argv)
{
	cm::loadPacks(argv[1]);
	for (const std::string &l : cm::packs().log) std::printf("   %s\n", l.c_str());
	check("the three modules are there", cm::packs().modules.size() == 3);
	const double fs = 96000;
	cm::Bus bus;
	{
		auto m = cm::makeFromPack("basics.lfo");
		m->prepare(fs);
		for (cm::Jack &j : m->jacks) if (j.isOutput) j.plugged = true;
		const int sin = m->jack("SIN"), sqr = m->jack("SQR");
		double lo = 1e9, hi = -1e9, high = 0, n = 0;
		bool finite = true;
		for (int i = 0; i < int(fs * 3); ++i) {
			m->tick(bus);
			const double v = m->jacks[size_t(sin)].out;
			finite = finite && std::isfinite(v);
			lo = std::min(lo, v); hi = std::max(hi, v);
			high += m->jacks[size_t(sqr)].out > 0; ++n;
		}
		check("LFO: a sine from 0 to 10 V, as the original starts", finite && lo > -0.2 && lo < 0.2 && hi > 9.8 && hi < 10.2, std::to_string(lo) + " .. " + std::to_string(hi));
		check("LFO: its square is high half the time", std::fabs(high / n - 0.5) < 0.02, std::to_string(high / n));
		m->controls[size_t(m->control("RANGE"))].value = 0;     // the other position of the offset switch: 5 V either way
		m->prepare(fs);
		lo = 1e9;
		for (int i = 0; i < int(fs * 2); ++i) { m->tick(bus); lo = std::min(lo, m->jacks[size_t(sin)].out); }
		check("LFO: its range switch makes the sine bipolar", lo < -4.8, std::to_string(lo));
	}
	{
		auto m = cm::makeFromPack("basics.noise");
		m->prepare(fs);
		for (cm::Jack &j : m->jacks) j.plugged = true;
		double sum[6] = {}, n = 0;
		bool finite = true;
		for (int i = 0; i < int(fs); ++i, ++n) {
			m->tick(bus);
			for (size_t k = 0; k < 6; ++k) { const double v = m->jacks[k].out; finite = finite && std::isfinite(v); sum[k] += v * v; }
		}
		const double white = std::sqrt(sum[0] / n);
		check("NOISE: white noise at about 3.5 V rms (a 5 V sine's)", white > 3.0 && white < 4.0, std::to_string(white));
		bool same = true, silent = true;
		for (size_t k = 0; k < 6; ++k) { same = same && std::sqrt(sum[k] / n) > 0.5; silent = silent && sum[k] > 0; }
		check("NOISE: every colour makes a signal, all finite", finite && silent && same);
	}
	{
		auto m = cm::makeFromPack("basics.mixer");
		m->prepare(fs);
		cm::Jack a, b;
		a.isOutput = b.isOutput = true;
		a.out = 2; b.out = -0.5;
		const int in1 = m->jack("IN 1"), in2 = m->jack("IN 2"), out = m->jack("MIX OUT");
		m->jacks[size_t(in1)].plugged = m->jacks[size_t(in2)].plugged = m->jacks[size_t(out)].plugged = true;
		m->jacks[size_t(in1)].net = {&a};
		m->jacks[size_t(in2)].net = {&b};
		for (int i = 0; i < 100; ++i) m->tick(bus);
		check("MIXER: two inputs at unity add up", std::fabs(m->jacks[size_t(out)].out - 1.5) < 1e-4, std::to_string(m->jacks[size_t(out)].out));
		m->controls[size_t(m->control("LEVEL 1"))].value = 0;
		for (int i = 0; i < 100; ++i) m->tick(bus);
		check("MIXER: a channel's fader at the bottom takes it out", std::fabs(m->jacks[size_t(out)].out + 0.5) < 1e-4, std::to_string(m->jacks[size_t(out)].out));
	}
	std::printf("%s\n", fails ? "FAILED" : "PASSED");
	return fails ? 1 : 0;
}
