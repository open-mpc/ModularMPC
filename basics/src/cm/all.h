// BASICS' module registry. KEYS is the core's; the others are open-source modules from VCV's Fundamental (GPL-3), their code
// unchanged, hosted by core/src/cm/hosted.h (rack/*.cpp). Panels, names and layouts are ours.
#pragma once

#include "midicv.h"
#include "midipoly.h"
#include "output.h"
#include "registry.h"

namespace cm {

std::unique_ptr<Module> makeBasicsVco();
std::unique_ptr<Module> makeBasicsVcf();
std::unique_ptr<Module> makeBasicsAdsr();
std::unique_ptr<Module> makeBasicsVca();

inline const std::vector<Entry> &registry()
{
	// never destroyed: static destructors at dlclose crash the zig builds
	static const std::vector<Entry> &r = *new std::vector<Entry>{
		{"basics.keys", "KEYS", "utilities", "POLY MIDI TO CV", []() -> std::unique_ptr<Module> { return std::make_unique<MidiPoly>(); }},
		{"basics.vco", "VCO", "oscillators", "POLY OSCILLATOR", makeBasicsVco},
		{"basics.vcf", "VCF", "filters", "POLY LADDER FILTER", makeBasicsVcf},
		{"basics.adsr", "ADSR", "envelopes", "POLY ENVELOPE", makeBasicsAdsr},
		{"basics.vca", "VCA", "amplifiers", "POLY AMP", makeBasicsVca},
	};
	return r;
}

} // namespace cm

#include "factory.h" // moduleTypes, makeModule, makeById, allModules
