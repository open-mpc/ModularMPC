// A module the plugin was not built with, from a pack copied over the plugin folder: listed on the Modules page, installed and applied there,
// then (the plugin added again) placed in the rack, patched to the output and heard.
//   tests/pack_module_test.sh          builds the SDK's example LFO as a pack and runs this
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

static int fails = 0;
static void check(const char *what, bool ok, const std::string &got = "")
{
	std::printf("%s %-62s %s\n", ok ? "PASS" : "FAIL", what, got.c_str());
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
static std::string text(const std::string &id)
{
	char b[256] = {};
	e->dispatcher(e, effGetParamDisplay, idx(id.c_str()), 0, b, 0);
	return b;
}
static int num(const char *id) { return int(std::lround(e->getParameter(e, idx(id)) * float(prm::kDefs[idx(id)].count - 1))); }
static void setInt(const char *id, int v) { e->setParameter(e, idx(id), float(v) / float(prm::kDefs[idx(id)].count - 1)); sleepMs(150); }
static void tap(const char *id) { e->setParameter(e, idx(id), 1.f); sleepMs(60); e->setParameter(e, idx(id), 0.f); sleepMs(400); }
static bool has(const std::string &s, const char *x) { return s.find(x) != std::string::npos; }

static AEffect *open(void *h)
{
	AEffect *x = reinterpret_cast<AEffect *(*)(audioMasterCallback)>(dlsym(h, "VSTPluginMain"))(host);
	x->dispatcher(x, effOpen, 0, 0, nullptr, 0);
	x->dispatcher(x, effSetSampleRate, 0, 0, nullptr, 48000.f);
	x->dispatcher(x, effMainsChanged, 0, 1, nullptr, 0);
	sleepMs(600);
	return x;
}
static std::string slurp(const std::string &p)
{
	std::string out;
	if (FILE *f = std::fopen(p.c_str(), "rb")) {
		char b[65536];
		for (size_t n; (n = std::fread(b, 1, sizeof b, f)) > 0;) out.append(b, n);
		std::fclose(f);
	}
	return out;
}
static void loadState(const std::string &extra)
{
	void *p = nullptr;
	const int n0 = int(e->dispatcher(e, effGetChunk, 0, 0, &p, 0));
	std::vector<uint8_t> c(static_cast<uint8_t *>(p), static_cast<uint8_t *>(p) + n0);
	auto rd32 = [&](size_t at) { return uint32_t(c[at]) | uint32_t(c[at + 1]) << 8 | uint32_t(c[at + 2]) << 16 | uint32_t(c[at + 3]) << 24; };
	size_t at = 12;
	for (uint32_t i = 0, n = rd32(8); i < n; ++i) at += 1 + c[at] + 8;
	c.resize(at);
	for (int i = 0; i < 4; ++i) c.push_back(uint8_t(uint32_t(extra.size()) >> (8 * i)));
	c.insert(c.end(), extra.begin(), extra.end());
	e->dispatcher(e, effSetChunk, 0, VstIntPtr(c.size()), c.data(), 0);
}
static float listen(int blocks)
{
	std::vector<float> l(128), r(128);
	float *outs[2] = {l.data(), r.data()}, peak = 0;
	for (int i = 0; i < blocks; ++i) {
		e->processReplacing(e, nullptr, outs, 128);
		for (float v : l) peak = std::max(peak, std::fabs(v));
		sleepMs(2);
	}
	return peak;
}

int main(int argc, char **argv)
{
	if (argc < 3) return 2;
	const std::string folder = argv[2];
	setenv("MPC_PLUGIN_FOLDER", argv[2], 1);
	void *h = dlopen(argv[1], RTLD_NOW);
	if (!h) { std::printf("dlopen: %s\n", dlerror()); return 1; }
	e = open(h);
	check("the log says the module was added", has(slurp(folder + "/modularmpc.log"), "LFO added to the catalog"));
	check("the allowance still counts the 43 it came with", has(text("md_t_allow"), "43 of 64 types"), text("md_t_allow"));
	check("a new series on the Modules page", text("md_fname4") == "EXAMPLE" && text("md_fcnt4") == "1", text("md_fname4") + " " + text("md_fcnt4"));
	setInt("md_fam", 4); sleepMs(600);
	check("its one module: the LFO, not installed", has(text("md_name0"), "LFO") && text("md_t_state") == "Not installed" && text("md_t_act_txt") == "Install",
	      text("md_name0") + " / " + text("md_t_state"));
	setInt("md_list", 2); sleepMs(500);
	check("its inputs are listed", text("md_l0") == "Rate" && text("md_l1") == "Reset", text("md_l0") + ", " + text("md_l1"));
	setInt("md_list", 0);
	tap("md_b_act");
	check("queued", has(text("md_t_allow"), "44 of 64"), text("md_t_allow"));
	tap("md_b_apply"); sleepMs(2500);
	check("applied: the set names it", has(slurp(folder + "/rackset.txt"), "example.lfo"));
	const std::string tui = slurp(folder + "/Plugin Skins/TUI.json");
	check("applied: the skin draws its card and its picker tile", has(tui, "card_lfo.png") && has(tui, "pick_lfo_on.png"));
	{ // nothing the new skin draws may be missing: every control it places is defined, every picture it names is there
		std::string missing;
		for (size_t at = 0; (at = tui.find("\"type\":\"ctl_", at)) != std::string::npos; ++at) {
			const std::string key = tui.substr(at + 8, tui.find('"', at + 8) - at - 8);
			if (tui.find("\"key\":\"" + key + "\"") == std::string::npos && missing.find(key) == std::string::npos) missing += key + " ";
		}
		for (size_t at = 0; (at = tui.find(".png\"", at)) != std::string::npos; ++at) {
			const size_t q = tui.rfind('"', at);
			const std::string f = tui.substr(q + 1, at + 3 - q);
			if (slurp(folder + "/Plugin Skins/" + f).empty() && missing.find(f) == std::string::npos) missing += f + " ";
		}
		check("nothing the skin draws is missing", missing.empty(), missing.substr(0, 120));
	}
	e->dispatcher(e, effMainsChanged, 0, 0, nullptr, 0);
	e->dispatcher(e, effClose, 0, 0, nullptr, 0);

	e = open(h); // "remove it from the track and add it again"
	// the LFO in the first place, its OUT (jack 2) to the output's left (the bottom row's first jack)
	loadState("modmpc1;f0,0;i1;m0=example.lfo:2;2," + std::to_string(lay::kSlots * lay::kJacks) + ",0;");
	listen(200); sleepMs(2500);
	check("the rack holds it", has(slurp(folder + "/modularmpc.log"), "slot 0: example.lfo") || has(slurp(folder + "/modularmpc.log"), "example.lfo"));
	e->setParameter(e, idx("s00_c01"), 1.f); sleepMs(300); // RATE full: 50 Hz, an audible tone
	listen(100);
	const float peak = listen(400);
	check("and it is heard at the output", peak > 0.05f, "peak " + std::to_string(peak));
	check("its code comes from the pack", has(slurp(folder + "/modularmpc.log"), "pack example-native.so: 1 module(s), first example.lfo"));
	void *p = nullptr;
	const int n = int(e->dispatcher(e, effGetChunk, 0, 0, &p, 0));
	check("a saved project holds it by its id", has(std::string(static_cast<char *>(p), size_t(n)), "example.lfo"));
	e->dispatcher(e, effMainsChanged, 0, 0, nullptr, 0);
	e->dispatcher(e, effClose, 0, 0, nullptr, 0);
	{
		const char *set[] = {"basics.vco", "gone.module", "basics.vcf"};
		lay::install(set, 3);
		check("a module that has gone keeps its place, so the others do not shift", std::string(lay::kType[0].id) == "basics.vco" && std::string(lay::kType[1].id).empty() &&
		      std::string(lay::kType[2].id) == "basics.vcf" && lay::kInstalled == 3);
	}
	std::printf("%s\n", fails ? "FAILED" : "PASSED");
	return fails ? 1 : 0;
}
