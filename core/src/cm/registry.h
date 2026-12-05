// A pack lists its modules as Entries (its cm/all.h: registry()).
#pragma once
#include <memory>

#include "module.h"

namespace cm {

struct Entry {
	const char *id;          // "<family>.<module>": saved patches hold it, so it never changes
	const char *type;        // the name on the panel and in the pack's cards
	const char *categories;  // of: oscillators filters amplifiers envelopes modulators utilities sequencers effects (comma separated)
	const char *description; // one line for the picker
	std::unique_ptr<Module> (*make)();
};

} // namespace cm
