// ModularMPC's own modules: BASICS, and the keyboard interfaces every series needs. The other series are module packs (Packs/ in the
// plugin's folder): SYS-100M and the 900 Series ship with the plugin, built by core/tools/make_pack.py from their folders.
#pragma once
#include <string>

#include "../../../basics/src/cm/entries.h"
#ifdef CM_ALL_SERIES // (tools only: gen_presets checks the factory presets against every series)
#include "../../../sys-100m/src/cm/entries.h"
#include "../../../sys-55/src/cm/entries.h"
#endif
#include "midicv.h"
#include "output.h"

namespace cm {

inline const std::vector<Entry> &registry()
{
	// never destroyed: static destructors at dlclose crash the zig builds
	static const std::vector<Entry> &r = *new std::vector<Entry>([] {
		std::vector<Entry> v = {
			// (their ids are SYS-100M's, where they came from: saved patches hold them)
			{"sysm100.midi-cv", "MIDI-CV", "utilities", "MPC MIDI TO CV", []() -> std::unique_ptr<Module> { return std::make_unique<MidiCv>(); }},
			{"sysm100.cv-exp", "CV EXP", "utilities", "VOICES 2 - 4", []() -> std::unique_ptr<Module> { return std::make_unique<MidiExp>(); }},
		};
		addBasics(v);
#ifdef CM_ALL_SERIES
		std::vector<Entry> series;
		addSysm100(series);
		addSys55(series);
		for (const Entry &e : series) { // a module type two series share (MIDI-CV: the same core module) is the first's
			bool have = false;
			for (const Entry &o : v) have = have || std::string(o.type) == e.type;
			if (!have) v.push_back(e);
		}
#endif
		return v;
	}());
	return r;
}

} // namespace cm

#include "factory.h" // moduleTypes, makeModule, makeById, allModules
