// Offline host test of the plugin: load, play MIDI through the default patch, patch with touches, change a module, save and load.
//   g++ -std=c++17 -g -fsanitize=address,undefined -I ~/mpc-plugin-builder-sdk-next/framework -I src tests/plugin_test.cpp -o build/plugin_test -ldl
//   ./build/plugin_test build/centum_asan.so
#include <algorithm>
#include <dirent.h>
#include <dlfcn.h>
#include <unistd.h>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <string>
#include <thread>
#include <vector>
#include "mpc_vst2_abi.h"
#include "params.h"
#include "layout.h"
#include "preset_ui.h"
#include "xpl_presets.h"

static AEffect *e;
static int fails = 0;
static VstIntPtr host(AEffect *, VstInt32 op, VstInt32, VstIntPtr, void *, float) { return op == audioMasterVersion ? 2400 : 0; }
static void sleepMs(int ms) { std::this_thread::sleep_for(std::chrono::milliseconds(ms)); }
static int idx(const char *id) { for (int i = 0; i < prm::kNum; ++i) if (!strcmp(prm::kDefs[i].id, id)) return i; return -1; }
static void check(const char *what, double got, double lo, double hi)
{
	const bool ok = got >= lo && got <= hi;
	printf("%s %-50s %10.4f (%g .. %g)\n", ok ? "PASS" : "FAIL", what, got, lo, hi);
	if (!ok) ++fails;
}
static void midi(int status, int d1, int d2)
{
	struct { VstInt32 numEvents; VstIntPtr reserved; VstEvent *events[2]; } ev{};
	VstMidiEvent m{};
	m.type = kVstMidiType;
	m.byteSize = sizeof(VstMidiEvent);
	m.midiData[0] = char(status); m.midiData[1] = char(d1); m.midiData[2] = char(d2);
	ev.numEvents = 1;
	ev.events[0] = reinterpret_cast<VstEvent *>(&m);
	e->dispatcher(e, effProcessEvents, 0, 0, &ev, 0);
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
	std::string s((const char *)p, size_t(n));
	const size_t at = s.find("centum1;");
	return at == std::string::npos ? "?" : s.substr(at);
}
static float jx(int type, int k, int j) { return k * lay::kColW + lay::kType[type].jacks[j].x; }
static float jy(int type, int j) { return lay::kType[type].jacks[j].y; }
static float sx(int j) { return lay::kType[lay::kStrip].jacks[j].x; }
static float sy(int j) { return lay::kStripY + lay::kType[lay::kStrip].jacks[j].y; }
static int typeIndex(const char *n) { for (int t = 0; t < lay::kTypes; ++t) if (!strcmp(lay::kType[t].name, n)) return t; return -1; }
static void set(const char *id, float v, int ms = 80) { e->setParameter(e, idx(id), v); sleepMs(ms); }
static float val(const char *id) { return e->getParameter(e, idx(id)); }
static std::string text(const char *id, int op)
{
	char b[256] = {};
	e->dispatcher(e, op, idx(id), 0, b, 0);
	return b;
}
static void tapButton(const char *id) { set(id, 1.f, 20); set(id, 0.f, 260); }
static const char *dumpDir = nullptr;
static void dump(const char *name) // every parameter, for tools/preview_skin.py
{
	if (!dumpDir) return;
	sleepMs(900);
	FILE *f = fopen((std::string(dumpDir) + "/" + name + ".txt").c_str(), "w");
	for (int i = 0; i < prm::kNum; ++i) fprintf(f, "%d %.6f\n", i, double(e->getParameter(e, i)));
	fprintf(f, "status %s\n", text("status", effGetParamDisplay).c_str());
	for (int i = 0; i < prm::kNum; ++i) // the labels' texts
		if (i == prm::k_kb_name || i == prm::k_pr_info || (i >= prm::k_pr_row0 && i < prm::k_pr_row0 + cm::PresetUi::kRows))
			fprintf(f, "text %d %s\n", i, text(prm::kDefs[i].id, effGetParamDisplay).c_str());
	fclose(f);
}

