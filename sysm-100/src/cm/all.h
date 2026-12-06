// SYS-M100's module registry (entries.h).
#pragma once

#include "entries.h"

namespace cm {

inline const std::vector<Entry> &registry()
{
	// never destroyed: static destructors at dlclose crash the zig builds (as Jupe-6)
	static const std::vector<Entry> &r = *new std::vector<Entry>([] {
		std::vector<Entry> v;
		addSysm100(v);
		return v;
	}());
	return r;
}

} // namespace cm

#include "factory.h" // moduleTypes, makeModule, makeById, allModules
