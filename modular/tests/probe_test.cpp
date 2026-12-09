// The signal probe: pick a jack and the panel's two lines name it and read its voltage.
//   ./build/probe_test <plugin .so> <plugin folder>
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
static void check(const char *what, bool ok, const std::string &got = "") { std::printf("%s %-58s %s\n", ok ? "PASS" : "FAIL", what, got.c_str()); fails += !ok; }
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
static std::string text(const char *id) { char b[256] = {}; e->dispatcher(e, effGetParamDisplay, idx(id), 0, b, 0); return b; }
static float val(const char *id) { return e->getParameter(e, idx(id)); }
static int typeIndex(const char *n) { for (int t = 0; t < lay::kTypes; ++t) if (!std::strcmp(lay::kType[t].name, n)) return t; return -1; }
static void tapJack(int type, int col, int j) { touch(col * lay::kColW + lay::kType[type].jacks[j].x, lay::kType[type].jacks[j].y); lift(); }
static void midi(int status, int d1, int d2)
{
	VstMidiEvent m{};
	m.type = kVstMidiType; m.byteSize = sizeof m;
	m.midiData[0] = char(status); m.midiData[1] = char(d1); m.midiData[2] = char(d2);
	VstEvents ev{}; ev.numEvents = 1; ev.events[0] = reinterpret_cast<VstEvent *>(&m);
	e->dispatcher(e, effProcessEvents, 0, 0, &ev, 0);
}
static void render(double secs)
{
	std::vector<float> l(256), r(256);
	float *outs[2] = {l.data(), r.data()};
	for (int b = 0; b < int(secs * 48000 / 256); ++b) e->processReplacing(e, nullptr, outs, 256);
}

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
	sleepMs(400);
	const int keys = typeIndex("KEYS");
	e->setParameter(e, idx("s00_module"), float(keys + 1) / float(prm::kDefs[idx("s00_module")].count - 1));
	sleepMs(400);
	check("no probe at first", val("probe_open") == 0.f);
	midi(0x90, 72, 100);                 // KEYS: note 72 is one octave over its 0 V (C4)
	render(0.2);
	tapJack(keys, 0, 0);                 // KEYS CV
	for (int i = 0; i < 6; ++i) { render(0.1); sleepMs(120); }
	check("picking a jack opens the probe", val("probe_open") == 1.f);
	check("the module is named on its own", text("probe_t1") == "KEYS", text("probe_t1"));
	check("the patch point and its direction on theirs", text("probe_t2") == "CV  OUT", text("probe_t2"));
	check("the voltage reads 1 V", text("probe_t3") == "+1.00 V", text("probe_t3"));
	check("and the range it has covered", text("probe_t4").find(" to ") != std::string::npos, text("probe_t4"));
	tapJack(keys, 0, 0);                 // tap it again: dropped
	for (int i = 0; i < 4; ++i) { render(0.05); sleepMs(120); }
	check("dropping the jack closes it", val("probe_open") == 0.f);
	for (int i = 0; i < 6; ++i) { render(0.1); sleepMs(150); }
	check("the CPU readout shows a percentage", text("act_t_cpu").rfind("CPU ", 0) == 0 && text("act_t_cpu").find("%") != std::string::npos, text("act_t_cpu"));
	midi(0x80, 72, 0);
	e->dispatcher(e, effMainsChanged, 0, 0, nullptr, 0);
	e->dispatcher(e, effClose, 0, 0, nullptr, 0);
	dlclose(h);
	std::printf("%s\n", fails ? "FAILED" : "PASSED");
	return fails ? 1 : 0;
}
