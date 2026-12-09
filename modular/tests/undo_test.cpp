// Undo and redo of cable changes, as the ACTIONS menu's buttons do them.
//   ./build/undo_test <plugin .so> <plugin folder>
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
static void check(const char *what, bool ok) { std::printf("%s %s\n", ok ? "PASS" : "FAIL", what); fails += !ok; }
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
static void touch(float px, float py)
{
	e->setParameter(e, prm::k_tcx, px / lay::kPageW);
	e->setParameter(e, prm::k_tcy, py == 0 ? 0.f : 1.f - py / lay::kPageH);
	sleepMs(10);
}
static void lift() { touch(0, 0); sleepMs(10); }
static std::string chunk()
{
	void *p = nullptr;
	VstIntPtr n = e->dispatcher(e, effGetChunk, 0, 0, &p, 0);
	std::string s(static_cast<const char *>(p), size_t(n));
	const size_t at = s.find("modmpc1;");
	return at == std::string::npos ? "?" : s.substr(at);
}
static int typeIndex(const char *n) { for (int t = 0; t < lay::kTypes; ++t) if (!std::strcmp(lay::kType[t].name, n)) return t; return -1; }
static float val(const char *id) { return e->getParameter(e, idx(id)); }
static void tapButton(const char *id) { e->setParameter(e, idx(id), 1.f); sleepMs(30); e->setParameter(e, idx(id), 0.f); sleepMs(400); }
static void tapJack(int type, int col, int j) { touch(col * lay::kColW + lay::kType[type].jacks[j].x, lay::kType[type].jacks[j].y); lift(); }

