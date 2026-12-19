// SD88ME's factory presets (core/tools/gen_presets.cpp). Slots count from 0, R is the bottom row. They name their modules by type and
// load once the packs are installed.
#pragma once

namespace {

std::vector<Preset> bank()
{
	std::vector<Preset> b;
	// CLOCK (0) -> CARTESIAN (1) -> a plain voice, VCO (2) -> VCF (3) -> VCA (5) with ADSR (4): it plays itself from the host's transport. PATH ROWS walks all
	// sixteen steps from the one clock; the scale is a minor pentatonic, an octave down; four steps are rests.
	Preset p{"", "Cartesian Test", {"CLOCK", "CARTESIAN", "VCO", "VCF", "ADSR", "VCA"}, {}, {}};
	p.set = {{0, "RATE", 4}, {0, "SYNC", 0},
	         {1, "PATH", 1}, {1, "SCALE", 11}, {1, "ROOT", 0}, {1, "RANGE", 1}, {1, "OCTAVE", 1}, {1, "GATE LEN", 2},
	         {1, "GATE 4", 0}, {1, "GATE 7", 0}, {1, "GATE 12", 0}, {1, "GATE 15", 0},
	         {3, "CUTOFF", 0.35}, {3, "RES", 0.35}, {3, "FREQ CV", 0.75},
	         {4, "ATTACK", 0.0}, {4, "DECAY", 0.4}, {4, "SUSTAIN", 0.0}, {4, "RELEASE", 0.3}, {5, "LEVEL", 0.5}};
	p.cables = {{0, "CLOCK", 1, "X CLK"}, {1, "PITCH", 2, "V/OCT"}, {1, "GATE", 4, "GATE"}, {2, "SAW", 3, "IN"}, {4, "ENV", 3, "FREQ IN"},
	            {3, "LPF", 5, "IN"}, {4, "ENV", 5, "CV"}, {5, "OUT", R, "L"}};
	p.focusSlot = 1;
	p.free = true;
	p.needsHost = true;                // (its CLOCK follows the host's transport)
	b.push_back(p);
	return b;
}

} // namespace
