// Offline host test of the plugin: load, play MIDI through the default patch, patch with touches, change a module, save and load.
//   g++ -std=c++17 -g -fsanitize=address,undefined -I ~/mpc-plugin-builder-sdk-next/framework -I src tests/plugin_test.cpp -o build/plugin_test -ldl
//   ./build/plugin_test build/centum_asan.so
#include <dlfcn.h>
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
static float jx(int type, int k, int j) { return k * lay::kModW + lay::kType[type].jacks[j].x; }
static float jy(int type, int j) { return lay::kRackY + lay::kType[type].jacks[j].y; }
static int typeIndex(const char *n) { for (int t = 0; t < lay::kTypes; ++t) if (!strcmp(lay::kType[t].name, n)) return t; return -1; }

int main(int argc, char **argv)
{
	void *h = dlopen(argv[1], RTLD_NOW);
	if (!h) { printf("dlopen: %s\n", dlerror()); return 1; }
	auto entry = (AEffect * (*)(audioMasterCallback)) dlsym(h, "VSTPluginMain");
	e = entry(host);
	check("parameters", e->numParams, prm::kNum, prm::kNum);
	e->dispatcher(e, effOpen, 0, 0, nullptr, 0);
	e->dispatcher(e, effSetSampleRate, 0, 0, nullptr, 48000.f);
	e->dispatcher(e, effSetBlockSize, 0, 256, nullptr, 0);
	e->dispatcher(e, effMainsChanged, 0, 1, nullptr, 0);
	sleepMs(100);
	const int t110 = typeIndex("110"), t140 = typeIndex("140"), tOut = typeIndex("OUTPUT"), tMidi = typeIndex("MIDI-CV");
	const float vmenu = float(lay::kTypes + 1);   // view menu: Empty, the types, Covered
	check("page 1, position 0: the 110", e->getParameter(e, idx("v0_module")) * vmenu, t110 + 1 - 0.01, t110 + 1 + 0.01);
	check("positions 1 and 2: covered by it", e->getParameter(e, idx("v1_module")) * vmenu, lay::kCovered - 0.01, lay::kCovered + 0.01);
	check("position 3: OUTPUT", e->getParameter(e, idx("v3_module")) * vmenu, tOut + 1 - 0.01, tOut + 1 + 0.01);
	check("silent with no note", render(0.3), 0, 1e-4);
	midi(0x90, 57, 100);
	const double on = render(0.5);
	check("default patch plays a note, rms", on, 0.01, 0.5);
	midi(0x80, 57, 0);
	render(1.5);
	check("released", render(0.3), 0, 2e-3);
	const std::string c0 = chunk();
	printf("     state: %s\n", c0.c_str());
	// drag the 110's VCA OUT LOW (jack 6) to OUTPUT's L (jack 0, position 3)
	const float ax = jx(t110, 0, 6), ay = jy(t110, 6), bx = jx(tOut, 3, 0), by = jy(tOut, 0);
	touch(ax, ay);
	for (int i = 1; i <= 12; ++i) touch(ax + (bx - ax) * i / 12, ay + (by - ay) * i / 12);
	lift();
	sleepMs(30);
	const std::string c1 = chunk();
	printf("     after the drag: %s\n", c1.c_str());
	check("drag made a cable", c1.size() > c0.size(), 1, 1);
	// tap-tap: VCO OUT (1) to VCF SIG IN 2 (3)
	touch(jx(t110, 0, 1), jy(t110, 1)); lift();
	touch(jx(t110, 0, 3), jy(t110, 3)); lift();
	sleepMs(30);
	check("tap-tap made a cable", chunk().size() > c1.size(), 1, 1);
	// output to output is refused: VCA OUT HIGH (7) to VCO OUT (1)
	const std::string c2 = chunk();
	touch(jx(t110, 0, 7), jy(t110, 7)); lift();
	touch(jx(t110, 0, 1), jy(t110, 1)); lift();
	sleepMs(30);
	check("output to output refused", chunk() == c2, 1, 1);
	// page 2 holds MIDI-CV at position 0
	e->setParameter(e, prm::k_case_view, 1.f / 5.f);
	sleepMs(60);
	check("page 2, position 0: MIDI-CV", e->getParameter(e, idx("v0_module")) * vmenu, tMidi + 1 - 0.01, tMidi + 1 + 0.01);
	// page 3: put a 121 (3 units) at position 0 from the picker
	e->setParameter(e, prm::k_case_view, 2.f / 5.f);
	sleepMs(60);
	const int t121 = typeIndex("121"), t131 = typeIndex("131");
	e->setParameter(e, idx("ui_open"), 1.f / 4.f);
	sleepMs(30);
	e->setParameter(e, idx("v0_module"), float(t121 + 1) / vmenu);
	sleepMs(60);
	check("picking a module closes the picker", e->getParameter(e, idx("ui_open")), 0, 0.001);
	check("slot 8 now a 121", e->getParameter(e, idx("s08_module")) * 15, t121 + 1 - 0.01, t121 + 1 + 0.01);
	check("its A SIG 1 default (0.85) in the slot parameter", e->getParameter(e, idx("s08_c01")), 0.84, 0.86);
	check("position 2 now covered", e->getParameter(e, idx("v2_module")) * vmenu, lay::kCovered - 0.01, lay::kCovered + 0.01);
	// a 131 (2 units) does not fit at position 3: refused, the view shows Empty again
	e->setParameter(e, idx("v3_module"), float(t131 + 1) / vmenu);
	sleepMs(60);
	check("a card that does not fit is refused", e->getParameter(e, idx("s11_module")), 0, 0.001);
	check("and the view shows the slot as it is", e->getParameter(e, idx("v3_module")), 0, 0.001);
	// a covered position's plate opens the owner's picker
	e->setParameter(e, idx("ui_open"), 2.f / 4.f);
	sleepMs(40);
	check("covered plate opens the 121's picker", e->getParameter(e, idx("ui_open")) * 4, 0.99, 1.01);
	e->setParameter(e, idx("ui_open"), 0.f);
	// moving a view control moves the slot parameter (the 110's CUTOFF: page 1, slot 0, control 6)
	e->setParameter(e, prm::k_case_view, 0.f);
	sleepMs(60);
	e->setParameter(e, idx("v0_c07"), 0.1f);
	sleepMs(30);
	check("view control reaches the slot", e->getParameter(e, idx("s00_c07")), 0.099, 0.101);
	// state round trip into a second instance
	void *p = nullptr;
	VstIntPtr n = e->dispatcher(e, effGetChunk, 0, 0, &p, 0);
	std::vector<char> saved((char *)p, (char *)p + n);
	const std::string before = chunk();
	AEffect *e2 = entry(host);
	e2->dispatcher(e2, effOpen, 0, 0, nullptr, 0);
	e2->dispatcher(e2, effSetSampleRate, 0, 0, nullptr, 48000.f);
	e2->dispatcher(e2, effMainsChanged, 0, 1, nullptr, 0);
	e2->dispatcher(e2, effSetChunk, 0, VstIntPtr(saved.size()), saved.data(), 0);
	sleepMs(200);
	std::swap(e, e2);
	check("second instance: same cables", chunk() == before, 1, 1);
	check("second instance: slot 8 a 121", e->getParameter(e, idx("s08_module")) * 15, t121 + 1 - 0.01, t121 + 1 + 0.01);
	midi(0x90, 60, 100);
	check("second instance plays", render(0.5), 0.005, 0.8);
	e->dispatcher(e, effMainsChanged, 0, 0, nullptr, 0);
	e->dispatcher(e, effClose, 0, 0, nullptr, 0);
	e2->dispatcher(e2, effMainsChanged, 0, 0, nullptr, 0);
	e2->dispatcher(e2, effClose, 0, 0, nullptr, 0);
	printf("%s\n", fails ? "FAILED" : "PASSED");
	return fails ? 1 : 0;
}
