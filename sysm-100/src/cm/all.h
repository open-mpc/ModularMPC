// SYSM-100's module registry: one entry per module, in the order of its menu (append only). The id is what saved patches
// hold and never changes. OUTPUT and STRIP (the fixed bottom row) are not on the menu.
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
#include "registry.h"

namespace cm {

inline const std::vector<Entry> &registry()
{
	// never destroyed: static destructors at dlclose crash the zig builds (as Jupe-6)
	static const std::vector<Entry> &r = *new std::vector<Entry>{
		{"sysm100.110", "110", "oscillators,filters,amplifiers", "VCO - VCF - VCA",
		 []() -> std::unique_ptr<Module> { return std::make_unique<Module110>(); }},
		{"sysm100.112", "112", "oscillators", "DUAL VCO",
		 []() -> std::unique_ptr<Module> { return std::make_unique<Module112>(); }},
		{"sysm100.121", "121", "filters", "DUAL VCF",
		 []() -> std::unique_ptr<Module> { return std::make_unique<Module121>(); }},
		{"sysm100.130", "130", "amplifiers", "DUAL VCA",
		 []() -> std::unique_ptr<Module> { return std::make_unique<Module130>(); }},
		{"sysm100.131", "131", "utilities", "OUTPUT MIXER",
		 []() -> std::unique_ptr<Module> { return std::make_unique<Module131>(); }},
		{"sysm100.132", "132", "utilities", "DUAL MIXER, CV SOURCE",
		 []() -> std::unique_ptr<Module> { return std::make_unique<Module132>(); }},
		{"sysm100.140", "140", "envelopes,modulators", "DUAL ENVELOPE, LFO",
		 []() -> std::unique_ptr<Module> { return std::make_unique<Module140>(); }},
		{"sysm100.150", "150", "modulators", "RING, NOISE, S&H, LFO",
		 []() -> std::unique_ptr<Module> { return std::make_unique<Module150>(); }},
		{"sysm100.165", "165", "utilities", "DUAL PORTAMENTO",
		 []() -> std::unique_ptr<Module> { return std::make_unique<Module165>(); }},
		{"sysm100.172", "172", "effects", "PHASER, DELAYS",
		 []() -> std::unique_ptr<Module> { return std::make_unique<Module172>(); }},
		{"sysm100.173", "173", "utilities", "SIGNAL GATES, MULTIPLES",
		 []() -> std::unique_ptr<Module> { return std::make_unique<Module173>(); }},
		{"sysm100.174", "174", "effects,filters", "PARAMETRIC EQ",
		 []() -> std::unique_ptr<Module> { return std::make_unique<Module174>(); }},
		{"sysm100.182", "182", "sequencers", "ANALOG SEQUENCER",
		 []() -> std::unique_ptr<Module> { return std::make_unique<Module182>(); }},
		{"sysm100.midi-cv", "MIDI-CV", "utilities", "MPC MIDI TO CV",
		 []() -> std::unique_ptr<Module> { return std::make_unique<MidiCv>(); }},
		{"sysm100.cv-exp", "CV EXP", "utilities", "VOICES 2 - 4",
		 []() -> std::unique_ptr<Module> { return std::make_unique<MidiExp>(); }},
		{"sysm100.112s", "112S", "oscillators", "SINGLE VCO",
		 []() -> std::unique_ptr<Module> { return std::make_unique<Module112>(1); }},
		{"sysm100.121s", "121S", "filters", "SINGLE VCF",
		 []() -> std::unique_ptr<Module> { return std::make_unique<Module121>(1); }},
		{"sysm100.130s", "130S", "amplifiers", "SINGLE VCA",
		 []() -> std::unique_ptr<Module> { return std::make_unique<Module130>(1); }},
		{"sysm100.132s", "132S", "utilities", "SINGLE MIXER",
		 []() -> std::unique_ptr<Module> { return std::make_unique<Module132>(1); }},
		{"sysm100.140s", "140S", "envelopes,modulators", "ENVELOPE, LFO",
		 []() -> std::unique_ptr<Module> { return std::make_unique<Module140>(1); }},
		{"sysm100.165s", "165S", "utilities", "SINGLE PORTAMENTO",
		 []() -> std::unique_ptr<Module> { return std::make_unique<Module165>(1); }},
	};
	return r;
}

} // namespace cm

#include "factory.h" // moduleTypes, makeModule, makeById, allModules
