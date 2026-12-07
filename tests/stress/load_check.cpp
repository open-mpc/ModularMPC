// The SETTINGS page's own path: select a preset in the list, press Load, hold a note, report the output peak. Offline.
//   load_check <plugin .so> <root> <plugin folder name> <preset row, from 1> [note]
//   <root>/VST2 Plugins/<folder>/ is the plugin folder; <root>/MPC Documents/Plugin Presets/Instruments/<folder>/ holds the presets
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
#include "params.h"

static VstIntPtr host(AEffect *, VstInt32 op, VstInt32, VstIntPtr, void *, float) { return op == audioMasterVersion ? 2400 : 0; }
static void sleepMs(int ms) { std::this_thread::sleep_for(std::chrono::milliseconds(ms)); }
static AEffect *e;
static int idx(const char *id) { for (int i = 0; i < prm::kNum; ++i) if (!std::strcmp(prm::kDefs[i].id, id)) return i; std::printf("no parameter %s\n", id); std::exit(1); }
static void setInt(const char *id, int v) { const int i = idx(id); e->setParameter(e, i, prm::kDefs[i].count > 1 ? float(v) / float(prm::kDefs[i].count - 1) : float(v)); }
static void press(const char *id) { setInt(id, 1); sleepMs(30); setInt(id, 0); }
static void midi(int status, int d1, int d2)
{
	VstMidiEvent m{};
	m.type = kVstMidiType; m.byteSize = sizeof m;
	m.midiData[0] = char(status); m.midiData[1] = char(d1); m.midiData[2] = char(d2);
	VstEvents ev{}; ev.numEvents = 1; ev.events[0] = reinterpret_cast<VstEvent *>(&m);
	e->dispatcher(e, effProcessEvents, 0, 0, &ev, 0);
}
static double peak(double secs)
{
	std::vector<float> l(256), r(256);
	float *outs[2] = {l.data(), r.data()};
	double pk = 0;
	for (int b = 0; b < int(secs * 48000 / 256); ++b) {
		e->processReplacing(e, nullptr, outs, 256);
		for (int i = 0; i < 256; ++i) pk = std::fmax(pk, std::fmax(std::fabs(l[size_t(i)]), std::fabs(r[size_t(i)])));
		sleepMs(2);
	}
	return pk;
}
int main(int argc, char **argv)
{
	if (argc < 5) return 2;
	const std::string folder = std::string(argv[2]) + "/VST2 Plugins/" + argv[3];
	setenv("MPC_PLUGIN_FOLDER", folder.c_str(), 1);
	void *h = dlopen(argv[1], RTLD_NOW);
	if (!h) { std::printf("dlopen: %s\n", dlerror()); return 1; }
	e = reinterpret_cast<AEffect *(*)(audioMasterCallback)>(dlsym(h, "VSTPluginMain"))(host);
	e->dispatcher(e, effOpen, 0, 0, nullptr, 0);
	e->dispatcher(e, effSetSampleRate, 0, 0, nullptr, 48000.f);
	e->dispatcher(e, effMainsChanged, 0, 1, nullptr, 0);
	for (int i = 0; i < 70; ++i) { peak(0.02); sleepMs(100); }   // (the list is read every few seconds)
	setInt("pr_sel", std::atoi(argv[4]));
	for (int i = 0; i < 5; ++i) { peak(0.02); sleepMs(100); }
	press("pr_load");
	for (int i = 0; i < 60; ++i) { peak(0.05); sleepMs(100); }
	const int note = argc > 5 ? std::atoi(argv[5]) : 60;
	std::printf("after Load, silent: peak %.4f\n", peak(0.2));
	midi(0x90, note, 110);
	double pk = 0;
	for (int i = 0; i < 6; ++i) pk = std::fmax(pk, peak(0.25));
	std::printf("note %d held 1.5 s: peak %.4f %s\n", note, pk, pk > 0.001 ? "(SOUND)" : "(SILENT)");
	e->dispatcher(e, effMainsChanged, 0, 0, nullptr, 0);
	e->dispatcher(e, effClose, 0, 0, nullptr, 0);
	return 0;
}
