// 200 SERIES: one entry each, in the order of the menu (append only). The id is what saved patches hold and never changes.
#pragma once

#include <memory>
#include <vector>

#include "matrix.h"
#include "mixer.h"
#include "registry.h"

namespace cm {

inline void add200series(std::vector<Entry> &r)
{
	const std::vector<Entry> mine = {
		{"200series.matrix", "205 MATRIX MIXER", "utilities,amplifiers", "5 IN 4 OUT MATRIX MIXER", []() -> std::unique_ptr<Module> { return std::make_unique<Matrix>(); }},
		{"200series.mixer", "207 MIXER", "utilities,amplifiers", "6 CH STEREO MIXER", []() -> std::unique_ptr<Module> { return std::make_unique<Mixer>(); }},
	};
	r.insert(r.end(), mine.begin(), mine.end());
}

} // namespace cm
