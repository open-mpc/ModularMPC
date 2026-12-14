// 200 SERIES: one entry each, in the order of the menu (append only). The id is what saved patches hold and never changes.
#pragma once

#include <memory>
#include <vector>

#include "complexosc.h"
#include "envelope.h"
#include "filter.h"
#include "functiongen.h"
#include "gate.h"
#include "matrix.h"
#include "mixer.h"
#include "oscillator.h"
#include "registry.h"
#include "uncertainty.h"

namespace cm {

inline void add200series(std::vector<Entry> &r)
{
	const std::vector<Entry> mine = {
		{"200series.matrix", "205 MATRIX MIXER", "utilities,amplifiers", "5 IN 4 OUT MATRIX MIXER", []() -> std::unique_ptr<Module> { return std::make_unique<Matrix>(); }},
		{"200series.mixer", "207 MIXER", "utilities,amplifiers", "6 CH STEREO MIXER", []() -> std::unique_ptr<Module> { return std::make_unique<Mixer>(); }},
		{"200series.lpg", "292 LOPASS GATE", "filters,amplifiers", "4 LOPASS GATES AND A MIX", []() -> std::unique_ptr<Module> { return std::make_unique<Gate292>(); }},
		{"200series.quadfg", "281 QUAD FUNCTION", "envelopes,modulators", "4 ATTACK DECAY GENERATORS", []() -> std::unique_ptr<Module> { return std::make_unique<FunctionGen281>(); }},
		{"200series.complexosc", "259 COMPLEX OSC", "oscillators", "TWO OSCILLATORS AND A FOLDER", []() -> std::unique_ptr<Module> { return std::make_unique<ComplexOsc259>(); }},
		{"200series.uncertainty", "266 UNCERTAINTY", "modulators,utilities", "NOISE AND RANDOM VOLTAGES", []() -> std::unique_ptr<Module> { return std::make_unique<Uncertainty266>(); }},
		{"200series.envelope", "284 QUAD ENVELOPE", "envelopes,modulators", "4 VOLTAGE ENVELOPES", []() -> std::unique_ptr<Module> { return std::make_unique<Envelope284>(); }},
		{"200series.filter", "291 DUAL FILTER", "filters", "TWO BANDPASS FILTERS", []() -> std::unique_ptr<Module> { return std::make_unique<Filter291>(); }},
		{"200series.oscillator", "258 DUAL OSC", "oscillators", "SINE TO SAW AND SQUARE", []() -> std::unique_ptr<Module> { return std::make_unique<Oscillator258>(); }},
	};
	r.insert(r.end(), mine.begin(), mine.end());
}

} // namespace cm
