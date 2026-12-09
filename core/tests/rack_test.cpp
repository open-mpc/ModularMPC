// The combined rack's profile, built twice from one pack with different modules installed (core/tests/rack.sh):
// ./rack_test all.so some.so, where `some` lacks the 110 and the 112.
#include <dlfcn.h>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <thread>

#include "mpc_vst2_abi.h"
#include "layout.h" // of the build with everything installed
#include "params.h" // the same for both

static int fails = 0;
static void check(const char *what, double got, double want)
{
	const bool ok = std::fabs(got - want) <= 0.02;
	std::printf("%s %-64s %8.3f (%g)\n", ok ? "PASS" : "FAIL", what, got, want);
	fails += !ok;
}
static void sleepMs(int ms) { std::this_thread::sleep_for(std::chrono::milliseconds(ms)); }
static VstIntPtr host(AEffect *, VstInt32 op, VstInt32, VstIntPtr, void *, float) { return op == audioMasterVersion ? 2400 : 0; }

struct Instance {
	AEffect *e = nullptr;
	explicit Instance(const char *path)
	{
		void *h = dlopen(path, RTLD_NOW | RTLD_LOCAL);
		if (!h) { std::printf("dlopen: %s\n", dlerror()); std::exit(1); }
		e = reinterpret_cast<AEffect *(*)(audioMasterCallback)>(dlsym(h, "VSTPluginMain"))(host);
		e->dispatcher(e, effOpen, 0, 0, nullptr, 0);
		e->dispatcher(e, effSetSampleRate, 0, 0, nullptr, 48000.f);
		e->dispatcher(e, effMainsChanged, 0, 1, nullptr, 0);
		sleepMs(300);
	}
	static int idx(const char *id)
	{
		for (int i = 0; i < prm::kNum; ++i)
			if (!std::strcmp(prm::kDefs[i].id, id)) return i;
		std::printf("no parameter %s\n", id);
		std::exit(1);
	}
	// a choice's number from its normalised value (n choices)
	double choice(const char *id, int n) const { return double(e->getParameter(e, idx(id))) * (n - 1); }
	double view(int k) const { char id[16]; std::snprintf(id, sizeof id, "v%d_module", k); return choice(id, lay::kCovered + 1); }
	double slot(int s) const { char id[16]; std::snprintf(id, sizeof id, "s%02d_module", s); return choice(id, lay::kMissing + 1); }
	std::string state() const
	{
		void *p = nullptr;
		const VstIntPtr n = e->dispatcher(e, effGetChunk, 0, 0, &p, 0);
		return std::string(static_cast<const char *>(p), size_t(n));
	}
	std::string extra() const { const std::string s = state(); return s.substr(s.find("centum1;")); }
	void load(const std::string &s) { e->dispatcher(e, effSetChunk, 0, VstIntPtr(s.size()), const_cast<char *>(s.data()), 0); sleepMs(500); }
};

static int place(const char *type)
{
	for (int p = 0; p < lay::kTypes; ++p)
		if (!std::strcmp(lay::kType[p].name, type)) return p + 1;
	return -1;
}

int main(int argc, char **argv)
{
	if (argc < 3) return 2;
	Instance all(argv[1]), some(argv[2]);
	check("64 places", lay::kTypes, 64);
	check("same number of parameters whatever is installed", some.e->numParams, all.e->numParams);
	// the first patch: MIDI-CV (half a unit), the 110 (three units: not on a half column), the single 140
	check("column 0: MIDI-CV", all.view(0), place("MIDI-CV"));
	check("column 1: left free before the wide card", all.view(1), lay::kGap);
	check("column 2: the 110", all.view(2), place("110"));
	check("column 7: covered by it", all.view(7), lay::kCovered);
	const std::string saved = all.state(), patch = all.extra();
	some.load(saved);
	check("without the 110: its slot is Missing", some.slot(1), lay::kMissing);
	check("a missing module is a narrow-plate row: no gap before it", some.view(1), lay::kMissing);
	check("six columns of it", some.view(6), lay::kMissing);
	check("then the 140S, by id, at its new place", some.view(7), place("140S") - 2);
	check("the patch saved again as it came", some.extra() == patch, 1);
	all.load(some.state());
	check("back where it is installed: the 110", all.slot(1), place("110"));
	check("with the same patch", all.extra() == patch, 1);
	check("MIDI-CV still by id", all.slot(0), place("MIDI-CV"));
	std::printf("%s\n", fails ? "FAILED" : "PASSED");
	return fails ? 1 : 0;
}
