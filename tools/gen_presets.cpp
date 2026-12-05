// The factory presets: MPC preset files (.xpl) written from the plugin's own fresh state. The SDK's presets.json carries parameter
// values only, and a patch is also its cables (the extra state), so the files are made here instead.
//   g++ -std=c++17 -O1 -I $SDK/framework -I src tools/gen_presets.cpp -o build/gen_presets -ldl
//   ./build/gen_presets build/native/sysm-100.so "build/sd88me - VST - SYSM-100/Presets"
#include <dlfcn.h>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <map>
#include <memory>
#include <string>
#include <vector>
#include "mpc_vst2_abi.h"
#include "cm/all.h"
#include "layout.h"
#include "params.h"
#include "xpl_presets.h"

namespace {

constexpr int R = -1; // the bottom row, in a cable
constexpr int NJ = lay::kJacks;

struct Set { int slot; const char *control; double value; }; // engine values: sliders 0..1, switches their position
struct Patch { int a; const char *ja; int b; const char *jb; };
struct Preset {
	const char *folder, *name;
	std::vector<const char *> rack; // modules from slot 0 on
	std::vector<Set> set;
	std::vector<Patch> cables;
	int focusSlot = 1, focusBank = 0;
	bool free = false; // sounds without a key (sequencers, drones)
	double level = 0.9;
};

// 182: the step slider that gives v volts on the low range (m182.h level())
double step(double volts)
{
	const double line = 10.0 * 120e3 / 82e3, gain = 82e3 * 39e3 / 121e3;
	double lo = 0, hi = 1;
	for (int i = 0; i < 40; ++i) {
		const double a = 0.5 * (lo + hi), v = line * a / (120e3 + a * (1 - a) * 50e3) * gain;
		(v < volts ? lo : hi) = a;
	}
	return 0.5 * (lo + hi);
}
double semi(int s) { return step(s / 12.0); }

} // namespace

#include "factory_presets.h"

