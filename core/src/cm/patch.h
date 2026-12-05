// A patch written by module and jack names (a pack's first patch, its factory presets).
#pragma once
#include <vector>

namespace pack {

constexpr int kRow = -1; // the bottom row, in a wire

struct Set { int slot; const char *control; double value; }; // engine values: sliders 0..1, switches their position
struct Wire { int a; const char *ja; int b; const char *jb; };
struct Patch {
	std::vector<const char *> rack; // modules from slot 0 on
	std::vector<Set> set;
	std::vector<Wire> cables;
	int focusSlot = 1, focusBank = 0;
};

} // namespace pack
