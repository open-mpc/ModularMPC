// Loads a patch (the plugin's extra-state text) into the real plugin, plays a note, and reports the output peak. Offline.
//   sound_check <plugin .so> <plugin folder> <extra-state file> [note] [knob settings file]
#include <dlfcn.h>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <thread>
#include <vector>

#include "mpc_vst2_abi.h"
#include "xpl_presets.h"
#include "params.h"

static VstIntPtr host(AEffect *, VstInt32 op, VstInt32, VstIntPtr, void *, float) { return op == audioMasterVersion ? 2400 : 0; }
static void sleepMs(int ms) { std::this_thread::sleep_for(std::chrono::milliseconds(ms)); }

// "s02_c03 0.8" a line: set that parameter (0..1) once the rack is built; the worker passes it on to the module
static void applyOverrides(AEffect *e, const char *path)
{
	const std::string all = xplkit::readAll(path);
	size_t at = 0;
	while (at < all.size()) {
		size_t end = all.find('\n', at);
		if (end == std::string::npos) end = all.size();
		char id[64] = {};
		float v = 0;
		if (std::sscanf(all.substr(at, end - at).c_str(), "%63s %f", id, &v) == 2)
			for (int i = 0; i < prm::kNum; ++i)
				if (std::string(prm::kDefs[i].id) == id) { e->setParameter(e, i, v); break; }
		at = end + 1;
	}
}
static uint32_t rd32(const uint8_t *p) { return uint32_t(p[0]) | uint32_t(p[1]) << 8 | uint32_t(p[2]) << 16 | uint32_t(p[3]) << 24; }
static AEffect *e;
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
	if (argc < 4) return 2;
	setenv("MPC_PLUGIN_FOLDER", argv[2], 1);
	void *h = dlopen(argv[1], RTLD_NOW);
	if (!h) return 1;
	e = reinterpret_cast<AEffect *(*)(audioMasterCallback)>(dlsym(h, "VSTPluginMain"))(host);
	e->dispatcher(e, effOpen, 0, 0, nullptr, 0);
	e->dispatcher(e, effSetSampleRate, 0, 0, nullptr, 48000.f);
	e->dispatcher(e, effMainsChanged, 0, 1, nullptr, 0);
	sleepMs(500);
	const std::string arg3 = argv[3];
	if (arg3.size() > 4 && arg3.compare(arg3.size() - 4, 4, ".xpl") == 0) {   // a saved preset: its whole state, as a load would give it
		const std::string text = xplkit::readAll(arg3);
		const std::vector<uint8_t> bank = xplkit::unbase64(xplkit::between(text, "<state64>", "</state64>"));
		std::vector<uint8_t> chunk(bank.begin() + 160, bank.end());
		e->dispatcher(e, effSetChunk, 0, VstIntPtr(chunk.size()), chunk.data(), 0);
		for (int i = 0; i < 40; ++i) { peak(0.05); sleepMs(50); }
		const int note = argc > 4 ? std::atoi(argv[4]) : 60;
		std::printf("(from the .xpl) silent before the note: peak %.4f\n", peak(0.2));
		midi(0x90, note, 110);
		double pk = 0;
		for (int i = 0; i < 6; ++i) pk = std::fmax(pk, peak(0.25));
		std::printf("note %d held 1.5 s: peak %.4f %s\n", note, pk, pk > 0.001 ? "(SOUND)" : "(SILENT)");
		return 0;
	}
	const std::string extra = xplkit::readAll(argv[3]);
	void *p = nullptr;
	const int n0 = int(e->dispatcher(e, effGetChunk, 0, 0, &p, 0));
	std::vector<uint8_t> c(static_cast<uint8_t *>(p), static_cast<uint8_t *>(p) + n0);
	size_t at = 12;
	for (uint32_t i = 0, n = rd32(&c[8]); i < n; ++i) at += 1 + c[at] + 8;
	c.resize(at);
	for (int i = 0; i < 4; ++i) c.push_back(uint8_t(uint32_t(extra.size()) >> (8 * i)));
	c.insert(c.end(), extra.begin(), extra.end());
	e->dispatcher(e, effSetChunk, 0, VstIntPtr(c.size()), c.data(), 0);
	for (int i = 0; i < 40; ++i) { peak(0.05); sleepMs(50); }
	if (argc > 5) { applyOverrides(e, argv[5]); for (int i = 0; i < 10; ++i) { peak(0.05); sleepMs(100); } }
	const int note = argc > 4 ? std::atoi(argv[4]) : 60;
	std::printf("silent before the note: peak %.4f\n", peak(0.2));
	midi(0x90, note, 110);
	double pk = 0;
	for (int i = 0; i < 6; ++i) pk = std::fmax(pk, peak(0.25));
	std::printf("note %d held 1.5 s: peak %.4f %s\n", note, pk, pk > 0.001 ? "(SOUND)" : "(SILENT)");
	midi(0x80, note, 0);
	e->dispatcher(e, effMainsChanged, 0, 0, nullptr, 0);
	e->dispatcher(e, effClose, 0, 0, nullptr, 0);
	return 0;
}