int main(int argc, char **argv)
{
	if (argc < 3) { std::fprintf(stderr, "usage: gen_presets <plugin.so> <Presets folder>\n"); return 2; }
	void *lib = dlopen(argv[1], RTLD_NOW);
	if (!lib) { std::fprintf(stderr, "%s\n", dlerror()); return 1; }
	auto entry = reinterpret_cast<AEffect *(*)(audioMasterCallback)>(dlsym(lib, "VSTPluginMain"));
	AEffect *e = entry([](AEffect *, VstInt32 op, VstInt32, VstIntPtr, void *, float) -> VstIntPtr { return op == audioMasterVersion ? 2400 : 0; });
	e->dispatcher(e, effOpen, 0, 0, nullptr, 0);
	void *p = nullptr;
	const VstIntPtr n = e->dispatcher(e, effGetChunk, 0, 0, &p, 0);
	const uint8_t *c = static_cast<const uint8_t *>(p);
	if (n < 12 || std::memcmp(c, "MPCP", 4) != 0) { std::fprintf(stderr, "unexpected state\n"); return 1; }
	auto u32 = [&](size_t at) { uint32_t v; std::memcpy(&v, c + at, 4); return v; };
	std::vector<xplkit::Value> base;
	size_t pos = 12;
	for (uint32_t k = 0; k < u32(8); ++k) {
		const size_t len = c[pos++];
		xplkit::Value v{std::string(reinterpret_cast<const char *>(c + pos), len), 0, 0};
		pos += len;
		std::memcpy(&v.plain, c + pos, 4);
		std::memcpy(&v.norm, c + pos + 4, 4);
		pos += 8;
		base.push_back(v);
	}
	const xplkit::Info info = [&] {
		xplkit::Info i;
		char name[64] = {}, vendor[64] = {};
		e->dispatcher(e, effGetEffectName, 0, 0, name, 0);
		e->dispatcher(e, effGetVendorString, 0, 0, vendor, 0);
		i.name = name;
		i.vendor = vendor;
		i.library = "@LIBRARY@"; // filled in by the SDK's installer (or by the plugin itself)
		i.uid = uint32_t(e->uniqueID);
		i.version = e->version;
		return i;
	}();
	e->dispatcher(e, effClose, 0, 0, nullptr, 0);

	std::map<std::string, size_t> at;
	for (size_t i = 0; i < base.size(); ++i) at[base[i].id] = i;
	const std::string out = argv[2];
	xplkit::makeDirs(out);
	int number = 0, bad = 0;
	for (const Preset &pr : bank()) {
		std::vector<xplkit::Value> v = base;
		auto put = [&](const std::string &id, double plain, double norm) {
			const auto it = at.find(id);
			if (it == at.end()) { std::fprintf(stderr, "%s: no parameter %s\n", pr.name, id.c_str()); ++bad; return; }
			v[it->second].plain = float(plain);
			v[it->second].norm = float(norm);
		};
		auto id = [](const char *fmt, int a, int b = 0) { char s[32]; std::snprintf(s, sizeof s, fmt, a, b); return std::string(s); };
		std::vector<std::unique_ptr<cm::Module>> mods;
		for (int s = 0; s < lay::kSlots; ++s) {
			const char *type = s < int(pr.rack.size()) ? pr.rack[size_t(s)] : nullptr;
			int t = 0;
			for (int i = 0; type && i < lay::kTypes; ++i)
				if (!std::strcmp(lay::kType[i].name, type)) t = i + 1;
			if (type && !t) { std::fprintf(stderr, "%s: no module %s\n", pr.name, type); ++bad; }
			mods.push_back(t ? cm::makeModule(type) : nullptr);
			put(id("s%02d_module", s), t, double(t) / lay::kTypes);
			for (int k = 0; k < lay::kControls; ++k) {
				double e_ = 0, norm = 0;
				if (t && k < int(mods[size_t(s)]->controls.size())) {
					cm::Control &ctl = mods[size_t(s)]->controls[size_t(k)];
					for (const Set &x : pr.set)
						if (x.slot == s && !std::strcmp(x.control, ctl.name)) ctl.value = x.value;
					e_ = ctl.value;
					norm = ctl.steps > 1 ? e_ / (ctl.steps - 1) : e_;
				}
				put(id("s%02d_c%02d", s, k + 1), norm, norm);
			}
		}
		for (const Set &x : pr.set)
			if (x.slot >= int(mods.size()) || !mods[size_t(x.slot)] || mods[size_t(x.slot)]->control(x.control) < 0) {
				std::fprintf(stderr, "%s: slot %d has no control %s\n", pr.name, x.slot, x.control);
				++bad;
			}
		put("out_level", pr.level, pr.level);
		put("scroll", 0, 0);
		put("status", 600 + number, double(600 + number) / 1023); // differs from a running plugin's: the load is seen to start
		auto strip = cm::makeModule("STRIP");
		auto jack = [&](int s, const char *name) {
			cm::Module *m = s == R ? strip.get() : s < int(mods.size()) ? mods[size_t(s)].get() : nullptr;
			const int j = m ? m->jack(name) : -1;
			if (j < 0) { std::fprintf(stderr, "%s: slot %d has no jack %s\n", pr.name, s, name); ++bad; }
			return (s == R ? lay::kSlots : s) * NJ + std::max(0, j);
		};
		std::string extra = "centum1;f" + std::to_string(pr.focusSlot) + "," + std::to_string(pr.focusBank) + ";";
		int colour = 0;
		for (const Patch &x : pr.cables) {
			const int a = jack(x.a, x.ja), b = jack(x.b, x.jb);
			extra += std::to_string(a) + "," + std::to_string(b) + "," + std::to_string(colour++ % lay::kColours) + ";";
		}
		const std::vector<uint8_t> chunk = xplkit::makeChunk(v, std::vector<uint8_t>(extra.begin(), extra.end()));
		char file[160];
		if (!*pr.folder) std::snprintf(file, sizeof file, "%03d-%s.xpl", number, pr.name);
		else std::snprintf(file, sizeof file, "%03d-%s-%s.xpl", number, pr.folder, pr.name);
		const std::string text = xplkit::makeXpl(info, pr.name, xplkit::makeBank(info, chunk));
		FILE *f = std::fopen((out + "/" + file).c_str(), "w");
		if (!f || std::fwrite(text.data(), 1, text.size(), f) != text.size()) { std::fprintf(stderr, "cannot write %s\n", file); ++bad; }
		if (f) std::fclose(f);
		std::printf("%s%s\n", file, pr.free ? "  (plays by itself)" : "");
		++number;
	}
	std::printf("%d presets%s\n", number, bad ? ", WITH ERRORS" : "");
	return bad ? 1 : 0;
}
