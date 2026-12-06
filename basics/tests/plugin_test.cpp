// BASICS in a fake host: six voices from one patch, a rack that runs at 1x, save and load, and unload without a crash.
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
static void check(const char *what, double got, double lo, double hi)
{
	const bool ok = got >= lo && got <= hi;
	std::printf("%s %-52s %9.4f (%g .. %g)\n", ok ? "PASS" : "FAIL", what, got, lo, hi);
	fails += !ok;
}
static void sleepMs(int ms) { std::this_thread::sleep_for(std::chrono::milliseconds(ms)); }
static VstIntPtr host(AEffect *, VstInt32 op, VstInt32, VstIntPtr, void *, float) { return op == audioMasterVersion ? 2400 : 0; }
static AEffect *e;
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
static std::vector<float> audio;
static double render(double secs)
{
	std::vector<float> l(256), r(256);
	float *outs[2] = {l.data(), r.data()};
	double sum = 0;
	audio.clear();
	for (int b = 0; b < int(secs * 48000 / 256); ++b) {
		e->processReplacing(e, nullptr, outs, 256);
		for (float v : l) { sum += double(v) * v; audio.push_back(v); }
	}
	return std::sqrt(sum / double(audio.size()));
}
static double tone(double hz) // how much of that frequency the last render holds
{
	double re = 0, im = 0;
	for (size_t i = 0; i < audio.size(); ++i) {
		re += audio[i] * std::cos(6.283185307179586 * hz * double(i) / 48000);
		im += audio[i] * std::sin(6.283185307179586 * hz * double(i) / 48000);
	}
	return 2 * std::hypot(re, im) / double(audio.size());
}

int main(int argc, char **argv)
{
	void *h = dlopen(argv[1], RTLD_NOW);
	if (!h) { std::printf("dlopen: %s\n", dlerror()); return 1; }
	e = reinterpret_cast<AEffect *(*)(audioMasterCallback)>(dlsym(h, "VSTPluginMain"))(host);
	check("parameters", e->numParams, prm::kNum, prm::kNum);
	e->dispatcher(e, effOpen, 0, 0, nullptr, 0);
	e->dispatcher(e, effSetSampleRate, 0, 0, nullptr, 48000.f);
	e->dispatcher(e, effMainsChanged, 0, 1, nullptr, 0);
	sleepMs(300);
	if (argc > 2) { // every parameter, for core/tools/preview_skin.py
		sleepMs(900);
		FILE *f = std::fopen(argv[2], "w");
		for (int i = 0; i < prm::kNum; ++i) std::fprintf(f, "%d %.6f\n", i, double(e->getParameter(e, i)));
		std::fprintf(f, "status BASICS\n");
		std::fclose(f);
		for (int i = 0; i < prm::kNum; ++i) // and the rack's other end
			if (!std::strcmp(prm::kDefs[i].id, "scroll")) e->setParameter(e, i, 3.f / (lay::kSlots - 1));
		sleepMs(900);
		f = std::fopen((std::string(argv[2]) + ".2").c_str(), "w");
		for (int i = 0; i < prm::kNum; ++i) std::fprintf(f, "%d %.6f\n", i, double(e->getParameter(e, i)));
		std::fprintf(f, "status BASICS\n");
		std::fclose(f);
		for (int i = 0; i < prm::kNum; ++i)
			if (!std::strcmp(prm::kDefs[i].id, "scroll")) e->setParameter(e, i, 0.f);
		sleepMs(500);
	}
	check("silent with no note", render(0.3), 0, 1e-3);
	midi(0x90, 57, 100); // A3, 220 Hz
	render(0.6);
	const double a1 = tone(220), e1 = tone(329.63);
	check("one note: A3", a1, 0.01, 1);
	check("and no E4", e1, 0, a1 / 5);
	midi(0x90, 64, 100); // + E4
	check("two notes, rms", render(0.6), 0.01, 0.8);
	check("A3 still sounds", tone(220), a1 / 3, 1);
	check("and E4 with it (polyphony through the cables)", tone(329.63), a1 / 5, 1);
	for (int n : {45, 52, 60, 69})
		midi(0x90, n, 100);
	check("six notes, rms", render(0.6), 0.02, 0.9);
	void *p = nullptr;
	const VstIntPtr n = e->dispatcher(e, effGetChunk, 0, 0, &p, 0);
	const std::string state(static_cast<const char *>(p), size_t(n));
	check("saved by id", state.find("m1=basics.vco:") != std::string::npos, 1, 1);
	for (int k : {45, 52, 57, 60, 64, 69})
		midi(0x80, k, 0);
	render(3.0);
	check("dies away", render(0.5), 0, 0.01);
	e->dispatcher(e, effSetChunk, 0, VstIntPtr(state.size()), const_cast<char *>(state.data()), 0);
	sleepMs(400);
	midi(0x90, 57, 100);
	render(0.2);
	check("plays after loading", render(0.4), 0.005, 0.8);
	midi(0x80, 57, 0);
	{ // CV OUT: nothing is sent until a port is chosen; then the chosen voltage, and 0 V when it is let go
		const char *sink = "build/cv.bytes";
		std::remove(sink);
		setenv("MMPC_CV_SINK", sink, 1);
		auto size = [&] { FILE *f = std::fopen(sink, "rb"); if (!f) return 0L; std::fseek(f, 0, SEEK_END); const long n = std::ftell(f); std::fclose(f); return n; };
		auto set = [&](const char *id, float v) {
			for (int i = 0; i < prm::kNum; ++i)
				if (!std::strcmp(prm::kDefs[i].id, id)) { e->setParameter(e, i, v); sleepMs(200); return; }
			check(id, 0, 1, 1);
		};
		int cv = -1;
		for (int t = 0; t < lay::kTypes; ++t)
			if (!std::strcmp(lay::kType[t].name, "CV OUT")) cv = t;
		set("s05_module", float(cv + 1) / float(lay::kMissing));
		render(0.1);
		check("a CV OUT with no port sends nothing", double(size()), 0, 0);
		set("s05_c05", 1.0f); // MODE 1: bipolar, so an empty input is 2.5 V
		render(0.1);
		set("s05_c01", 1.0f / 8); // PORT 1
		sleepMs(100);
		if (argc > 2) { // and its card, for the preview
			set("scroll", 3.f / (lay::kSlots - 1));
			sleepMs(900);
			FILE *f = std::fopen((std::string(argv[2]) + ".3").c_str(), "w");
			for (int i = 0; i < prm::kNum; ++i) std::fprintf(f, "%d %.6f\n", i, double(e->getParameter(e, i)));
			std::fprintf(f, "status BASICS\n");
			std::fclose(f);
		}
		check("a port chosen: one message", double(size()), 6, 6);
		set("s05_c01", 0.f);
		check("port off again: 0 V sent", double(size()), 12, 12);
		std::remove(sink);
	}
	e->dispatcher(e, effMainsChanged, 0, 0, nullptr, 0);
	e->dispatcher(e, effClose, 0, 0, nullptr, 0);
	dlclose(h);
	std::printf("%s\n", fails ? "FAILED" : "PASSED");
	std::fflush(stdout);
	return fails ? 1 : 0;
}
