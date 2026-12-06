// What makes this plugin GALENA-900: identity, its modules and the patch a new instance holds.
#pragma once
#include <vector>

#include "cm/all.h"
#include "cm/patch.h"

namespace pack {

constexpr const char *kName = "GALENA-900", *kVendor = "sd88me", *kUid = "GlN9";
constexpr const char *kLog = "galena.log";
constexpr const char *kState = "galena1;"; // the extra state's first bytes
constexpr const char *kLegacy[] = {""};    // (no saves from before module ids)

// The classic voice, patched as on the originals (nothing is wired inside): MIDI-CV, the 921, the 904A low-pass, an envelope
// for the filter and the amplifier, and the 902; out through the bottom row.
inline Patch firstPatch()
{
	Patch p;
	p.rack = {"MIDI-CV", "921", "904A", "911", "902"};
	p.set = {{1, "RANGE", 3}, {1, "FREQUENCY", 0.5}, {2, "RANGE", 1}, {2, "FIXED CONTROL VOLTAGE", 0.36}, {2, "REGENERATION", 0.25},
	         {3, "T1 ATTACK", 0.1}, {3, "T2 DECAY", 0.5}, {3, "E SUS", 0.6}, {3, "T3 RELEASE", 0.5}, {4, "RESPONSE", 0}};
	p.cables = {{0, "CV", 1, "FREQ IN 1"}, {0, "CV", 2, "CONTROL IN 1"}, {0, "GATE", 3, "TRIGGER IN"}, {1, "SAWTOOTH", 2, "SIGNAL IN"},
	            {3, "OUTPUT", 2, "CONTROL IN 2"}, {2, "LOW PASS OUT", 4, "SIGNAL IN 1"}, {3, "OUTPUT", 4, "CONTROL IN 1"}, {4, "OUTPUT", kRow, "L"}};
	p.focusSlot = 2;
	p.focusBank = 0;
	return p;
}

} // namespace pack
