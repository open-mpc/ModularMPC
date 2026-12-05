// Every module type, in the order of the plugin's module menu (append only from the first release: saved patches store this
// index). OUTPUT and STRIP (the fixed bottom row) are not on the menu.
#pragma once

#include <memory>
#include <string>
#include <vector>

#include "m110.h"
#include "m112.h"
#include "m121.h"
#include "m130.h"
#include "m131.h"
#include "m132.h"
#include "m140.h"
#include "m150.h"
#include "m165.h"
#include "m172.h"
#include "m173.h"
#include "m174.h"
#include "m182.h"
#include "midicv.h"
#include "output.h"

namespace cm {

inline const std::vector<std::string> &moduleTypes()
{
	// never destroyed: static destructors at dlclose crash the zig builds (as Jupe-6)
	static const std::vector<std::string> &t = *new std::vector<std::string>{"110", "112", "121", "130", "131", "132", "140", "150", "165", "172", "173", "174", "182", "MIDI-CV", "CV EXP",
	                                                                          "112S", "121S", "130S", "132S", "140S", "165S"};
	return t;
}

inline std::unique_ptr<Module> makeModule(const std::string &type)
{
	if (type == "110") return std::make_unique<Module110>();
	if (type == "112") return std::make_unique<Module112>();
	if (type == "121") return std::make_unique<Module121>();
	if (type == "130") return std::make_unique<Module130>();
	if (type == "131") return std::make_unique<Module131>();
	if (type == "132") return std::make_unique<Module132>();
	if (type == "140") return std::make_unique<Module140>();
	if (type == "150") return std::make_unique<Module150>();
	if (type == "165") return std::make_unique<Module165>();
	if (type == "172") return std::make_unique<Module172>();
	if (type == "173") return std::make_unique<Module173>();
	if (type == "174") return std::make_unique<Module174>();
	if (type == "182") return std::make_unique<Module182>();
	if (type == "MIDI-CV") return std::make_unique<MidiCv>();
	if (type == "CV EXP") return std::make_unique<MidiExp>();
	if (type == "112S") return std::make_unique<Module112>(1);
	if (type == "121S") return std::make_unique<Module121>(1);
	if (type == "130S") return std::make_unique<Module130>(1);
	if (type == "132S") return std::make_unique<Module132>(1);
	if (type == "140S") return std::make_unique<Module140>(1);
	if (type == "165S") return std::make_unique<Module165>(1);
	if (type == "OUTPUT") return std::make_unique<OutputModule>();
	if (type == "STRIP") return std::make_unique<StripModule>();
	return nullptr;
}

inline std::vector<std::unique_ptr<Module>> allModules()
{
	std::vector<std::unique_ptr<Module>> v;
	for (const std::string &t : moduleTypes())
		v.push_back(makeModule(t));
	return v;
}

} // namespace cm
