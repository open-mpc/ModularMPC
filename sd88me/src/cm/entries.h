// SD88ME: one entry each, in the order of the menu (append only). The id is what saved patches hold and never changes.
#pragma once

#include <memory>
#include <vector>

#include "cartesian.h"
#include "registry.h"

namespace cm {

inline void addSd88me(std::vector<Entry> &r)
{
	r.insert(r.end(), {
		{"sd88me.cartesian", "CARTESIAN", "sequencers,utilities", "4 X 4 GRID SEQUENCER", []() -> std::unique_ptr<Module> { return std::make_unique<Cartesian>(); }},
	});
}

} // namespace cm
