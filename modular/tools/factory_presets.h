// The factory bank: every pack's (core/tools/gen_presets.cpp; module names are unique across packs).
#pragma once
#include <string>

#define bank sysmBank
#include "../../sys-100m/tools/factory_presets.h"
#undef bank
#define bank basicsBank
#include "../../basics/tools/factory_presets.h"
#undef bank
#define bank sys55Bank
#define voice sys55Voice
#include "../../sys-55/tools/factory_presets.h"
#undef voice
#undef bank
#define bank b200Bank
#include "../../200-series/tools/factory_presets.h"
#undef bank
#define bank sd88Bank
#include "../../sd88me/tools/factory_presets.h"
#undef bank

namespace {

std::vector<Preset> bank()
{
	std::vector<Preset> b = basicsBank();
	for (Preset &p : b)
		if (!*p.folder)
			p.folder = "Basics";
	const std::vector<Preset> s = sysmBank();
	b.insert(b.end(), s.begin(), s.end());
	static std::vector<std::string> folders; // the 900 Series' under folders of their own (its names repeat SYS-100M's: Squelch, Pulse Sub)
	std::vector<Preset> g = sys55Bank();
	folders.reserve(64); // (the presets point into these: they must not move)
	for (Preset &p : g) {
		if (std::string(p.name) == "Empty Rack") continue;
		folders.push_back(std::string("900 Series") + (*p.folder ? std::string(" ") + p.folder : std::string()));
		p.folder = folders.back().c_str();
		b.push_back(p);
	}
	// the 200 Series', last and under folders of its own: its modules are downloaded, so these load with gaps until they are
	std::vector<Preset> t = b200Bank();
	for (Preset &p : t) {
		folders.push_back(std::string("200 Series ") + p.folder);
		p.folder = folders.back().c_str();
		b.push_back(p);
	}
	// SD88ME's, under a folder of its own (its modules, and BASICS EXTRA's CLOCK, are downloaded too)
	std::vector<Preset> q = sd88Bank();
	for (Preset &p : q) {
		folders.push_back("SD88ME");
		p.folder = folders.back().c_str();
		b.push_back(p);
	}
	return b;
}

} // namespace
