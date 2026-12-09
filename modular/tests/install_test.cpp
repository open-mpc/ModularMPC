// ModularMPC with a smaller set of modules installed (rackset.txt, and its skin put together by core/tools/compose_skin.py):
// the places follow the set, a patch's module that is not in it shows as Missing and keeps its id, and an installed one works.
//   ./build/install_test <plugin .so> <folder holding rackset.txt> [dump file]
#include <dlfcn.h>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <thread>
#include <vector>

#include "mpc_vst2_abi.h"
#include "layout.h"
#include "params.h"
#include "places.h"

static int fails = 0;
static void check(const char *what, double got, double lo, double hi)
{
	const bool ok = got >= lo && got <= hi;
	std::printf("%s %-56s %9.4f (%g .. %g)\n", ok ? "PASS" : "FAIL", what, got, lo, hi);
	fails += !ok;
}
static void sleepMs(int ms) { std::this_thread::sleep_for(std::chrono::milliseconds(ms)); }
static VstIntPtr host(AEffect *, VstInt32 op, VstInt32, VstIntPtr, void *, float) { return op == audioMasterVersion ? 2400 : 0; }
static AEffect *e;
static int idx(const char *id)
{
	for (int i = 0; i < prm::kNum; ++i)
		if (!std::strcmp(prm::kDefs[i].id, id)) return i;
	std::printf("no parameter %s\n", id);
	std::exit(1);
}
static int menu(const char *id) { return int(std::lround(e->getParameter(e, idx(id)) * float(prm::kDefs[idx(id)].count - 1))); }
static std::string shown(const char *id)
{
	char b[256] = {};
	e->dispatcher(e, effGetParamDisplay, idx(id), 0, b, 0);
	return b;
}
static double render(double secs)
{
	std::vector<float> l(256), r(256);
	float *outs[2] = {l.data(), r.data()};
	double sum = 0;
	long n = 0;
	for (int b = 0; b < int(secs * 48000 / 256); ++b) {
		e->processReplacing(e, nullptr, outs, 256);
		for (float v : l) { sum += double(v) * v; ++n; }
	}
	return std::sqrt(sum / double(n));
}
static void midi(int status, int d1, int d2)
{
	VstMidiEvent m{};
	m.type = kVstMidiType;
	m.byteSize = sizeof m;
	m.midiData[0] = char(status);
	m.midiData[1] = char(d1);
	m.midiData[2] = char(d2);
	VstEvents ev{};
	ev.numEvents = 1;
	ev.events[0] = reinterpret_cast<VstEvent *>(&m);
	e->dispatcher(e, effProcessEvents, 0, 0, &ev, 0);
}

