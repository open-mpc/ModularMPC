// Writes a ModularMPC preset (.xpl) for a patch given as the plugin's own extra-state text: loads the real plugin, hands it the patch,
// lets it build the rack, and saves what it then holds (so every knob has its module's real default). Offline; no device.
//   make_preset <plugin .so> <plugin folder> <extra-state file> <preset name> <out dir> [library path written in the file] [knob settings file]
#include <dlfcn.h>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>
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

int main(int argc, char **argv)
{
	if (argc < 6) return 2;
	setenv("MPC_PLUGIN_FOLDER", argv[2], 1);
	void *h = dlopen(argv[1], RTLD_NOW);
	if (!h) { std::printf("dlopen: %s\n", dlerror()); return 1; }
	AEffect *e = reinterpret_cast<AEffect *(*)(audioMasterCallback)>(dlsym(h, "VSTPluginMain"))(host);
	e->dispatcher(e, effOpen, 0, 0, nullptr, 0);
	e->dispatcher(e, effSetSampleRate, 0, 0, nullptr, 48000.f);
	e->dispatcher(e, effMainsChanged, 0, 1, nullptr, 0);
	sleepMs(500);
	const std::string extra = xplkit::readAll(argv[3]);

	void *p = nullptr;
	const int n0 = int(e->dispatcher(e, effGetChunk, 0, 0, &p, 0));
	std::vector<uint8_t> c(static_cast<uint8_t *>(p), static_cast<uint8_t *>(p) + n0);
	size_t at = 12; // "MPCP", version, count
	for (uint32_t i = 0, n = rd32(&c[8]); i < n; ++i) at += 1 + c[at] + 8;
	c.resize(at);
	for (int i = 0; i < 4; ++i) c.push_back(uint8_t(uint32_t(extra.size()) >> (8 * i)));
	c.insert(c.end(), extra.begin(), extra.end());
	e->dispatcher(e, effSetChunk, 0, VstIntPtr(c.size()), c.data(), 0);

	std::vector<float> l(256), r(256);
	float *outs[2] = {l.data(), r.data()};
	if (argc > 7) { applyOverrides(e, argv[7]); sleepMs(1500); }
	double worst = 0, total = 0;
	for (int i = 0; i < 40; ++i) {   // the worker builds the rack meanwhile
		const auto t0 = std::chrono::steady_clock::now();
		e->processReplacing(e, nullptr, outs, 256);
		const double ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
		worst = ms > worst ? ms : worst; total += ms;
		sleepMs(100);
	}
	std::printf("audio: 256-sample blocks, mean %.2f ms, worst %.2f ms (a block lasts 5.33 ms at 48 kHz)\n", total / 40, worst);

	const int n1 = int(e->dispatcher(e, effGetChunk, 0, 0, &p, 0));
	const std::vector<uint8_t> saved(static_cast<uint8_t *>(p), static_cast<uint8_t *>(p) + n1);
	size_t k = 12;
	for (uint32_t i = 0, n = rd32(&saved[8]); i < n; ++i) k += 1 + saved[k] + 8;
	const std::string kept(reinterpret_cast<const char *>(&saved[k + 4]), rd32(&saved[k]));
	int mods = 0, cables = 0;
	for (size_t s = 0; s < kept.size();) {
		const size_t end = kept.find(';', s);
		if (end == std::string::npos) break;
		if (kept[s] == 'm' && kept.compare(s, 7, "modmpc1") != 0) ++mods;
		else if (kept[s] >= '0' && kept[s] <= '9') ++cables;
		s = end + 1;
	}
	std::printf("%s: asked %zu bytes of patch; the plugin kept %d modules and %d cables\n", argv[4], extra.size(), mods, cables);

	xplkit::Info in;
	in.name = "ModularMPC";
	in.vendor = "OpenMPC";
	in.uid = uint32_t(MPC_FOURCC('M', 'M', 'P', 'C'));
	in.version = 1;
	in.library = argc > 6 ? argv[6] : "";
	const std::string name = xplkit::safeName(argv[4]);
	xplkit::makeDirs(argv[5]);
	const std::string path = std::string(argv[5]) + "/" + name + ".xpl";
	const std::string text = xplkit::makeXpl(in, name, xplkit::makeBank(in, saved));
	FILE *f = std::fopen(path.c_str(), "w");
	if (!f) return 1;
	std::fwrite(text.data(), 1, text.size(), f);
	std::fclose(f);
	std::printf("wrote %s (%zu bytes)\n", path.c_str(), text.size());
	e->dispatcher(e, effMainsChanged, 0, 0, nullptr, 0);
	e->dispatcher(e, effClose, 0, 0, nullptr, 0);
	dlclose(h);
	return 0;
}
