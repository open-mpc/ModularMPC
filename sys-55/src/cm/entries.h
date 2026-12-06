// SYS-55's modules: one entry each, in the order of its menu (append only). The id is what saved patches hold and never
// changes. Used by this plugin (all.h) and by ModularMPC.
#pragma once

#include <memory>
#include <string>
#include <vector>

#include "g902.h"
#include "g903.h"
#include "g904.h"
#include "g907.h"
#include "g911.h"
#include "g905.h"
#include "g911a.h"
#include "g912.h"
#include "g914.h"
#include "g921.h"
#include "g960.h"
#include "g961.h"
#include "g962.h"
#include "gcp3a.h"
#include "g995.h"
#include "midicv.h"
#include "output.h"
#include "registry.h"

namespace cm {

inline void addSys55(std::vector<Entry> &r)
{
	const std::vector<Entry> mine = {
		{"sys55.921", "921", "oscillators", "OSCILLATOR", []() -> std::unique_ptr<Module> { return std::make_unique<G921>(); }},
		{"sys55.904a", "904A", "filters", "LOW PASS FILTER", []() -> std::unique_ptr<Module> { return std::make_unique<G904>(false); }},
		{"sys55.904b", "904B", "filters", "HIGH PASS FILTER", []() -> std::unique_ptr<Module> { return std::make_unique<G904>(true); }},
		{"sys55.902", "902", "amplifiers", "VOLTAGE CONTROLLED AMP", []() -> std::unique_ptr<Module> { return std::make_unique<G902>(); }},
		{"sys55.911", "911", "envelopes", "ENVELOPE GENERATOR", []() -> std::unique_ptr<Module> { return std::make_unique<G911>(); }},
		{"sys55.cp3a", "CP3A", "utilities", "FOUR INPUT MIXER", []() -> std::unique_ptr<Module> { return std::make_unique<GCp3a>(); }},
		{"sys55.903a", "903A", "modulators", "RANDOM SIGNAL SOURCE", []() -> std::unique_ptr<Module> { return std::make_unique<G903>(); }},
		{"sys55.907", "907", "filters,effects", "FIXED FILTER BANK", []() -> std::unique_ptr<Module> { return std::make_unique<G907>(); }},
		{"sys55.995", "995", "utilities", "ATTENUATORS", []() -> std::unique_ptr<Module> { return std::make_unique<G995>(); }},
		{"sys55.midi-cv", "MIDI-CV", "utilities", "MPC MIDI TO CV", []() -> std::unique_ptr<Module> { return std::make_unique<MidiCv>(); }},
		{"sys55.911a", "911A", "envelopes,utilities", "DUAL TRIGGER DELAY", []() -> std::unique_ptr<Module> { return std::make_unique<G911A>(); }},
		{"sys55.912", "912", "modulators,utilities", "ENVELOPE FOLLOWER", []() -> std::unique_ptr<Module> { return std::make_unique<G912>(); }},
		{"sys55.960", "960", "sequencers", "SEQUENTIAL CONTROLLER", []() -> std::unique_ptr<Module> { return std::make_unique<G960>(); }},
		{"sys55.961", "961", "utilities", "INTERFACE", []() -> std::unique_ptr<Module> { return std::make_unique<G961>(); }},
		{"sys55.962", "962", "sequencers,utilities", "SEQUENTIAL SWITCH", []() -> std::unique_ptr<Module> { return std::make_unique<G962>(); }},
		{"sys55.905", "905", "effects", "REVERBERATION UNIT", []() -> std::unique_ptr<Module> { return std::make_unique<G905>(); }},
		{"sys55.914", "914", "filters,effects", "FIXED FILTER BANK", []() -> std::unique_ptr<Module> { return std::make_unique<G914>(); }},
	};
	r.insert(r.end(), mine.begin(), mine.end());
}

} // namespace cm