int main(int argc, char **argv)
{
	if (argc < 3) return 2;
	usePlaces(argv[2]);
	setenv("MPC_PLUGIN_FOLDER", argv[2], 1);
	std::vector<std::string> set;
	if (FILE *f = std::fopen((std::string(argv[2]) + "/rackset.txt").c_str(), "r")) {
		char line[128];
		while (std::fgets(line, sizeof line, f)) { std::string s(line); while (!s.empty() && (s.back() == '\n' || s.back() == '\r')) s.pop_back(); if (!s.empty()) set.push_back(s); }
		std::fclose(f);
	}
	auto placeOf = [&](const char *id) { for (size_t i = 0; i < set.size(); ++i) if (set[i] == id) return int(i) + 1; return 0; };
	void *h = dlopen(argv[1], RTLD_NOW);
	if (!h) { std::printf("dlopen: %s\n", dlerror()); return 1; }
	e = reinterpret_cast<AEffect *(*)(audioMasterCallback)>(dlsym(h, "VSTPluginMain"))(host);
	check("parameters: the same table whatever is installed", e->numParams, prm::kNum, prm::kNum);
	e->dispatcher(e, effOpen, 0, 0, nullptr, 0);
	e->dispatcher(e, effSetSampleRate, 0, 0, nullptr, 48000.f);
	e->dispatcher(e, effMainsChanged, 0, 1, nullptr, 0);
	sleepMs(400);
	// the first patch (KEYS VCO VCF ADSR VCA): KEYS, VCO and VCF are in the set, ADSR and VCA are not
	check("slot 1: KEYS, at its place in the set", menu("s00_module"), placeOf("basics.keys"), placeOf("basics.keys"));
	check("and its name in the menu", shown("s00_module") == "KEYS", 1, 1);
	check("slot 2: VCO", menu("s01_module"), placeOf("basics.vco"), placeOf("basics.vco"));
	check("slot 4: ADSR, not installed: Missing", menu("s03_module"), lay::kMissing, lay::kMissing);
	check("slot 5: VCA, Missing too", menu("s04_module"), lay::kMissing, lay::kMissing);
	void *p = nullptr;
	VstIntPtr n = e->dispatcher(e, effGetChunk, 0, 0, &p, 0);
	const std::string state(static_cast<const char *>(p), size_t(n));
	check("saved: the missing modules keep their ids", state.find("m3=basics.adsr:") != std::string::npos && state.find("m4=basics.vca:") != std::string::npos, 1, 1);
	check("a free place reads as one", shown("s10_module").rfind("-", 0) == 0 || shown("s10_module") == "Empty", 1, 1);
	// put the 110 (installed) in slot 7 and play it straight to the output
	const int p110 = placeOf("sysm100.110");
	e->setParameter(e, idx("s06_module"), float(p110) / float(prm::kDefs[idx("s06_module")].count - 1));
	sleepMs(300);
	check("slot 7: the 110", menu("s06_module"), p110, p110);
	if (argc > 3) { // the screen, for core/tools/preview_skin.py
		FILE *f = std::fopen(argv[3], "w");
		for (int i = 0; i < prm::kNum; ++i) std::fprintf(f, "%d %.6f\n", i, double(e->getParameter(e, i)));
		std::fprintf(f, "status installed: %zu modules\n", set.size());
		std::fclose(f);
	}
	// cables to modules that are not installed are not kept, so nothing reaches the output: patch the VCO's output (its end of the saved
	// VCO -> VCF cable) to the bottom row's L (its jack 0) and reload
	{
		void *q = nullptr;
		VstIntPtr m = e->dispatcher(e, effGetChunk, 0, 0, &q, 0);
		std::string s(static_cast<const char *>(q), size_t(m));
		const int NJ = lay::kJacks, outL = lay::kSlots * NJ;
		int vcoOut = -1;
		for (size_t at = s.find("i1;"); at != std::string::npos && at < s.size();) {
			const size_t end = s.find(';', at);
			if (end == std::string::npos) break;
			int a, b, c;
			if (std::sscanf(s.c_str() + at, "%d,%d,%d", &a, &b, &c) == 3) {
				if (a / NJ == 1 && b / NJ == 2) vcoOut = a;
				if (b / NJ == 1 && a / NJ == 2) vcoOut = b;
			}
			at = end + 1;
		}
		check("the VCO -> VCF cable is kept", vcoOut >= 0, 1, 1);
		const std::string add = std::to_string(vcoOut) + "," + std::to_string(outL) + ",0;";
		const size_t start = s.find("modmpc1;"); // the extra state (pack.h kState), last in the chunk after its length
		s += add;
		const uint32_t len = uint32_t(s.size() - start);
		for (int b = 0; b < 4; ++b) s[start - 4 + size_t(b)] = char(len >> (8 * b) & 0xff);
		e->dispatcher(e, effSetChunk, 0, VstIntPtr(s.size()), s.data(), 0);
		sleepMs(400);
	}
	midi(0x90, 60, 100);
	render(0.3);
	check("plays: the VCO patched straight to the output (a drone)", render(0.3), 0.005, 1);
	midi(0x80, 60, 0);
	e->dispatcher(e, effMainsChanged, 0, 0, nullptr, 0);
	e->dispatcher(e, effClose, 0, 0, nullptr, 0);
	dlclose(h);
	std::printf("%s\n", fails ? "FAILED" : "PASSED");
	return fails ? 1 : 0;
}
