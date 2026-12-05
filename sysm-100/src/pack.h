// What makes this plugin SYSM-100: identity, its modules and the patch a new instance holds.
#pragma once
#include <vector>

#include "cm/all.h"
#include "cm/patch.h"

namespace pack {

constexpr const char *kName = "SYSM-100", *kVendor = "sd88me", *kUid = "CnM1";
constexpr const char *kLog = "centum.log";
constexpr const char *kState = "centum1;"; // the extra state's first bytes (the plugin's working name: saved projects hold it)

inline Patch firstPatch() // a playable voice: MIDI-CV, the 110 and the 140, out through the bottom row
{
	Patch p;
	p.rack = {"MIDI-CV", "110", "140S"};
	p.set = {{1, "CUTOFF", 0.45}, {1, "RES", 0.35}, {1, "VCF MOD 2", 0.45}, {1, "VCA MOD 1", 0.9},
	         {2, "ENV-1 ATTACK", 0.0}, {2, "ENV-1 DECAY", 0.45}, {2, "ENV-1 SUSTAIN", 0.4}, {2, "ENV-1 RELEASE", 0.35}};
	p.cables = {{2, "ENV-1 OUT 1", 1, "VCF MOD IN 2"}, {1, "VCA OUT HIGH", kRow, "MONO"}};
	p.focusSlot = 1;
	p.focusBank = 1; // the filter
	return p;
}

} // namespace pack