static double renderPeak(double secs, double &peak)
{
	std::vector<float> l(256), r(256);
	float *outs[2] = {l.data(), r.data()};
	double sum = 0;
	long n = 0;
	for (int b = 0; b < int(secs * 48000 / 256); ++b) {
		e->processReplacing(e, nullptr, outs, 256);
		for (int i = 0; i < 256; ++i)
			for (double v : {double(l[size_t(i)]), double(r[size_t(i)])}) {
				if (!std::isfinite(v)) peak = 1e9;
				peak = std::max(peak, std::fabs(v));
				sum += v * v;
				++n;
			}
	}
	return std::sqrt(sum / double(n));
}
// every factory preset loads as MPC would load it (the file's state), keeps its cables and makes a sensible sound
static void factoryPresets(const std::string &folder)
{
	std::vector<std::string> files;
	if (DIR *d = opendir((folder + "/Presets").c_str())) {
		while (dirent *de = readdir(d))
			if (strstr(de->d_name, ".xpl") && strncmp(de->d_name, "100-", 4)) files.push_back(de->d_name);
		closedir(d);
	}
	std::sort(files.begin(), files.end());
	check("factory presets found", double(files.size()), 30, 99);
	for (const std::string &file : files) {
		const std::string text_ = xplkit::readAll(folder + "/Presets/" + file);
		const std::vector<uint8_t> bank = xplkit::unbase64(xplkit::between(text_, "<state64>", "</state64>"));
		std::vector<uint8_t> state(bank.begin() + 160, bank.end());
		const std::string all(state.begin(), state.end()), extra = all.substr(all.find("centum1;"));
		midi(0xB0, 123, 0);
		e->dispatcher(e, effSetChunk, 0, VstIntPtr(state.size()), state.data(), 0);
		sleepMs(500);
		const std::string name = file.substr(0, file.size() - 4);
		check((name + ": its cables are in").c_str(), chunk() == extra, 1, 1);
		const bool free = name.find("Sequence") != std::string::npos || name.find("Experimental") != std::string::npos, empty = name.find("Empty") != std::string::npos;
		double peak = 0;
		if (!free && !empty)
			for (int k : {48, 55, 60, 64})
				if (k == 48 || name.find("Pad") != std::string::npos) midi(0x90, k, 100);
		renderPeak(0.2, peak);
		const double rms = renderPeak(free ? 6.0 : 2.5, peak);
		if (empty) check((name + ": silent").c_str(), rms, 0, 1e-4);
		else {
			check((name + ": sounds, rms").c_str(), rms, 0.001, 0.45); // (the plucks are mostly silence)
			check((name + ": peak").c_str(), peak, 0.04, 1.0);
		}
		for (int k : {48, 55, 60, 64}) midi(0x80, k, 0);
		if (!free && !empty) {
			render(4.0);
			check((name + ": dies away after the key").c_str(), render(0.5), 0, 0.02);
		}
	}
}
// a saved state with its extra part replaced
static std::string withExtra(const std::string &state, const std::string &extra)
{
	const size_t at = state.find("centum1;");
	std::string s = state.substr(0, at - 4);
	for (int b = 0; b < 4; ++b) s += char(uint32_t(extra.size()) >> (8 * b) & 0xff); // the extra's length, as the SDK writes it
	return s + extra;
}
static void load(const std::string &state)
{
	e->dispatcher(e, effSetChunk, 0, VstIntPtr(state.size()), const_cast<char *>(state.data()), 0);
	sleepMs(400);
}
// saves hold module ids: one that is not installed is kept, with its settings and cables; saves from before ids still load
static void identities()
{
	void *p = nullptr;
	const VstIntPtr n = e->dispatcher(e, effGetChunk, 0, 0, &p, 0);
	const std::string good(static_cast<const char *>(p), size_t(n)), extra = chunk();
	const float place = val("s01_module"), cutoff = val("s01_c07");
	check("saved by id", extra.find("i1;") != std::string::npos && extra.find("m1=sysm100.110:6;") != std::string::npos, 1, 1);
	std::string gone = extra;
	gone.replace(gone.find("m1=sysm100.110"), 14, "m1=other00.110");
	load(withExtra(good, gone));
	check("an unknown module: its slot is Missing", val("s01_module") * lay::kMissing, lay::kMissing - 0.01, lay::kMissing + 0.01);
	check("and every column of it on screen", val("v0_module") * lay::kCovered + val("v5_module") * lay::kCovered, 2 * lay::kMissing - 0.02, 2 * lay::kMissing + 0.02);
	check("saved again as it came: id, width and cables", chunk() == gone, 1, 1);
	check("its settings kept", val("s01_c07"), cutoff - 1e-4, cutoff + 1e-4);
	dump("missing");
	load(good);
	check("installed again: the module is back", val("s01_module"), place - 1e-4, place + 1e-4);
	check("with its cables", chunk() == extra, 1, 1);
	std::string old = extra; // as saved before ids: no i1, no m records
	old.erase(old.find("i1;"), 3);
	for (size_t at; (at = old.find(";m")) != std::string::npos;) old.erase(at + 1, old.find(';', at + 1) - at);
	for (size_t at = old.find("m"); at != std::string::npos && old[at + 1] >= '0' && old[at + 1] <= '9'; at = old.find("m", at)) old.erase(at, old.find(';', at) - at + 1);
	load(withExtra(good, old));
	check("a save from before ids: the same modules", val("s01_module"), place - 1e-4, place + 1e-4);
	check("and the same cables, now saved by id", chunk() == extra, 1, 1);
	load(good);
}
static void tapKey(int k) { char id[16]; snprintf(id, sizeof id, "kb_k%02d", k); set(id, 1.f, 10); set(id, 0.f, 160); }
static void userPresets(const std::string &folder)
{
	const std::string dir = xplkit::userDir(folder), mine = dir + "/Ab.xpl", copy = folder + "/Presets/100-User-Ab.xpl";
	auto have = [](const std::string &p) { return access(p.c_str(), F_OK) == 0; };
	set("s01_c07", 0.25f, 150);
	const std::string cablesThen = chunk();
	tapButton("pr_save");
	check("SAVE opens the keyboard", val("kb_open"), 1, 1);
	tapKey(int(std::string(cm::PresetUi::kChars).find('A')));
	tapKey(int(std::string(cm::PresetUi::kChars).find('B')));
	tapKey(cm::PresetUi::kSpace);
	tapKey(cm::PresetUi::kDelete);
	check("typed name", text("kb_name", effGetParamDisplay) == "Ab_", 1, 1);
	dump("keyboard");
	tapKey(cm::PresetUi::kSave);
	check("saved: the file", have(mine), 1, 1);
	check("and its copy for the MPC's picker", have(copy), 1, 1);
	check("keyboard closed", val("kb_open"), 0, 0);
	check("listed in the first row", text("pr_row0", effGetParamDisplay) == "Ab", 1, 1);
	set("s01_c07", 0.9f, 150);
	e->setParameter(e, prm::k_clear, 1.f); sleepMs(120); e->setParameter(e, prm::k_clear, 0.f); sleepMs(120);
	check("changed: cables gone", chunk() != cablesThen, 1, 1);
	set("pr_sel", 1.f / cm::PresetUi::kRows, 120);
	dump("settings");
	tapButton("pr_load");
	sleepMs(600);
	check("LOAD: the cutoff back", val("s01_c07"), 0.249, 0.251);
	check("LOAD: the cables back", chunk() == cablesThen, 1, 1);
	set("pr_sel", 0.f, 60);
	set("pr_sel", 1.f / cm::PresetUi::kRows, 120);
	tapButton("pr_del");
	check("one tap of DELETE keeps it", have(mine), 1, 1);
	tapButton("pr_del");
	check("the second removes it", !have(mine) && !have(copy), 1, 1);
}

