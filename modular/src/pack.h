// What makes this plugin ModularMPC: identity, every pack's modules and the patch a new instance holds.
#pragma once
#define PACK_PITCH_C4 1   // this rack mixes families: its keyboards start with 0 V at C4, as the open-source modules and Rack do
#include <vector>

#include "cm/all.h"
#include "cm/patch.h"

namespace pack {

constexpr const char *kName = "ModularMPC", *kVendor = "OpenMPC", *kUid = "MMPC";
constexpr const char *kLog = "modularmpc.log";
constexpr const char *kState = "modmpc1;"; // the extra state's first bytes
constexpr const char *kLegacy[] = {""};    // (no saves from before module ids)

inline Patch firstPatch() // a six-voice synth of BASICS modules: KEYS, VCO, VCF, ADSR, VCA, out through the bottom row
{
	Patch p;
	p.rack = {"KEYS", "VCO", "VCF", "ADSR", "VCA"};
	p.set = {{2, "CUTOFF", 0.42}, {2, "RES", 0.3}, {2, "FREQ CV", 0.75}, {3, "ATTACK", 0.1}, {3, "DECAY", 0.55}, {3, "SUSTAIN", 0.45},
	         {3, "RELEASE", 0.45}, {4, "LEVEL", 0.35}};
	p.cables = {{0, "CV", 1, "V/OCT"}, {0, "GATE", 3, "GATE"}, {1, "SAW", 2, "IN"}, {3, "ENV", 2, "FREQ IN"}, {2, "LPF", 4, "IN"},
	            {3, "ENV", 4, "CV"}, {4, "OUT", kRow, "L"}};
	p.focusSlot = 2;
	p.focusBank = 0;
	return p;
}

} // namespace pack
