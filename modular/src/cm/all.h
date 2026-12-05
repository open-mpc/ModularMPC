// ModularMPC's module registry: every pack's modules.
#pragma once

#include "../../../sysm-100/src/cm/entries.h"
#include "../../../basics/src/cm/entries.h"
#include "output.h"

namespace cm {

inline const std::vector<Entry> &registry()
{
	// never destroyed: static destructors at dlclose crash the zig builds
	static const std::vector<Entry> &r = *new std::vector<Entry>([] {
		std::vector<Entry> v;
		addSysm100(v);
		addBasics(v);
		return v;
	}());
	return r;
}

} // namespace cm

#include "factory.h" // moduleTypes, makeModule, makeById, allModules
