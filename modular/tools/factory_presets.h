// The factory bank: every pack's (core/tools/gen_presets.cpp; module names are unique across packs).
#pragma once
#include <string>

#define bank sysmBank
#include "../../sysm-100/tools/factory_presets.h"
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
	static std::vector<std::string> folders; // SYS-55's under folders of their own (its names repeat SYS-M100's: Squelch, Pulse Sub)
	std::vector<Preset> g = sys55Bank();
	folders.reserve(g.size());
	for (Preset &p : g) {
		if (std::string(p.name) == "Empty Rack") continue;
		folders.push_back(std::string("SYS-55") + (*p.folder ? std::string(" ") + p.folder : std::string()));
		p.folder = folders.back().c_str();
		b.push_back(p);
	}
	return b;
}

} // namespace
