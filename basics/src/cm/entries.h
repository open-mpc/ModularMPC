// BASICS' modules. KEYS is the core's; the others are open-source modules from VCV's Fundamental (GPL-3), their code unchanged,
// hosted by core/src/cm/hosted.h (rack/*.cpp). Panels, names and layouts are ours. Used by this plugin and by ModularMPC.
#pragma once

#include "midicv.h"
#include "cvout.h"
#include "midipoly.h"
#include "registry.h"
#include "quantizer.h"
#include "tuner.h"
#include "clock.h"
#include "cvnote.h"
#include "cvcc.h"

namespace cm {

std::unique_ptr<Module> makeBasicsVco();
std::unique_ptr<Module> makeBasicsVcf();
std::unique_ptr<Module> makeBasicsAdsr();
std::unique_ptr<Module> makeBasicsVca();

inline void addBasics(std::vector<Entry> &r)
{
	const std::vector<Entry> mine = {
		{"basics.keys", "KEYS", "utilities", "POLY MIDI TO CV", []() -> std::unique_ptr<Module> { return std::make_unique<MidiPoly>(); }},
		{"basics.vco", "VCO", "oscillators", "POLY OSCILLATOR", makeBasicsVco},
		{"basics.vcf", "VCF", "filters", "POLY LADDER FILTER", makeBasicsVcf},
		{"basics.adsr", "ADSR", "envelopes", "POLY ENVELOPE", makeBasicsAdsr},
		{"basics.vca", "VCA", "amplifiers", "POLY AMP", makeBasicsVca},
		{"basics.cvout", "CV OUT", "utilities", "TO THE MPC'S CV OUTPUTS", []() -> std::unique_ptr<Module> { return std::make_unique<CvOut>(); }},
		// (SYS-100M's id, where it came from: saved patches hold it)
		{"sysm100.midi-cv", "MIDI-CV", "utilities", "MPC MIDI TO CV", []() -> std::unique_ptr<Module> { return std::make_unique<MidiCv>(); }},
		{"basics.tuner", "TUNER", "utilities", "NOTE AND CENTS OF A SIGNAL", []() -> std::unique_ptr<Module> { return std::make_unique<Tuner>(); }},
		{"basics.clock", "CLOCK", "utilities", "CLOCK IN TIME WITH THE MPC", []() -> std::unique_ptr<Module> { return std::make_unique<Clock>(); }},
		{"basics.cvnote", "CV-NOTE", "utilities", "CV TO MIDI NOTES", []() -> std::unique_ptr<Module> { return std::make_unique<CvNote>(); }},
		{"basics.cvcc", "CV-CC", "utilities", "CV TO MIDI CONTROLLERS", []() -> std::unique_ptr<Module> { return std::make_unique<CvCc>(); }},
		{"basics.quantizer", "QUANTIZER", "utilities", "PITCH TO THE NOTES OF A SCALE", []() -> std::unique_ptr<Module> { return std::make_unique<Quantizer>(); }},
	};
	r.insert(r.end(), mine.begin(), mine.end());
}

} // namespace cm
