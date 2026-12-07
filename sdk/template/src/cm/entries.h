// EXAMPLE's modules: one entry each, in the order of the menu (append only). The id is what saved patches hold and never changes.
// sdk/docs/GUIDE.md: copy this folder (sdk/tools/new_pack.sh), rename, add your modules here.
#pragma once

#include <memory>
#include <vector>

#include "atten.h"
#include "lfo.h"
#include "registry.h"

namespace cm {

inline void addExample(std::vector<Entry> &r)
{
	const std::vector<Entry> mine = {
		{"example.atten", "ATTEN", "utilities", "ATTENUVERTER AND OFFSET", []() -> std::unique_ptr<Module> { return std::make_unique<Atten>(); }},
		{"example.lfo", "LFO", "modulators", "SLOW LFO WITH RESET", []() -> std::unique_ptr<Module> { return std::make_unique<Lfo>(); }},
	};
	r.insert(r.end(), mine.begin(), mine.end());
}

} // namespace cm
