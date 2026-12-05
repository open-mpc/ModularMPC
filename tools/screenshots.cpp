// The README's pictures: drive the built plugin offline and write parameter dumps for tools/preview_skin.py (tools/screenshots.sh).
#include <dlfcn.h>
#include <sys/stat.h>
#include <chrono>
#include <cstdio>
#include <cstring>
#include <string>
#include <thread>
#include <vector>
#include <dirent.h>
#include <algorithm>
#include "mpc_vst2_abi.h"
#include "params.h"
#include "layout.h"
#include "preset_ui.h"
#include "xpl_presets.h"

static AEffect *e;
static std::string outDir, folder;
static VstIntPtr host(AEffect *, VstInt32 op, VstInt32, VstIntPtr, void *, float) { return op == audioMasterVersion ? 2400 : 0; }
static void sleepMs(int ms) { std::this_thread::sleep_for(std::chrono::milliseconds(ms)); }
static int idx(const char *id) { for (int i = 0; i < prm::kNum; ++i) if (!strcmp(prm::kDefs[i].id, id)) return i; return -1; }
static void set(const std::string &id, float v, int ms = 100) { e->setParameter(e, idx(id.c_str()), v); sleepMs(ms); }
static void render(double secs)
{
	std::vector<float> l(256), r(256);
	float *outs[2] = {l.data(), r.data()};
	for (int b = 0; b < int(secs * 48000 / 256); ++b) e->processReplacing(e, nullptr, outs, 256);
}
static void dump(const std::string &name)
{
	sleepMs(1500);
	FILE *f = fopen((outDir + "/" + name + ".txt").c_str(), "w");
	for (int i = 0; i < prm::kNum; ++i) fprintf(f, "%d %.6f\n", i, double(e->getParameter(e, i)));
	for (int i = 0; i < prm::kNum; ++i)
		if (i == prm::k_kb_name || i == prm::k_pr_info || (i >= prm::k_pr_row0 && i < prm::k_pr_row0 + cm::PresetUi::kRows)) {
			char b[256] = {};
			e->dispatcher(e, effGetParamDisplay, i, 0, b, 0);
			fprintf(f, "text %d %s\n", i, b);
		}
	fclose(f);
}
static void load(const char *preset)
{
	std::string path;
	if (DIR *d = opendir((folder + "/Presets").c_str())) {
		while (dirent *de = readdir(d))
			if (strstr(de->d_name, preset)) path = folder + "/Presets/" + de->d_name;
		closedir(d);
	}
	const std::string text = xplkit::readAll(path);
	const std::vector<uint8_t> bank = xplkit::unbase64(xplkit::between(text, "<state64>", "</state64>"));
	std::vector<uint8_t> state(bank.begin() + 160, bank.end());
	e->dispatcher(e, effSetChunk, 0, VstIntPtr(state.size()), state.data(), 0);
	sleepMs(400);
	render(0.5);
	sleepMs(300);
}

int main(int argc, char **argv)
{
	if (argc < 3) return 2;
	void *h = dlopen(argv[1], RTLD_NOW);
	if (!h) { printf("%s\n", dlerror()); return 1; }
	outDir = argv[2];
	folder = getenv("MPC_PLUGIN_FOLDER");
	// a few saved presets for the SETTINGS page
	const std::string user = xplkit::userDir(folder);
	xplkit::makeDirs(user);
	for (const char *n : {"Acid Line", "Brass Stab", "Deep Drone", "Evening Pad", "Glass Bell"}) {
		FILE *f = fopen((user + "/" + n + ".xpl").c_str(), "w");
		fclose(f);
	}
	auto entry = (AEffect * (*)(audioMasterCallback)) dlsym(h, "VSTPluginMain");
	e = entry(host);
	e->dispatcher(e, effOpen, 0, 0, nullptr, 0);
	e->dispatcher(e, effSetSampleRate, 0, 0, nullptr, 48000.f);
	e->dispatcher(e, effSetBlockSize, 0, 256, nullptr, 0);
	e->dispatcher(e, effMainsChanged, 0, 1, nullptr, 0);
	sleepMs(300);
	render(0.2);
	dump("rack");
	set("ui_open", 2.f / lay::kCols);
	dump("picker");
	set("ui_open", 0.f);
	load("Dual VCO Dual ADSR");
	dump("tails");
	set("cables", 1.f);
	dump("cables");
	set("cables", 0.f);
	set("map", 1.f);
	dump("map");
	set("map", 0.f);
	set("pr_sel", 2.f / cm::PresetUi::kRows, 300);
	dump("settings");
	set("pr_save", 1.f, 30);
	set("pr_save", 0.f, 400);
	dump("keyboard");
	set(std::string("kb_k") + (cm::PresetUi::kCancel < 10 ? "0" : "") + std::to_string(cm::PresetUi::kCancel), 1.f, 30);
	set(std::string("kb_k") + std::to_string(cm::PresetUi::kCancel), 0.f, 400);
	load("Step Bass");
	dump("sequencer");
	load("Drip Cave");
	set("cables", 1.f);
	dump("experimental");
	set("cables", 0.f);
	// every module alone at the left of an empty case
	for (int s = 0; s < lay::kSlots; ++s) { char id[16]; snprintf(id, sizeof id, "s%02d_module", s); set(id, 0.f, 20); }
	sleepMs(800);
	set("scroll", 0.f, 200);
	FILE *list = fopen((outDir + "/modules.list").c_str(), "w");
	for (int t = 0; t < lay::kTypes; ++t) {
		set("v0_module", float(t + 1) / float(lay::kTypes + 1), 500);
		dump(std::string("mod_") + lay::kType[t].name);
		fprintf(list, "%s|%d\n", lay::kType[t].name, lay::kType[t].halves);
	}
	fclose(list);
	e->dispatcher(e, effMainsChanged, 0, 0, nullptr, 0);
	e->dispatcher(e, effClose, 0, 0, nullptr, 0);
	return 0;
}
