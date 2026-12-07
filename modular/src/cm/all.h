// ModularMPC's module registry: every pack's modules.
#include <string>
#pragma once

#include "../../../sys-100m/src/cm/entries.h"
#include "../../../basics/src/cm/entries.h"
#include "../../../sys-55/src/cm/entries.h"
#include "output.h"

namespace cm {

inline const std::vector<Entry> &registry()
{
	// never destroyed: static destructors at dlclose crash the zig builds
	static const std::vector<Entry> &r = *new std::vector<Entry>([] {
		std::vector<Entry> v;
		addSysm100(v);
		addBasics(v);
		std::vector<Entry> more;
		addSys55(more);
		for (const Entry &e : more) { // a module type two packs share (MIDI-CV: the same core module) is the first pack's
			bool have = false;
			for (const Entry &o : v) have = have || std::string(o.type) == e.type;
			if (!have) v.push_back(e);
		}
		return v;
	}());
	return r;
}

} // namespace cm

#include "factory.h" // moduleTypes, makeModule, makeById, allModules