int main(int argc, char **argv)
{
	if (argc < 3) return 2;
	usePlaces(argv[2]);
	setenv("MPC_PLUGIN_FOLDER", argv[2], 1);
	void *h = dlopen(argv[1], RTLD_NOW);
	if (!h) { std::printf("dlopen: %s\n", dlerror()); return 1; }
	e = reinterpret_cast<AEffect *(*)(audioMasterCallback)>(dlsym(h, "VSTPluginMain"))(host);
	e->dispatcher(e, effOpen, 0, 0, nullptr, 0);
	e->dispatcher(e, effSetSampleRate, 0, 0, nullptr, 48000.f);
	e->dispatcher(e, effMainsChanged, 0, 1, nullptr, 0);
	sleepMs(500);
	const int keys = typeIndex("KEYS"), vco = typeIndex("VCO");
	e->setParameter(e, idx("s00_module"), float(keys + 1) / float(prm::kDefs[idx("s00_module")].count - 1));
	e->setParameter(e, idx("s01_module"), float(vco + 1) / float(prm::kDefs[idx("s01_module")].count - 1));
	sleepMs(500);
	const std::string c0 = chunk();
	check("nothing to undo or redo at first", val("act_undo_ok") == 0.f && val("act_redo_ok") == 0.f);
	tapJack(keys, 0, 0);           // KEYS CV
	tapJack(vco, 1, 1);            // VCO V/OCT
	sleepMs(200);
	const std::string c1 = chunk();
	check("tap, tap: a cable", c1 != c0);
	check("Undo is available, Redo is not", val("act_undo_ok") == 1.f && val("act_redo_ok") == 0.f);
	e->setParameter(e, idx("act_open"), 1.f);
	sleepMs(100);
	tapButton("act_b_undo");
	check("Undo takes the cable away", chunk() == c0);
	check("Redo is available, Undo is not", val("act_redo_ok") == 1.f && val("act_undo_ok") == 0.f);
	check("the menu closes", val("act_open") == 0.f);
	tapButton("act_b_redo");
	check("Redo puts it back, as it was", chunk() == c1);
	// a new cable after an undo drops the redo history
	tapButton("act_b_undo");
	tapJack(keys, 0, 1);           // KEYS GATE
	tapJack(vco, 1, 0);            // VCO FM IN
	sleepMs(200);
	check("a new cable clears Redo", val("act_redo_ok") == 0.f && val("act_undo_ok") == 1.f);
	// the Clear button is one step too
	const std::string c2 = chunk();
	e->setParameter(e, idx("clear"), 1.f); sleepMs(30); e->setParameter(e, idx("clear"), 0.f); sleepMs(400);
	check("Clear removed the cable", chunk() != c2);
	tapButton("act_b_undo");
	check("and Undo brings it back", chunk() == c2);
	// cable colours: by function, a cable takes the colour of what it carries (0 red, 1 yellow, 2 blue, 3 green)
	auto colours = [&]() {
		std::vector<int> v;
		const std::string c = chunk();
		for (size_t at = 0; at < c.size();) {
			const size_t end = c.find(';', at);
			if (end == std::string::npos) break;
			int a = 0, b = 0, col = 0;
			if (std::sscanf(c.c_str() + at, "%d,%d,%d", &a, &b, &col) == 3) v.push_back(col);
			at = end + 1;
		}
		return v;
	};
	e->setParameter(e, idx("clear"), 1.f); sleepMs(30); e->setParameter(e, idx("clear"), 0.f); sleepMs(400);
	e->setParameter(e, idx("cable_col"), 1.f);                // the last choice: By function
	sleepMs(50);
	tapJack(keys, 0, 0); tapJack(vco, 1, 1);                  // KEYS CV -> VCO V/OCT: pitch
	tapJack(keys, 0, 1); tapJack(vco, 1, 0);                  // KEYS GATE -> VCO FM IN
	sleepMs(200);
	const std::vector<int> byFn = colours();
	check("by function: pitch is yellow, a gate is red", byFn.size() == 2 && byFn[0] == 1 && byFn[1] == 0);
	// random: a rack plays the same each time (a fixed seed), and the colours are in range
	e->setParameter(e, idx("clear"), 1.f); sleepMs(30); e->setParameter(e, idx("clear"), 0.f); sleepMs(400);
	e->setParameter(e, idx("cable_col"), 0.5f);               // Random
	sleepMs(50);
	for (int i = 0; i < 3; ++i) { tapJack(keys, 0, 0); tapJack(vco, 1, 1); }
	const std::vector<int> rnd = colours();
	bool inRange = !rnd.empty();
	for (int c : rnd) inRange = inRange && c >= 0 && c < lay::kColours;
	check("random: every colour is one of the four", inRange);
	// bypass, from the Actions menu: of the module that has the Q-Links (the first patch gives them to the VCF, slot 3), saved with the patch
	auto bypassedColumns = [&] { int n = 0; for (int k = 0; k < lay::kCols; ++k) n += val(("v" + std::to_string(k) + "_byp").c_str()) > 0.5f; return n; };
	e->setParameter(e, idx("act_bypass"), 1.f);
	sleepMs(200);
	check("bypass is not taken while the menu is closed", chunk().find(";b2;") == std::string::npos);
	e->setParameter(e, idx("act_bypass"), 0.f);
	e->setParameter(e, idx("act_open"), 1.f);
	sleepMs(200);
	e->setParameter(e, idx("act_bypass"), 1.f);
	sleepMs(400);
	check("Bypass: saved with the patch", chunk().find(";b2;") != std::string::npos);
	check("and its column says so", bypassedColumns() == 1);
	void *kept = nullptr;
	const VstIntPtr keptSize = e->dispatcher(e, effGetChunk, 0, 0, &kept, 0);
	const std::string state(static_cast<const char *>(kept), size_t(keptSize));
	e->setParameter(e, idx("act_bypass"), 0.f);
	sleepMs(400);
	check("off again", chunk().find(";b2;") == std::string::npos && bypassedColumns() == 0);
	e->setParameter(e, idx("act_open"), 0.f);
	sleepMs(100);
	e->dispatcher(e, effSetChunk, 0, VstIntPtr(state.size()), const_cast<char *>(state.data()), 0);
	sleepMs(1500);
	check("a loaded patch brings its bypass back", chunk().find(";b2;") != std::string::npos && bypassedColumns() == 1);
	// the Clear modules button empties the rack, and its cables go
	auto tapClearMods = [&] { e->setParameter(e, idx("clear_mods"), 1.f); sleepMs(30); e->setParameter(e, idx("clear_mods"), 0.f); sleepMs(600); };
	tapClearMods();
	check("Clear modules, one tap: nothing removed, the confirm line shows", chunk().find("basics.") != std::string::npos && e->getParameter(e, idx("clear_arm")) > 0.5f);
	sleepMs(4200);
	check("and the confirm line goes away on its own", e->getParameter(e, idx("clear_arm")) < 0.5f);
	tapClearMods();
	check("a tap after that is a first tap again", chunk().find("basics.") != std::string::npos);
	tapClearMods();
	const std::string after = chunk();
	check("Clear modules: no module left in the rack", after.find("basics.") == std::string::npos);
	check("and no cable", colours().empty());
	e->dispatcher(e, effMainsChanged, 0, 0, nullptr, 0);
	e->dispatcher(e, effClose, 0, 0, nullptr, 0);
	dlclose(h);
	std::printf("%s\n", fails ? "FAILED" : "PASSED");
	return fails ? 1 : 0;
}
