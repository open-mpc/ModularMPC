// BASICS EXTRA: more open-source modules from VCV's Fundamental (GPL-3.0-or-later), their code unchanged, hosted by core/src/cm/hosted.h
// (../../rack/*.cpp). Panels, names and layouts are ours. A pack that is downloaded, not built into the plugin.
#pragma once

#include "registry.h"

namespace cm {

std::unique_ptr<Module> makeExtraLfo();
std::unique_ptr<Module> makeExtraMixer();
std::unique_ptr<Module> makeExtraNoise();

inline void addBasicsExtra(std::vector<Entry> &r)
{
	const std::vector<Entry> mine = {
		{"basics.lfo", "POLY LFO", "modulators", "POLY LOW FREQUENCY OSC", makeExtraLfo},
		{"basics.mixer", "MIXER", "utilities,amplifiers", "FOUR CHANNEL VC MIXER", makeExtraMixer},
		{"basics.noise", "NOISE", "oscillators,modulators", "SIX COLOURS OF NOISE", makeExtraNoise},
	};
	r.insert(r.end(), mine.begin(), mine.end());
}

} // namespace cm
