// Offline gesture test: load the native build, play touch gestures into the XYPad parameters, check cables in the log/state.
#include <dlfcn.h>
#include <cstdio>
#include <cstring>
#include <string>
#include <thread>
#include <chrono>
#include "../../spike/src/geometry.h"
#include "mpc_vst2_abi.h"

static int automates = 0;
static VstIntPtr host(AEffect *, VstInt32 op, VstInt32, VstIntPtr, void *, float)
{
	if (op == audioMasterVersion) return 2400;
	if (op == audioMasterAutomate) ++automates;
	return 0;
}
static AEffect *e;
static int idx(const char *id) { for (int i = 0; i < geo::kNumParams; ++i) if (!strcmp(geo::kParamIds[i], id)) return i; return -1; }
static void sleepMs(int ms) { std::this_thread::sleep_for(std::chrono::milliseconds(ms)); }
static void touch(int page, float px, float py) {   // inset 0, y not inverted
	const char *xs[] = {"tax", "tbx", "tzx"}, *ys[] = {"tay", "tby", "tzy"};
	e->setParameter(e, idx(xs[page]), px / 1280.f);
	e->setParameter(e, idx(ys[page]), py == 0 ? 0.f : 1.f - py / 628.f);
	sleepMs(12);
}
static void lift(int page) { touch(page, 0, 0); sleepMs(12); }
static std::string state() {
	void *p = nullptr;
	VstIntPtr n = e->dispatcher(e, effGetChunk, 0, 0, &p, 0);
	std::string s((const char *)p, (size_t)n);
	size_t at = s.find("patchlab1;");
	return at == std::string::npos ? "?" : s.substr(at);
}
static int fails = 0;
static void expect(const char *what, const std::string &got, const std::string &want) {
	printf("%s %s: %s\n", got == want ? "PASS" : "FAIL", what, got.c_str());
	if (got != want) { ++fails; printf("     want %s\n", want.c_str()); }
}
int main(int argc, char **argv) {
	void *h = dlopen(argv[1], RTLD_NOW);
	if (!h) { printf("dlopen: %s\n", dlerror()); return 1; }
	auto entry = (AEffect * (*)(audioMasterCallback)) dlsym(h, "VSTPluginMain");
	e = entry(host);
	e->dispatcher(e, effOpen, 0, 0, nullptr, 0);
	sleepMs(50);
	// pick two jacks on page B
	int onB[geo::kNumJacks], nb = 0;
	for (int j = 0; j < geo::kNumJacks; ++j) if (geo::kJacks[j].x[1] >= 0) onB[nb++] = j;
	const int a = onB[0], b = onB[5], c = onB[10];
	const auto &A = geo::kJacks[a], &B = geo::kJacks[b], &C = geo::kJacks[c];
	printf("jacks %d (%s %.0f,%.0f) %d (%s) %d (%s)\n", a, A.module, A.x[1], A.y[1], b, B.module, c, C.module);
	// 1. drag a -> b (the plug is lifted above the finger: the finger sits below the target)
	touch(1, A.x[1], A.y[1]);
	for (int i = 1; i <= 10; ++i) touch(1, A.x[1] + (B.x[1] - A.x[1]) * i / 10, A.y[1] + (B.y[1] + 40 - A.y[1]) * i / 10);
	lift(1);
	expect("drag a->b", state(), "patchlab1;" + std::to_string(a) + "," + std::to_string(b) + ",0;");
	// 2. a drop in empty space makes nothing
	touch(1, C.x[1], C.y[1]);
	touch(1, 640, 300 + 40); touch(1, 641, 300 + 40);
	lift(1);
	expect("drop in space", state(), "patchlab1;" + std::to_string(a) + "," + std::to_string(b) + ",0;");
	// 3. stacking: a second cable from b's jack picks b's end up (a jack with a plug = pick up); from c to b stacks
	touch(1, C.x[1], C.y[1]);
	for (int i = 1; i <= 8; ++i) touch(1, C.x[1] + (B.x[1] - C.x[1]) * i / 8, C.y[1] + (B.y[1] + 40 - C.y[1]) * i / 8);
	lift(1);
	expect("stack c->b", state(), "patchlab1;" + std::to_string(a) + "," + std::to_string(b) + ",0;" + std::to_string(c) + "," + std::to_string(b) + ",2;");
	// 4. pull b's top cable out and drop it: unplugged
	touch(1, B.x[1], B.y[1]); touch(1, 640, 340); touch(1, 642, 340);
	lift(1);
	expect("unplug top", state(), "patchlab1;" + std::to_string(a) + "," + std::to_string(b) + ",0;");
	// 5. timeout release on ZOOM (no reset)
	int onZ[geo::kNumJacks], nz = 0;
	for (int j = 0; j < geo::kNumJacks; ++j) if (geo::kJacks[j].x[2] >= 0) onZ[nz++] = j;
	const int za = onZ[0], zb = onZ[nz - 1];
	const auto &ZA = geo::kJacks[za], &ZB = geo::kJacks[zb];
	touch(2, ZA.x[2], ZA.y[2]);
	for (int i = 1; i <= 6; ++i) touch(2, ZA.x[2] + (ZB.x[2] - ZA.x[2]) * i / 6, ZA.y[2] + (ZB.y[2] + 56 - ZA.y[2]) * i / 6);
	sleepMs(400);
	std::string s = state();
	// za holds cable a-b (a = za): touching it picks up that end, so b stays fixed and the cable now ends in zb
	expect("zoom timeout release (pick up + replug)", s, "patchlab1;" + std::to_string(b) + "," + std::to_string(zb) + ",0;");
	// 6. tap mode: tap a, tap c
	e->setParameter(e, idx("mode"), 1.f); sleepMs(20);
	e->setParameter(e, idx("clear"), 1.f); sleepMs(20); e->setParameter(e, idx("clear"), 0.f); sleepMs(20);
	touch(1, A.x[1], A.y[1]); lift(1);
	touch(1, C.x[1], C.y[1]); lift(1);
	expect("tap a, tap c", state(), "patchlab1;" + std::to_string(a) + "," + std::to_string(c) + ",3;");
	printf("automate calls: %d\n", automates);
	e->dispatcher(e, effClose, 0, 0, nullptr, 0);
	return fails ? 1 : 0;
}
