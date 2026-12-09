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
	folders.reserve(g.size());
	for (Preset &p : g) {
		if (std::string(p.name) == "Empty Rack") continue;
		folders.push_back(std::string("900 Series") + (*p.folder ? std::string(" ") + p.folder : std::string()));
		p.folder = folders.back().c_str();
		b.push_back(p);
	}
	return b;
}

} // namespace
