// How many parameter updates reach the host while its main thread is busy (core/src/host_budget.h). MPC copies each update to 16 listeners on a
// queue of 10240 messages: a full one freezes MPC. Then: does the host end up with every value, and does the screen follow a touch at once?
//   ./build/flood_test <plugin .so> <plugin folder> <presets folder>
#include <dirent.h>
#include <dlfcn.h>
#include <algorithm>
#include <atomic>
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
#include "xpl_presets.h"

static const int kRoom = 10240 / 16; // updates that fit
static int fails = 0;
static std::atomic<int> sent{0};
static std::atomic<AEffect *> watched{nullptr};
static std::vector<std::atomic<float>> has(size_t(prm::kNum)); // what the host believes each parameter is
static VstIntPtr host(AEffect *e, VstInt32 op, VstInt32 i, VstIntPtr, void *, float v)
{
	if (op == audioMasterVersion) return 2400;
	if (op == audioMasterAutomate) {
		sent++;
		if (e == watched.load() && i >= 0 && i < prm::kNum) has[size_t(i)] = v;
	}
	return 0;
}
static void sleepMs(int ms) { std::this_thread::sleep_for(std::chrono::milliseconds(ms)); }
static void check(bool ok, const char *what, int got, int limit) { std::printf("%s %-66s %5d (%d)\n", ok ? "PASS" : "FAIL", what, got, limit); fails += !ok; }
static AEffect *(*entry)(audioMasterCallback);
static AEffect *make()
{
	AEffect *e = entry(host);
	if (!watched.load()) { watched = e; for (int i = 0; i < prm::kNum; ++i) has[size_t(i)] = e->getParameter(e, i); }
	e->dispatcher(e, effOpen, 0, 0, nullptr, 0);
	e->dispatcher(e, effSetSampleRate, 0, 0, nullptr, 48000.f);
	e->dispatcher(e, effMainsChanged, 0, 1, nullptr, 0);
	return e;
}
static void load(AEffect *e, const std::string &s)
{
	e->dispatcher(e, effSetChunk, 0, VstIntPtr(s.size()), const_cast<char *>(s.data()), 0);
	if (e == watched.load()) for (int i = 0; i < prm::kNum; ++i) has[size_t(i)] = e->getParameter(e, i); // a host reads a loaded state back
}
static int wrong(AEffect *e, bool list = false)
{
	int n = 0;
	for (int i = 0; i < prm::kNum; ++i)
		if (std::fabs(has[size_t(i)] - e->getParameter(e, i)) > 1e-5f && ++n && list && n < 8) std::printf("     %s: host %g plugin %g\n", prm::kDefs[i].id, double(has[size_t(i)].load()), double(e->getParameter(e, i)));
	return n;
}
static int settle(AEffect *e, int limitMs)
{
	int ms = 0;
	for (; ms < limitMs && wrong(e); ms += 20) sleepMs(20);
	if (wrong(e)) wrong(e, true);
	return ms;
}

int main(int argc, char **argv)
{
	if (argc < 4) return 2;
	std::setvbuf(stdout, nullptr, _IOLBF, 0);
	setenv("MPC_PLUGIN_FOLDER", argv[2], 1);
	void *h = dlopen(argv[1], RTLD_NOW);
	if (!h) { std::printf("dlopen: %s\n", dlerror()); return 1; }
	entry = reinterpret_cast<AEffect *(*)(audioMasterCallback)>(dlsym(h, "VSTPluginMain"));
	std::vector<std::string> files, banks;
	if (DIR *d = opendir(argv[3])) {
		while (dirent *de = readdir(d)) if (std::strstr(de->d_name, ".xpl")) files.push_back(de->d_name);
		closedir(d);
	}
	std::sort(files.begin(), files.end());
	for (const std::string &f : files) {
		const std::vector<uint8_t> b = xplkit::unbase64(xplkit::between(xplkit::readAll(std::string(argv[3]) + "/" + f), "<state64>", "</state64>"));
		if (b.size() > 160) banks.emplace_back(b.begin() + 160, b.end()); // (the bank header)
	}
	if (banks.size() < 8) { std::printf("no presets in %s\n", argv[3]); return 1; }

	AEffect *a = make();
	sleepMs(1000);
	check(sent < kRoom / 2, "a new track, 1 s: updates sent", sent, kRoom / 2);
	int ms = settle(a, 5000);
	check(ms <= 1000, "and the host has every value after (ms)", ms, 1000);

	int from = sent; // two tracks of a project, the main thread away for 6 s
	AEffect *b = make();
	sleepMs(300);
	load(b, banks[5]);
	load(a, banks[7]);
	sleepMs(5700);
	check(sent - from < kRoom, "a project load, main thread busy for 6 s: updates sent", sent - from, kRoom);
	ms = settle(a, 15000);
	check(ms < 15000, "then the host gets every value, after (ms)", ms, 15000);
	sleepMs(10500); // (the slow period after a load is over)

	from = sent;
	const auto t0 = std::chrono::steady_clock::now();
	for (int k = 0; k < 64; ++k) { load(a, banks[size_t(k) % banks.size()]); sleepMs(30); } // the preset wheel
	std::printf("     (64 presets took %d ms)\n", int(std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - t0).count()));
	check(sent - from < kRoom, "64 presets one after another: updates sent", sent - from, kRoom);
	ms = settle(a, 9000);
	check(ms < 8000, "then the host gets every value, after (ms)", ms, 8000);

	sleepMs(2000);
	load(a, banks[2]);
	ms = settle(a, 9000);
	check(ms < 4000, "one preset: the host has every value after (ms)", ms, 4000);

	sleepMs(1000);
	const float at = has[size_t(prm::k_scroll)]; // an arrow: the rack moves
	for (ms = 0, a->setParameter(a, prm::k_next, 1.f); ms < 2000 && has[size_t(prm::k_scroll)] == at; ms += 5) sleepMs(5);
	a->setParameter(a, prm::k_next, 0.f);
	has[size_t(prm::k_next)] = 0.f;
	check(ms < 300, "an arrow is answered after (ms)", ms, 300);
	ms = settle(a, 5000);
	check(ms < 1000, "and the whole screen has followed after (ms)", ms, 1000);
	std::printf("%s\n", fails ? "FAILED" : "PASSED");
	std::_Exit(fails ? 1 : 0);
}
