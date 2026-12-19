// ModularMPC in a fake host: modules of both packs in one rack, chosen through the paged picker, playing together; save and load.
#include <dirent.h>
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
#include "xpl_presets.h"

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
// an int or choice parameter with n values
static void set(const char *id, int v, int n) { e->setParameter(e, idx(id), float(v) / float(n - 1)); sleepMs(150); }
static int get(const char *id, int n) { return int(std::lround(e->getParameter(e, idx(id)) * float(n - 1))); }
static int place(const char *type)
{
	for (int p = 0; p < lay::kTypes; ++p)
		if (!std::strcmp(lay::kType[p].name, type)) return p + 1;
	return -1;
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
static double render(double secs, double *peak = nullptr)
{
	std::vector<float> l(256), r(256);
	float *outs[2] = {l.data(), r.data()};
	double sum = 0;
	long n = 0;
	for (int b = 0; b < int(secs * 48000 / 256); ++b) {
		e->processReplacing(e, nullptr, outs, 256);
		for (float v : l) {
			sum += double(v) * v;
			++n;
			if (peak) *peak = std::max(*peak, std::isfinite(v) ? std::fabs(double(v)) : 1e9);
		}
	}
	return std::sqrt(sum / double(n));
}
static std::string state()
{
	void *p = nullptr;
	const VstIntPtr n = e->dispatcher(e, effGetChunk, 0, 0, &p, 0);
	return std::string(static_cast<const char *>(p), size_t(n));
}
static void load(const std::string &s) { e->dispatcher(e, effSetChunk, 0, VstIntPtr(s.size()), const_cast<char *>(s.data()), 0); sleepMs(500); }
static void dump(const char *path)
{
	if (!path) return;
	sleepMs(900);
	FILE *f = std::fopen(path, "w");
	for (int i = 0; i < prm::kNum; ++i) std::fprintf(f, "%d %.6f\n", i, double(e->getParameter(e, i)));
	std::fprintf(f, "status ModularMPC\n");
	std::fclose(f);
}

int main(int argc, char **argv)
{
	usePlaces(std::getenv("MPC_PLUGIN_FOLDER"));
	void *h = dlopen(argv[1], RTLD_NOW);
	if (!h) { std::printf("dlopen: %s\n", dlerror()); return 1; }
	e = reinterpret_cast<AEffect *(*)(audioMasterCallback)>(dlsym(h, "VSTPluginMain"))(host);
	check("parameters", e->numParams, prm::kNum, prm::kNum);
	e->dispatcher(e, effOpen, 0, 0, nullptr, 0);
	e->dispatcher(e, effSetSampleRate, 0, 0, nullptr, 48000.f);
	e->dispatcher(e, effMainsChanged, 0, 1, nullptr, 0);
	sleepMs(300);
	const std::string dumps = argc > 3 ? argv[3] : "";
	const int slots = lay::kMissing + 1, picks = lay::kTypes + 2;
	midi(0x90, 57, 100);
	check("the first patch plays (BASICS modules)", render(0.5), 0.005, 0.8);
	midi(0x80, 57, 0);
	const std::string poly = state();
	// the paged picker: open on column 7, an empty or later module; then choose SYS-100M's 110 for the slot after the patch
	set("scroll", 5, lay::kSlots); // slot 6 on: empty case
	set("ui_open", 1, lay::kCols + 1);
	check("a plate opens the picker on its first page", get("pk_view", 64), 1, 1);
	if (!dumps.empty()) dump((dumps + "/picker.txt").c_str());
	set("pk_view", 3, 64);
	check("a filter or arrow turns the page", get("pk_view", 64), 3, 3);
	if (!dumps.empty()) dump((dumps + "/picker3.txt").c_str());
	set("pk_view", 0, 64);
	check("X closes it", get("ui_open", lay::kCols + 1), 0, 0);
	set("ui_open", 1, lay::kCols + 1);
	check("it opens where it was left", get("pk_view", 64), 3, 3);
	set("pk_pick", place("110") + 1, picks);
	check("a choice puts the module in the column's slot", get("s05_module", slots), place("110"), place("110"));
	check("and closes the picker", get("pk_view", 64) + get("ui_open", lay::kCols + 1) + get("pk_pick", picks), 0, 0);
	if (!dumps.empty()) dump((dumps + "/rack.txt").c_str());
	midi(0x90, 57, 100);
	check("the rack still plays with both packs in it (2x)", render(0.5), 0.005, 0.8);
	midi(0x80, 57, 0);
	const std::string mixed = state();
	check("saved: both families by id", mixed.find("m1=basics.vco:") != std::string::npos && mixed.find("m5=sysm100.110:") != std::string::npos, 1, 1);
	load(poly);
	check("the earlier patch: the slot is empty again", get("s05_module", slots), 0, 0);
	load(mixed);
	check("the mixed patch back", get("s05_module", slots), place("110"), place("110"));
	if (argc > 2) { // every factory preset of both packs
		std::vector<std::string> files;
		const std::string folder = argv[2];
		if (DIR *d = opendir(folder.c_str())) {
			while (dirent *de = readdir(d))
				if (std::strstr(de->d_name, ".xpl")) files.push_back(de->d_name);
			closedir(d);
		}
		std::string hostLog;     // presets that play from the host's transport are named in gen_presets' log: "<file>  (... needs the host transport)"
		if (argc > 4) hostLog = xplkit::readAll(argv[4]);
		auto needsHost = [&](const std::string &f) {
			const size_t at = hostLog.find(f + " ");
			return at != std::string::npos && hostLog.substr(at, hostLog.find('\n', at) - at).find("needs the host transport") != std::string::npos;
		};
		int quiet = 0, wild = 0, cables = 0;
		for (const std::string &file : files) {
			const std::vector<uint8_t> bank = xplkit::unbase64(xplkit::between(xplkit::readAll(folder + "/" + file), "<state64>", "</state64>"));
			const std::string s(bank.begin() + 160, bank.end());
			midi(0xB0, 123, 0);
			load(s);
			const std::string now = state();
			cables += now.substr(now.find("modmpc1;")) != s.substr(s.find("modmpc1;"));
			double peak = 0;
			midi(0x90, 48, 100);
			const double rms = render(2.5, &peak);
			midi(0x80, 48, 0);
			if (rms < 0.001 && file.find("Empty") == std::string::npos && !needsHost(file)) { std::printf("quiet: %s\n", file.c_str()); ++quiet; }
			if (peak > 1.0) { std::printf("loud: %s %g\n", file.c_str(), peak); ++wild; }
		}
		check("factory presets of every pack", double(files.size()), 47, 99);
		check("presets whose patch did not come back", cables, 0, 0);
		check("silent presets", quiet, 0, 0);
		check("presets over full scale", wild, 0, 0);
	}
	e->dispatcher(e, effMainsChanged, 0, 0, nullptr, 0);
	e->dispatcher(e, effClose, 0, 0, nullptr, 0);
	dlclose(h);
	std::printf("%s\n", fails ? "FAILED" : "PASSED");
	return fails ? 1 : 0;
}
