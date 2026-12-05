// Offline gesture test: load the native build, play touch gestures into the XYPad parameters, check cables in the log/state.
#include <dlfcn.h>
#include <cstdio>
#include <cstring>
#include <string>
#include <thread>
#include <chrono>
#include <vector>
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
static void touch(int, float px, float py) {
	e->setParameter(e, idx("tcx"), px / 1280.f);
	e->setParameter(e, idx("tcy"), py == 0 ? 0.f : 1.f - py / 628.f);
	sleepMs(12);
}
static void path(int page, float x0, float y0, float x1, float y1, int n = 12) { for (int i = 1; i <= n; ++i) touch(page, x0 + (x1 - x0) * i / n, y0 + (y1 - y0) * i / n); }
static void lift(int page) { touch(page, 0, 0); sleepMs(12); }
static std::string state() {
	void *p = nullptr;
	VstIntPtr n = e->dispatcher(e, effGetChunk, 0, 0, &p, 0);
	std::string s((const char *)p, (size_t)n);
	size_t at = s.find("patchlab2;");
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
	auto set = [](const char *id, float v) { e->setParameter(e, idx(id), v); sleepMs(30); };
	auto clear = [&] { set("clear", 1.f); set("clear", 0.f); };
	auto drag = [](int a, int b) { const auto &A = geo::kJacks[a], &B = geo::kJacks[b]; touch(0, A.x, A.y); path(0, A.x, A.y, B.x, B.y, 12); lift(0); };
	auto tap = [](int a) { touch(0, geo::kJacks[a].x, geo::kJacks[a].y); lift(0); };
	auto cab = [](int a, int b, int c) { return std::to_string(a) + "," + std::to_string(b) + "," + std::to_string(c) + ";"; };
	auto on_ = [](const char *id) { return std::string(e->getParameter(e, idx(id)) > 0.5f ? "yes" : "no"); };
	std::vector<int> on;
	for (int j = 0; j < geo::kJacksPerCase; ++j) if (geo::kJacks[j].x >= 0) on.push_back(j);
	const int a = on[0], b = on[50], c = on[20];
	drag(a, b);
	expect("drag a->b", state(), "patchlab2;" + cab(a, b, 0));
	touch(0, geo::kJacks[c].x, geo::kJacks[c].y); path(0, geo::kJacks[c].x, geo::kJacks[c].y, 640, 340); lift(0);
	expect("drop in space", state(), "patchlab2;" + cab(a, b, 0));
	drag(c, b);
	expect("stack c->b", state(), "patchlab2;" + cab(a, b, 0) + cab(c, b, 2));
	touch(0, geo::kJacks[b].x, geo::kJacks[b].y); path(0, geo::kJacks[b].x, geo::kJacks[b].y, 640, 340); lift(0);
	expect("unplug top", state(), "patchlab2;" + cab(a, b, 0));
	clear();
	drag(a, b); tap(b); tap(c);
	expect("both: drag a->b, tap b, tap c", state(), "patchlab2;" + cab(a, b, 3) + cab(b, c, 0));
	set("mode", 0.5f); clear();
	set("mode", 1.f);
	drag(a, c);
	expect("tap mode: drag ignored", state(), "patchlab2;");
	tap(a); tap(c);
	expect("tap mode: tap a, tap c", state(), "patchlab2;" + cab(a, c, 1));
	set("mode", 0.f); clear();
	int k2 = -1;
	for (int j = geo::kJacksPerCase; j < geo::kNumJacks; ++j) if (geo::kJacks[j].x >= 0) { k2 = j; break; }
	const auto &K1 = geo::kJacks[c], &K2 = geo::kJacks[k2];
	touch(0, K1.x, K1.y);
	path(0, K1.x, K1.y, 1265, K1.y, 12);
	for (int i = 0; i < 70; ++i) touch(0, 1265 + (i & 1), K1.y);   // hold at the edge ~800 ms
	path(0, 1265, K1.y, K2.x, K2.y, 12);
	lift(0);
	expect("cases: drag across the edge", state(), "patchlab2;" + cab(c, k2, 2));
	// looks: a demo patch on case 1, dumped for tools/preview.py in each view
	set("case_view", 0.f); sleepMs(100); clear();
	set("demo", 1.f); set("demo", 0.f); sleepMs(200);
	auto dump = [](const char *name) {
		FILE *f = fopen((std::string("build/") + name + ".txt").c_str(), "w");
		for (int i = 0; i < geo::kNumParams; ++i) fprintf(f, "%s %.6f\n", geo::kParamIds[i], e->getParameter(e, i));
		fclose(f);
	};
	dump("view_tails");
	automates = 0;
	set("cables", 1.f); sleepMs(800);
	printf("full redraw: %d automate calls\n", automates);
	dump("view_full");
	expect("full: pool visible", on_("pv0"), "yes");
	set("cables", 0.f); set("map", 1.f); sleepMs(800);
	dump("view_map");
	set("map", 0.f); sleepMs(200);
	expect("tails again: pool hidden", on_("pv0"), "no");
	set("cables", 1.f); sleepMs(800);
	touch(0, K1.x, K1.y); path(0, K1.x, K1.y, 800, 300, 12); sleepMs(100); touch(0, 801, 300); sleepMs(600);
	dump("view_drag");
	expect("full drag: held chain visible", on_("hv0") == "yes" || on_("hv1") == "yes" || on_("hv2") == "yes" || on_("hv3") == "yes" ? "yes" : "no", "yes");
	lift(0); sleepMs(200);
	expect("after drop: held chain hidden", on_("hv0") == "no" && on_("hv1") == "no" && on_("hv2") == "no" && on_("hv3") == "no" ? "yes" : "no", "yes");
	printf("automate calls: %d\n", automates);
	e->dispatcher(e, effClose, 0, 0, nullptr, 0);
	return fails ? 1 : 0;
}