int main(int argc, char **argv)
{
	void *h = dlopen(argv[1], RTLD_NOW);
	if (!h) { printf("dlopen: %s\n", dlerror()); return 1; }
	if (argc > 2) dumpDir = argv[2];
	auto entry = (AEffect * (*)(audioMasterCallback)) dlsym(h, "VSTPluginMain");
	e = entry(host);
	check("parameters", e->numParams, prm::kNum, prm::kNum);
	e->dispatcher(e, effOpen, 0, 0, nullptr, 0);
	e->dispatcher(e, effSetSampleRate, 0, 0, nullptr, 48000.f);
	e->dispatcher(e, effSetBlockSize, 0, 256, nullptr, 0);
	e->dispatcher(e, effMainsChanged, 0, 1, nullptr, 0);
	sleepMs(200);
	const int t110 = typeIndex("110"), t140 = typeIndex("140S"), t121 = typeIndex("121"), tMidi = typeIndex("MIDI-CV");
	const float vmenu = float(lay::kCovered);     // view menu: Empty, the types, Missing, Covered
	auto view = [&](const char *id) { return double(val(id) * vmenu); };
	check("column 0: MIDI-CV (half a unit)", view("v0_module"), tMidi + 1 - 0.01, tMidi + 1 + 0.01);
	check("column 1: the 110", view("v1_module"), t110 + 1 - 0.01, t110 + 1 + 0.01);
	check("columns 2-6: covered by it", view("v6_module"), lay::kCovered - 0.01, lay::kCovered + 0.01);
	check("column 7: the 140, cut off at the right edge", view("v7_module"), t140 + 1 - 0.01, t140 + 1 + 0.01);
	check("default Q-Links: the filter, CUTOFF and RES first", text("q01", effGetParamName) == "CUTOFF" && text("q02", effGetParamName) == "RES", 1, 1);
	check("their badges and corners shown", val("bv00") + val("cnv"), 2, 2);
	check("Q-Link numbers are on to begin with", val("qnums"), 1, 1);
	set("qnums", 0.f, 150);
	check("turned off: no badges, the corners stay", val("bv00") + 2 * val("cnv"), 2, 2);
	set("qnums", 1.f, 150);
	check("and back on", val("bv00") + val("cnv"), 2, 2);
	check("silent with no note", render(0.3), 0, 1e-4);
	midi(0x90, 57, 100);
	check("default patch plays a note, rms", render(0.5), 0.01, 0.5);
	midi(0x80, 57, 0);
	render(1.5);
	check("released", render(0.3), 0, 2e-3);
	{
		int on = 0;
		for (int i = 0; i < 30; ++i) {
			render(0.07);
			sleepMs(100);
			on += val("v7_l1") > 0.5f;
		}
		check("the 140's LFO lamp blinks (samples lit, of 30)", on, 1, 29);
	}
	dump("default");
	const std::string c0 = chunk();
	printf("     state: %s\n", c0.c_str());
	// drag the 110's VCA OUT LOW (jack 6) to the bottom row's L (strip jack 0)
	const float ax = jx(t110, 1, 6), ay = jy(t110, 6), bx = sx(0), by = sy(0);
	touch(ax, ay);
	for (int i = 1; i <= 12; ++i) touch(ax + (bx - ax) * i / 12, ay + (by - ay) * i / 12);
	lift();
	sleepMs(30);
	const std::string c1 = chunk();
	printf("     after the drag: %s\n", c1.c_str());
	check("drag to the bottom row made a cable", c1.size() > c0.size(), 1, 1);
	// tap-tap: VCO OUT (1) to VCF SIG IN 2 (3)
	touch(jx(t110, 1, 1), jy(t110, 1)); lift();
	touch(jx(t110, 1, 3), jy(t110, 3)); lift();
	sleepMs(30);
	check("tap-tap made a cable", chunk().size() > c1.size(), 1, 1);
	const std::string c2 = chunk();
	touch(jx(t110, 1, 7), jy(t110, 7)); lift();
	touch(jx(t110, 1, 1), jy(t110, 1)); lift();
	sleepMs(30);
	check("output to output refused", chunk() == c2, 1, 1);
	check("the drag's cable is number 3: both ends carry it", val("tv02a") + val("tv02b"), 2, 2);
	check("the tap-tap cable is number 4", val("tv03a") + val("tv03b"), 2, 2);
	check("and there is no 5", val("tv04a") + val("tv04b"), 0, 0);
	{
		// the pad keeps the 20 x 16 px tag inside the page: its centre is 10 + x * (W - 20), 8 + y * (H - 16) (from the top)
		const float tx = 10.f + val("tg02ax") * (lay::kPageW - 20.f), ty = 8.f + (1.f - val("tg02ay")) * (lay::kPageH - 16.f);
		check("its tag sits on a plug's centre", std::fmin(std::hypot(tx - ax, ty - ay), std::hypot(tx - bx, ty - by)), 0, 1.5);
	}
	set("cables", 1.f, 700);
	check("cables on: the controls are locked", val("locked"), 1, 1);
	dump("full");
	set("cables", 1.f, 100);
	dump("cables");
	set("cables", 0.f, 100);
	set("ui_open", 2.f / lay::kCols, 100);
	dump("picker");
	set("ui_open", 0.f, 100);
	set("cables", 0.f);
	{ // a jack tapped: the free jacks it can go to show a dashed ring, the others none
		touch(jx(t110, 1, 7), jy(t110, 7)); lift(); sleepMs(80);
		int can = 0;
		for (int k = 0; k < lay::kCols; ++k)
			for (int j = 0; j < lay::kJacks; ++j) {
				char id[16];
				std::snprintf(id, sizeof id, "v%d_j%02d", k, j + 1);
				can += int(std::lround(val(id) * float(lay::kFrames - 1))) >= lay::kFrCan;
			}
		check("a jack picked: rings on the jacks it can go to", can, 1, 40);
		set("cables", 1.f, 100);
		dump("patching");
		set("cables", 0.f, 100);
		touch(jx(t110, 1, 7), jy(t110, 7)); lift(); sleepMs(80); // tapped again: dropped
	}
	set("map", 1.f, 200);
	check("map (a save from before Patch Mode) turns into Patch Mode", val("cables") * 10 + val("map"), 10, 10);
	check("map on: locked too", val("locked"), 1, 1);
	touch(640, 300); lift(); sleepMs(120);
	check("a tap on bare panel leaves the cable view", val("map") + val("cables") + val("locked"), 0, 0);
	set("cables", 1.f, 200);
	touch(640, 300); lift(); sleepMs(120);
	check("also from CABLES", val("cables") + val("locked"), 0, 0);
	{ // a swipe along bare panel turns the rack
		const float before = val("scroll") * (lay::kSlots - 1);
		touch(900, 300);
		for (int i = 1; i <= 16; ++i) touch(900 - 25 * i, 300);
		lift(); sleepMs(120);
		const float after = val("scroll") * (lay::kSlots - 1);
		check("swiped left: the rack moved along", after - before, 2, 4);
		touch(300, 330);
		for (int i = 1; i <= 16; ++i) touch(300 + 25 * i, 330 + i);
		lift(); sleepMs(120);
		check("swiped right: and back", val("scroll") * (lay::kSlots - 1), before - 0.01, before + 0.01);
		touch(640, 300); lift(); sleepMs(60);
		check("a short touch on bare panel does nothing to it", val("scroll") * (lay::kSlots - 1), before - 0.01, before + 0.01);
	}
	// Q-Links: turn the third (the cutoff), then take the VCA section
	check("Q-Link 1 is the cutoff", text("q01", effGetParamName) == "CUTOFF", 1, 1);
	set("q01", 0.2f);
	check("it moves the slot's control (110 CUTOFF)", val("s01_c07"), 0.199, 0.201);
	check("and the knob on screen", val("v1_c07"), 0.199, 0.201);
	check("shown as 0-10", text("q01", effGetParamDisplay) == "2.0", 1, 1);
	set("v1_c07", 0.6f);
	check("moving the control on screen moves the Q-Link", val("q01"), 0.599, 0.601);
	const float nreq = float(lay::kCols * lay::kBanks);
	set("focus_req", float(1 * lay::kBanks + 0 + 1) / nreq, 150); // column 1, first section: VCO
	check("tap the VCO heading: Q-Links to the VCO", text("q01", effGetParamName) == "PITCH", 1, 1);
	std::string names;
	for (int i = 1; i <= 6; ++i) { char id[8]; snprintf(id, sizeof id, "q%02d", i); names += text(id, effGetParamName) + "=" + text(id, effGetParamDisplay) + "  "; }
	printf("     VCO Q-Links: %s\n", names.c_str());
	check("an unused Q-Link says so", text("q16", effGetParamDisplay) == "-", 1, 1);
	dump("vco");
	// the arrows: one module at a time
	tapButton("next");
	check("> : the 110 at the left edge", view("v0_module"), t110 + 1 - 0.01, t110 + 1 + 0.01);
	check("the 140 now starts at column 6", view("v6_module"), t140 + 1 - 0.01, t140 + 1 + 0.01);
	check("scroll parameter follows", val("scroll") * (lay::kSlots - 1), 0.99, 1.01);
	dump("scrolled");
	tapButton("prev");
	check("< : back to MIDI-CV", view("v0_module"), tMidi + 1 - 0.01, tMidi + 1 + 0.01);
	// jump along the rack bar to an empty slot and add a 121 (3 units) there
	set("scroll", 10.f / (lay::kSlots - 1));
	check("jump to slot 11: empty case", view("v0_module"), 0, 0.01);
	set("ui_open", 1.f / lay::kCols);
	set("v0_module", float(t121 + 1) / vmenu, 150);
	check("picking a module closes the picker", val("ui_open"), 0, 0.001);
	check("slot 11 now a 121", val("s10_module") * lay::kMissing, t121 + 1 - 0.01, t121 + 1 + 0.01);
	check("its A SIG 1 default (0.85) in the slot parameter", val("s10_c01"), 0.84, 0.86);
	check("column 5 covered", view("v5_module"), lay::kCovered - 0.01, lay::kCovered + 0.01);
	check("the new module takes the Q-Links", text("q01", effGetParamName).rfind("A ", 0) == 0, 1, 1);
	set("ui_open", 2.f / lay::kCols);
	check("covered plate opens the 121's picker", val("ui_open") * lay::kCols, 0.99, 1.01);
	set("ui_open", 0.f);
	set("v6_module", float(t140 + 1) / vmenu, 150);
	check("a module past it, cut off by the edge", val("s11_module") * lay::kMissing, t140 + 1 - 0.01, t140 + 1 + 0.01);
	dump("added");
	set("scroll", 0.f, 150);
	// the output fader in the bottom row
	midi(0x90, 60, 100);
	const double loud = render(0.4);
	set("out_level", 0.f);
	render(0.2);
	check("output fader down: silent", render(0.2), 0, 1e-4);
	set("out_level", 0.9f);
	render(0.2);
	check("and up again", render(0.2), loud * 0.3, loud * 3);
	midi(0x80, 60, 0);
	// state round trip into a second instance, with the Q-Links on a section a new instance does not start on
	set("scroll", 1.f / (lay::kSlots - 1), 150);
	set("focus_req", float(0 * lay::kBanks + 2 + 1) / float(lay::kCols * lay::kBanks), 150); // column 0, the 110's VCA
	set("s01_c07", 0.33f);
	const float cutoff = val("s01_c07"), pw = val("s01_c01"), gain = val("q01");
	const std::string qn = text("q01", effGetParamName);
	void *p = nullptr;
	VstIntPtr n = e->dispatcher(e, effGetChunk, 0, 0, &p, 0);
	std::vector<char> saved((char *)p, (char *)p + n);
	const std::string before = chunk();
	AEffect *e2 = entry(host);
	e2->dispatcher(e2, effOpen, 0, 0, nullptr, 0);
	e2->dispatcher(e2, effSetSampleRate, 0, 0, nullptr, 48000.f);
	e2->dispatcher(e2, effMainsChanged, 0, 1, nullptr, 0);
	e2->dispatcher(e2, effSetChunk, 0, VstIntPtr(saved.size()), saved.data(), 0);
	sleepMs(300);
	std::swap(e, e2);
	check("second instance: same cables", chunk() == before, 1, 1);
	check("second instance: slot 11 a 121", val("s10_module") * lay::kMissing, t121 + 1 - 0.01, t121 + 1 + 0.01);
	check("second instance: same place in the rack", view("v0_module"), t110 + 1 - 0.01, t110 + 1 + 0.01);
	midi(0x90, 60, 100);
	check("second instance: controls as saved", std::fabs(val("s01_c07") - cutoff) + std::fabs(val("s01_c01") - pw), 0, 1e-4);
	check("second instance: Q-Links on the same section", text("q01", effGetParamName) == qn && std::fabs(val("q01") - gain) < 1e-4, 1, 1);
	check("second instance plays", render(0.5), 0.005, 0.8);
	midi(0x80, 60, 0);
	{ // the 140's MANUAL GATE held by a touch (the strip gives a small value while the finger is down), no keys
		const int t = typeIndex("140S");
		int c = -1;
		for (int i = 0; i < lay::kType[t].numControls; ++i)
			if (std::string(lay::kType[t].controls[i].name) == "ENV-1 MANUAL") c = i;
		char id[16];
		snprintf(id, sizeof id, "s02_c%02d", c + 1);
		render(2.0);
		set(id, 0.24f, 120);
		check("MANUAL GATE held: sound without a key", render(0.3), 0.003, 0.8);
		set(id, 0.f, 120);
		render(3.0);
		check("and silent again after letting go", render(0.3), 0, 2e-3);
	}
	identities();
	if (const char *folder = getenv("MPC_PLUGIN_FOLDER")) {
		userPresets(folder);
		factoryPresets(folder);
	}
	e->dispatcher(e, effMainsChanged, 0, 0, nullptr, 0);
	e->dispatcher(e, effClose, 0, 0, nullptr, 0);
	e2->dispatcher(e2, effMainsChanged, 0, 0, nullptr, 0);
	e2->dispatcher(e2, effClose, 0, 0, nullptr, 0);
	printf("%s\n", fails ? "FAILED" : "PASSED");
	return fails ? 1 : 0;
}
