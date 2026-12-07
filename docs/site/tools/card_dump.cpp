// Loads the PC build of the plugin, hands it a patch with one module in the first place, lets it build the rack, and writes every parameter
// as "index value" lines (the format core/tools/preview_skin.py reads). Offline; no device.
//   card_dump <plugin .so> <plugin folder> <extra-state text> <out file> [<parameter id> <value> ...]
// (the optional pairs are set once the rack is built: "scroll 1" shows the rack one column along; the value is the parameter's integer)
#include <dlfcn.h>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <thread>
#include <vector>

#include "mpc_vst2_abi.h"
#include "params.h"

static VstIntPtr host(AEffect *, VstInt32 op, VstInt32, VstIntPtr, void *, float) { return op == audioMasterVersion ? 2400 : 0; }
static void sleepMs(int ms) { std::this_thread::sleep_for(std::chrono::milliseconds(ms)); }
static uint32_t rd32(const uint8_t *p) { return uint32_t(p[0]) | uint32_t(p[1]) << 8 | uint32_t(p[2]) << 16 | uint32_t(p[3]) << 24; }

int main(int argc, char **argv)
{
	if (argc < 5) return 2;
	setenv("MPC_PLUGIN_FOLDER", argv[2], 1);
	void *h = dlopen(argv[1], RTLD_NOW);
	if (!h) { std::printf("dlopen: %s\n", dlerror()); return 1; }
	AEffect *e = reinterpret_cast<AEffect *(*)(audioMasterCallback)>(dlsym(h, "VSTPluginMain"))(host);
	e->dispatcher(e, effOpen, 0, 0, nullptr, 0);
	e->dispatcher(e, effSetSampleRate, 0, 0, nullptr, 48000.f);
	e->dispatcher(e, effMainsChanged, 0, 1, nullptr, 0);
	sleepMs(400);
	const std::string extra = argv[3];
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
	for (int i = 0; i < 30; ++i) {   // the worker builds the rack meanwhile
		e->processReplacing(e, nullptr, outs, 256);
		sleepMs(100);
	}
	for (int a = 5; a + 1 < argc; a += 2)
		for (int i = 0; i < prm::kNum; ++i)
			if (std::string(prm::kDefs[i].id) == argv[a]) {
				const float v = float(std::atof(argv[a + 1]));
				e->setParameter(e, i, prm::kDefs[i].count > 1 ? v / float(prm::kDefs[i].count - 1) : v);
				break;
			}
	sleepMs(1200);
	for (int i = 0; i < 6; ++i) { e->processReplacing(e, nullptr, outs, 256); sleepMs(100); }
	FILE *f = std::fopen(argv[4], "w");
	if (!f) return 1;
	for (int i = 0; i < prm::kNum; ++i) std::fprintf(f, "%d %.6f\n", i, double(e->getParameter(e, i)));
	std::fprintf(f, "status ModularMPC\n");
	std::fclose(f);
	e->dispatcher(e, effMainsChanged, 0, 0, nullptr, 0);
	e->dispatcher(e, effClose, 0, 0, nullptr, 0);
	dlclose(h);
	return 0;
}
