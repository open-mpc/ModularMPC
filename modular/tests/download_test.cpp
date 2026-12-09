// A series that is not in the folder, downloaded through the Modules page from a catalog on this computer, applied, and (the plugin added
// again) there: placed in a rack and saved by its ids. Run by tests/download_test.sh (the 900 Series).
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
static bool waitFor(const char *id, const char *want, int ms = 20000)
{
	for (int t = 0; t < ms; t += 100) {
		if (text(id).find(want) != std::string::npos) return true;
		sleepMs(100);
	}
	return false;
}

int main(int argc, char **argv)
{
	if (argc < 3) return 2;
	const std::string folder = argv[2];
	setenv("MPC_PLUGIN_FOLDER", argv[2], 1);
	void *h = dlopen(argv[1], RTLD_NOW);
	if (!h) { std::printf("dlopen: %s\n", dlerror()); return 1; }
	e = open(h);
	check("without the pack: 27 modules, two series", has(text("md_t_allow"), "27 of 64") && text("md_fname3").empty(), text("md_t_allow"));
	setInt("md_show", 2); sleepMs(1500);                 // Available: the catalog is asked for
	check("the catalog adds the series: 16 modules to download", waitFor("md_fname3", "900 Series") && text("md_fcnt3") == "16", text("md_fname3") + " " + text("md_fcnt3"));
	check("listed under Available, not downloaded", text("md_t_state") == "Not downloaded" && text("md_t_act_txt") == "Download" && has(text("md_t_cost"), "MB download"),
	      text("md_name0") + " / " + text("md_t_state") + " / " + text("md_t_cost"));
	check("nothing was written by looking", slurp(folder + "/Packs/sys-55-native.so").empty());
	tap("md_b_act");
	check("downloaded, and its modules queued", waitFor("md_t_note", "Downloaded: tap Apply") && has(text("md_t_allow"), "43 of 64"), text("md_t_note") + " / " + text("md_t_allow"));
	check("the files are in the folder", !slurp(folder + "/Packs/sys55.921.module.json").empty() && !slurp(folder + "/Packs/sys-55.files").empty());
	check("the log says so", has(slurp(folder + "/modularmpc.log"), "download sys-55: 16 module(s)"));
	tap("md_b_apply"); sleepMs(2500);
	check("applied: the set names them", has(slurp(folder + "/rackset.txt"), "sys55.921"));
	const std::string tui = slurp(folder + "/Plugin Skins/TUI.json");
	check("and the skin draws them", has(tui, "card_921.png") && has(tui, "md_thumb_921.png"));
	{
		std::string missing;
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
	check("after adding it again: all 43, three series", has(text("md_t_allow"), "43 of 64") && text("md_fname3") == "900 Series", text("md_t_allow"));
	e->setParameter(e, idx("s05_module"), 0.f);
	std::string state;
	{
		void *p = nullptr;
		const int n = int(e->dispatcher(e, effGetChunk, 0, 0, &p, 0));
		state.assign(static_cast<char *>(p), size_t(n));
	}
	check("the plugin runs with them", !state.empty());
	e->dispatcher(e, effMainsChanged, 0, 0, nullptr, 0);
	e->dispatcher(e, effClose, 0, 0, nullptr, 0);
	std::printf("%s\n", fails ? "FAILED" : "PASSED");
	return fails ? 1 : 0;
}
