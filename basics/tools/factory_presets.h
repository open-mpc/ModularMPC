// The factory bank (core/tools/gen_presets.cpp). Slots count from 0, R is the bottom row.
#pragma once

namespace {

Preset poly(const char *folder, const char *name, std::vector<Set> more)
{
	const pack::Patch f = pack::firstPatch();
	Preset p{folder, name, f.rack, f.set, f.cables};
	p.set.insert(p.set.end(), more.begin(), more.end());
	p.focusSlot = f.focusSlot;
	p.focusBank = 0;
	return p;
}

std::vector<Preset> bank()
{
	return {
		poly("", "Init", {}),
		poly("Keys", "Pluck", {{2, "CUTOFF", 0.3}, {3, "ATTACK", 0.0}, {3, "DECAY", 0.42}, {3, "SUSTAIN", 0.0}, {3, "RELEASE", 0.42}}),
		poly("Pad", "Slow Eight", {{0, "VOICES", 7}, {2, "CUTOFF", 0.4}, {2, "RES", 0.15}, {3, "ATTACK", 0.65}, {3, "DECAY", 0.7},
		                           {3, "SUSTAIN", 0.7}, {3, "RELEASE", 0.65}, {4, "LEVEL", 0.28}}),
	};
}

} // namespace
