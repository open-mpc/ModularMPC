// GALENA-900 in a fake host: the first patch plays MIDI, state round trip, every factory preset loads and sounds, unload.
//   (build.sh test)  ./build/plugin_test build/galena_asan.so [build/rack.txt]
#include <algorithm>
#include <dirent.h>
#include <dlfcn.h>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <string>
#include <thread>
#include <vector>

#include "mpc_vst2_abi.h"
#include "layout.h"
#include "params.h"
#include "xpl_presets.h"

static int fails = 0;
static AEffect *e;
static void check(const char *what, double got, double lo, double hi)
{
	const bool ok = got >= lo && got <= hi;
	std::printf("%s %-56s %9.4f (%g .. %g)\n", ok ? "PASS" : "FAIL", what, got, lo, hi);
	fails += !ok;
}
static void sleepMs(int ms) { std::this_thread::sleep_for(std::chrono::milliseconds(ms)); }
static VstIntPtr host(AEffect *, VstInt32 op, VstInt32, VstIntPtr, void *, float) { return op == audioMasterVersion ? 2400 : 0; }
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
static double render(double secs, double *peak = nullptr)
{
	std::vector<float> l(256), r(256);
	float *outs[2] = {l.data(), r.data()};
	double sum = 0;
	audio.clear();
	for (int b = 0; b < int(secs * 48000 / 256); ++b) {
		e->processReplacing(e, nullptr, outs, 256);
		for (int i = 0; i < 256; ++i) {
			sum += double(l[size_t(i)]) * l[size_t(i)];
			audio.push_back(l[size_t(i)]);
			if (peak) *peak = std::max(*peak, double(std::fabs(l[size_t(i)])));
			if (!std::isfinite(l[size_t(i)])) fails += 1000;
		}
	}
	return std::sqrt(sum / double(audio.size()));
}
static double tone(double hz)
{
	double re = 0, im = 0;
	for (size_t i = 0; i < audio.size(); ++i) {
		re += audio[i] * std::cos(6.283185307179586 * hz * double(i) / 48000);
		im += audio[i] * std::sin(6.283185307179586 * hz * double(i) / 48000);
	}
	return 2 * std::hypot(re, im) / double(audio.size());
}
static std::string chunkExtra()
{
	void *p = nullptr;
	const VstIntPtr n = e->dispatcher(e, effGetChunk, 0, 0, &p, 0);
	const std::string s(static_cast<const char *>(p), size_t(n));
	const size_t at = s.find("galena1;");
	return at == std::string::npos ? "?" : s.substr(at);
}

int main(int argc, char **argv)
{
	void *h = dlopen(argv[1], RTLD_NOW);
	if (!h) { std::printf("dlopen: %s\n", dlerror()); return 1; }
	e = reinterpret_cast<AEffect *(*)(audioMasterCallback)>(dlsym(h, "VSTPluginMain"))(host);
	check("parameters", e->numParams, prm::kNum, prm::kNum);
	e->dispatcher(e, effOpen, 0, 0, nullptr, 0);
	e->dispatcher(e, effSetSampleRate, 0, 0, nullptr, 48000.f);
	e->dispatcher(e, effSetBlockSize, 0, 256, nullptr, 0);
	e->dispatcher(e, effMainsChanged, 0, 1, nullptr, 0);
	sleepMs(400);
	if (argc > 2) { // every parameter, for core/tools/preview_skin.py
		sleepMs(800);
		FILE *f = std::fopen(argv[2], "w");
		for (int i = 0; i < prm::kNum; ++i) std::fprintf(f, "%d %.6f\n", i, double(e->getParameter(e, i)));
		std::fprintf(f, "status GALENA-900\n");
		std::fclose(f);
	}
	check("silent with no note", render(0.3), 0, 1e-3);
	midi(0x90, 57, 100); // A3, 220 Hz
	render(0.5);
	const double rms = render(0.6);
	check("first patch: a note sounds", rms, 0.01, 4.0);
	check("at A3 (a sawtooth, its fundamental)", tone(220), 0.01, 4.0);
	check("and the note's pitch is not a neighbour", tone(220) / std::max(1e-9, tone(233.08)), 3, 1e9);
	midi(0x80, 57, 0);
	render(2.5);
	check("released: silent", render(0.4), 0, 0.01);
	const std::string saved = chunkExtra();
	check("saved by id", saved.find("m1=galena.921:") != std::string::npos && saved.find("m2=galena.904a:") != std::string::npos, 1, 1);
	void *p = nullptr;
	const VstIntPtr n = e->dispatcher(e, effGetChunk, 0, 0, &p, 0);
	const std::string state(static_cast<const char *>(p), size_t(n));
	e->dispatcher(e, effSetChunk, 0, VstIntPtr(state.size()), const_cast<char *>(state.data()), 0);
	sleepMs(500);
	check("loaded again: the same patch", chunkExtra() == saved, 1, 1);
	midi(0x90, 57, 100);
	render(0.4);
	check("and it plays", render(0.4), 0.01, 4.0);
	midi(0x80, 57, 0);
	// the factory presets, loaded as MPC loads them
	const char *folder = std::getenv("MPC_PLUGIN_FOLDER");
	std::vector<std::string> files;
	if (folder)
		if (DIR *d = opendir((std::string(folder) + "/Presets").c_str())) {
			while (dirent *de = readdir(d))
				if (std::strstr(de->d_name, ".xpl") && std::strncmp(de->d_name, "100-", 4)) files.push_back(de->d_name);
			closedir(d);
		}
	std::sort(files.begin(), files.end());
	check("factory presets found", double(files.size()), 8, 99);
	for (const std::string &file : files) {
		const std::string txt = xplkit::readAll(std::string(folder) + "/Presets/" + file);
		const std::vector<uint8_t> bank = xplkit::unbase64(xplkit::between(txt, "<state64>", "</state64>"));
		std::vector<uint8_t> st(bank.begin() + 160, bank.end());
		midi(0xB0, 123, 0);
		e->dispatcher(e, effSetChunk, 0, VstIntPtr(st.size()), st.data(), 0);
		sleepMs(450);
		const std::string name = file.substr(0, file.size() - 4);
		const bool empty = name.find("Empty") != std::string::npos;
		double peak = 0;
		for (int k : {45, 57, 64}) midi(0x90, k, 100);
		render(0.4);
		const double r = render(1.5, &peak);
		if (empty) check((name + ": silent").c_str(), r, 0, 1e-4);
		else {
			check((name + ": sounds, rms").c_str(), r, 0.003, 6.0);
			check((name + ": peak (a full scale of 1)").c_str(), peak, 0.02, 1.0);
		}
		for (int k : {45, 57, 64}) midi(0x80, k, 0);
		render(3.0);
	}
	e->dispatcher(e, effMainsChanged, 0, 0, nullptr, 0);
	e->dispatcher(e, effClose, 0, 0, nullptr, 0);
	dlclose(h);
	std::printf("%s\n", fails ? "FAILED" : "PASSED");
	std::fflush(stdout);
	return fails ? 1 : 0;
}
