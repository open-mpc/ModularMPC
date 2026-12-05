// The factory bank: every pack's (core/tools/gen_presets.cpp; module names are unique across packs).
#pragma once

#define bank sysmBank
#include "../../sysm-100/tools/factory_presets.h"
#undef bank
#define bank basicsBank
#include "../../basics/tools/factory_presets.h"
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
	return b;
}

} // namespace
