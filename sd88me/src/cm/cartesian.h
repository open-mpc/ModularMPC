// CARTESIAN: a sequencer of sixteen steps laid out as a four by four grid. Each step has a pitch (a knob) and a gate (on or off). Two
// clocks walk the grid, X along the columns and Y along the rows; the step they stand on plays. A PATH can walk all sixteen from one clock instead.
// Pitches are moved to the nearest note of a scale. The step is read from the grid as the sequencer of the same layout (dBiz Bene,
// GPL-3.0) does, and the paths follow Matrix Sequencer (AGPL-3.0); see NOTICE.md. This is a new implementation: the code is ours.
// Differences from Bene: the Y clock goes by the Y DIR switch (Bene's uses X DIR), the direction and lock jacks are gates held high
// (Bene's toggle on a pulse), and the pad expander is left out (every step's button is a pad).
#pragma once

#include <algorithm>
#include <cmath>

#include "module.h"

namespace cm {

class Cartesian : public Module {
public:
	// Jack and control numbers are what saved patches hold: never reorder or remove, only append (sdk/docs/CONTRACT.md 2).
	enum { kXClk, kYClk, kXReset, kYReset, kRootCv, kScaleCv, kXDirIn, kXLockIn, kYDirIn, kYLockIn,
	       kPitch, kGate, kTrig, kRow0, kRow1, kRow2, kRow3, kCol0, kCol1, kCol2, kCol3,
	       kSeqCv, kQIn };   // SEQ CV: the step's voltage before the scale; Q IN: what PITCH quantizes (the SEQ CV when nothing is plugged)
	enum { cPitch0 = 0, cGate0 = 16, cRoot = 32, cScale, cRange, cOctave, cPath, cGateLen, cXDir, cYDir, cXLock, cYLock };
	static constexpr int kScales = 16;
	enum { kGrid, kRows, kRowsThenColumns, kSpiral, kPaths };

	// the notes of each scale, as semitones above the root (bit n: n semitones up); the same scales as BASICS' QUANTIZER
	static unsigned mask(int scale)
	{
		static const int steps[kScales][8] = {
			{0, 1, 2, 3, 4, 5, 6, 7},      // 0 chromatic: handled below
			{0, 2, 4, 5, 7, 9, 11, -1},    // major
			{0, 2, 3, 5, 7, 8, 10, -1},    // natural minor
			{0, 2, 3, 5, 7, 8, 11, -1},    // harmonic minor
			{0, 2, 3, 5, 7, 9, 11, -1},    // melodic minor
			{0, 2, 3, 5, 7, 9, 10, -1},    // dorian
			{0, 1, 3, 5, 7, 8, 10, -1},    // phrygian
			{0, 2, 4, 6, 7, 9, 11, -1},    // lydian
			{0, 2, 4, 5, 7, 9, 10, -1},    // mixolydian
			{0, 1, 3, 5, 6, 8, 10, -1},    // locrian
			{0, 2, 4, 7, 9, -1, -1, -1},   // major pentatonic
			{0, 3, 5, 7, 10, -1, -1, -1},  // minor pentatonic
			{0, 3, 5, 6, 7, 10, -1, -1},   // blues
			{0, 2, 4, 6, 8, 10, -1, -1},   // whole tone
			{0, 2, 3, 5, 6, 8, 9, 11},     // diminished (whole, half)
			{0, 7, -1, -1, -1, -1, -1, -1} // root and fifth
		};
		scale = std::clamp(scale, 0, kScales - 1);
		if (scale == 0) return 0xFFFu;
		unsigned m = 0;
		for (int s : steps[scale])
			if (s >= 0) m |= 1u << s;
		return m;
	}

	// the cells of a path, in order: x + 4 y. A path of 32 is two passes (along the rows, then down the columns).
	static int pathLength(int path) { return path == kRowsThenColumns ? 32 : 16; }
	static int pathCell(int path, int n)
	{
		static const int spiral[16] = {0, 1, 2, 3, 7, 11, 15, 14, 13, 12, 8, 4, 5, 6, 10, 9};
		if (path == kSpiral) return spiral[n & 15];
		if (path == kRowsThenColumns && n >= 16) return (n & 3) * 4 + ((n & 15) >> 2);   // down a column, then the next
		return n & 15;
	}

	Cartesian()
	{
		addIn("X CLK");
		addIn("Y CLK");
		addIn("X RESET");
		addIn("Y RESET");
		addIn("ROOT CV");
		addIn("SCALE CV");
		addIn("X DIR IN");
		addIn("X LOCK IN");
		addIn("Y DIR IN");
		addIn("Y LOCK IN");
		addOut("PITCH");
		addOut("GATE");
		addOut("TRIG");
		for (const char *n : {"ROW 1", "ROW 2", "ROW 3", "ROW 4"}) addOut(n);
		for (const char *n : {"COL 1", "COL 2", "COL 3", "COL 4"}) addOut(n);
		addOut("SEQ CV");
		addIn("Q IN");
		static const char *const pitch[16] = {"PITCH 1", "PITCH 2", "PITCH 3", "PITCH 4", "PITCH 5", "PITCH 6", "PITCH 7", "PITCH 8",
		                                      "PITCH 9", "PITCH 10", "PITCH 11", "PITCH 12", "PITCH 13", "PITCH 14", "PITCH 15", "PITCH 16"};
		static const char *const gate[16] = {"GATE 1", "GATE 2", "GATE 3", "GATE 4", "GATE 5", "GATE 6", "GATE 7", "GATE 8",
		                                     "GATE 9", "GATE 10", "GATE 11", "GATE 12", "GATE 13", "GATE 14", "GATE 15", "GATE 16"};
		for (int i = 0; i < 16; ++i) addControl(pitch[i], 0.25 + 0.5 * ((i * 5) % 8) / 8.0);   // a tune to begin with
		for (int i = 0; i < 16; ++i) addControl(gate[i], 1, 2);
		addControl("ROOT", 0, 12);
		addControl("SCALE", 1, kScales);   // major
		addControl("RANGE", 1, 5);         // 1 .. 5 octaves from the knob's lowest to its highest
		addControl("OCTAVE", 2, 5);        // -2 .. +2
		addControl("PATH", 0, kPaths);
		addControl("GATE LEN", 0, 5);      // full, 75, 50, 25, 10 per cent of a step
		addControl("X DIR", 0, 2);
		addControl("Y DIR", 0, 2);
		addControl("X LOCK", 0, 2);
		addControl("Y LOCK", 0, 2);
		keepControls({"PATH", "GATE LEN", "X DIR", "Y DIR", "X LOCK", "Y LOCK", "ROOT", "SCALE", "RANGE", "OCTAVE"});
		addLamps({"STEP 1", "STEP 2", "STEP 3", "STEP 4", "STEP 5", "STEP 6", "STEP 7", "STEP 8",
		          "STEP 9", "STEP 10", "STEP 11", "STEP 12", "STEP 13", "STEP 14", "STEP 15", "STEP 16"});
	}
	const char *type() const override { return "CARTESIAN"; }
	int oversample() const override { return 0; }

	void prepare(double fs) override
	{
		fs_ = fs;
		trig_ = std::max(1, (int)std::lround(0.005 * fs));
		x_ = y_ = 0;
		walk_ = 0;
		since_ = period_ = 0;
		trigLeft_ = 0;
		gateOpen_ = false;
		sig_ = -1;
		for (bool &b : high_) b = false;
		for (Jack &j : jacks) j.channels = 1;
	}

	void tick(const Bus &) override
	{
		const bool xr = edge(kXClk), yr = edge(kYClk);
		const bool xrs = edge(kXReset), yrs = edge(kYReset);
		const int path = std::clamp((int)std::lround(c(cPath)), 0, kPaths - 1);
		const bool xdir = flag(cXDir, kXDirIn), ydir = flag(cYDir, kYDirIn);
		const bool xlock = flag(cXLock, kXLockIn), ylock = flag(cYLock, kYLockIn);
		++since_;
		bool stepped = false;
		if (xrs || yrs) {
			if (xrs) x_ = 0;
			if (yrs) y_ = 0;
			if (path != kGrid) walk_ = 0, x_ = y_ = 0;
		} else if (path == kGrid) {
			if (xr) { stepX(xdir ? -1 : 1, xlock); stepped = true; }
			if (yr) { stepY(ydir ? -1 : 1, ylock); stepped = true; }
		} else if (xr || yr) {                      // a path: either clock is the next step
			if (path != lastPath_) walk_ = find(path, x_ + 4 * y_);
			const int n = pathLength(path);
			walk_ = ((walk_ + (xdir ? -1 : 1)) % n + n) % n;
			const int cell = pathCell(path, walk_);
			x_ = cell & 3;
			y_ = cell >> 2;
			stepped = true;
		}
		lastPath_ = path;
		if (stepped) { period_ = since_; since_ = 0; }

		const int cell = x_ + 4 * y_;
		const bool on = c(cGate0 + cell) > 0.5;
		if (stepped && on) { trigLeft_ = trig_; gateOpen_ = true; }
		if (stepped && !on) gateOpen_ = false;
		const double frac[5] = {1.0, 0.75, 0.5, 0.25, 0.10};
		const int len = std::clamp((int)std::lround(c(cGateLen)), 0, 4);
		if (len > 0 && gateOpen_ && period_ > 0 && since_ >= frac[len] * period_) gateOpen_ = false;

		// the notes: worked out again only when a knob or the scale changes (every sample would be most of the module's cost)
		const int scale = (((int)std::lround(c(cScale)) + (jacks[kScaleCv].plugged ? (int)std::lround(jacks[kScaleCv].readVoice(0, 0)) : 0)) % kScales + kScales) % kScales;
		const int root = (((int)std::lround(c(cRoot)) + (jacks[kRootCv].plugged ? (int)std::lround(jacks[kRootCv].readVoice(0, 0) * 12.0) : 0)) % 12 + 12) % 12;
		const int octave = std::clamp((int)std::lround(c(cOctave)), 0, 4) - 2;
		const int range = std::clamp((int)std::lround(c(cRange)), 0, 4) + 1;
		const int sig = ((scale * 12 + root) * 5 + octave + 2) * 5 + range;
		bool again = sig != sig_;
		for (int i = 0; i < 16; ++i) again = again || c(cPitch0 + i) != knob_[i];
		if (again) {
			sig_ = sig;
			if (scale != tabled_) table(scale);
			for (int i = 0; i < 16; ++i) { knob_[i] = c(cPitch0 + i); notes_[i] = pitch(knob_[i], range, root, octave); raw_[i] = (std::clamp(knob_[i], 0.0, 1.0) * range * 12.0 + root + 12 * octave) / 12.0; }
		}
		auto note = [&](int step) { return notes_[step]; };
		jacks[kSeqCv].setVoltage(0, raw_[cell]);
		jacks[kPitch].setVoltage(0, jacks[kQIn].plugged ? quantize(jacks[kQIn].readVoice(0, 0), root) : note(cell));
		jacks[kGate].setVoltage(0, gateOpen_ ? 10.0 : 0.0);
		jacks[kTrig].setVoltage(0, trigLeft_ > 0 ? 10.0 : 0.0);
		if (trigLeft_ > 0) --trigLeft_;
		for (int i = 0; i < 4; ++i) {
			jacks[kRow0 + i].setVoltage(0, note(y_ * 4 + i));   // the pitches of the row now playing, and of the column
			jacks[kCol0 + i].setVoltage(0, note(i * 4 + x_));
		}
		lit_ = 1u << cell;
	}
	unsigned lamps() const override { return lit_; }
	int cellNow() const { return x_ + 4 * y_; }

private:
	bool edge(int j)
	{
		const Jack &in = jacks[j];
		if (!in.plugged) { high_[j] = false; return false; }
		const double v = in.readVoice(0, 0);
		const bool was = high_[j];
		high_[j] = v > (was ? 0.7 : 1.5);
		return high_[j] && !was;
	}
	bool flag(int control, int jack) const
	{
		const bool sw = c(control) > 0.5;
		const bool cv = jacks[jack].plugged && jacks[jack].readVoice(0, 0) > 1.5;
		return sw != cv;
	}
	void stepX(int d, bool lock)
	{
		x_ += d;
		if (x_ > 3 || x_ < 0) {
			x_ = d > 0 ? 0 : 3;
			if (!lock) y_ = (y_ + d + 4) % 4;
		}
	}
	void stepY(int d, bool lock)
	{
		y_ += d;
		if (y_ > 3 || y_ < 0) {
			y_ = d > 0 ? 0 : 3;
			if (!lock) x_ = (x_ + d + 4) % 4;
		}
	}
	static int find(int path, int cell)
	{
		for (int n = 0; n < pathLength(path); ++n)
			if (pathCell(path, n) == cell) return n;
		return 0;
	}
	// For each note of the octave, how far down and how far up the nearest note of the scale is (worked out when the scale changes).
	void table(int scale)
	{
		const unsigned m = mask(scale);
		for (int pc = 0; pc < 12; ++pc) {
			int d = 0, u = 0;
			while (!(m >> ((pc - d + 12) % 12) & 1u)) ++d;
			while (!(m >> ((pc + u) % 12) & 1u)) ++u;
			back_[pc] = d; fwd_[pc] = u;
		}
		tabled_ = scale;
	}
	// a knob (0..1) as a volt: that many octaves up from the lowest note, moved to the nearest note of the scale above the root (a tie goes down)
	double pitch(double knob, int range, int root, int octave) const
	{
		const double s = std::clamp(knob, 0.0, 1.0) * range * 12.0;   // semitones above the root
		const int n = (int)s;
		const int lo = n - back_[n % 12], hi = n + 1 + fwd_[(n + 1) % 12];
		const int best = (s - lo <= hi - s + 1e-9) ? lo : hi;
		return (best + root + 12 * octave) / 12.0;
	}

	// a volt moved to the nearest note of the scale above the root (a tie goes down): the same rule as the steps' knobs
	double quantize(double volt, int root) const
	{
		const double s = std::clamp(volt, -10.0, 10.0) * 12.0 - root;       // semitones above the root
		const int n = (int)std::floor(s);
		auto pc = [](int k) { return ((k % 12) + 12) % 12; };
		const int lo = n - back_[pc(n)], hi = n + 1 + fwd_[pc(n + 1)];
		const int best = (s - lo <= hi - s + 1e-9) ? lo : hi;
		return (best + root) / 12.0;
	}

	double fs_ = 48000;
	int trig_ = 240, x_ = 0, y_ = 0, walk_ = 0, lastPath_ = 0, since_ = 0, period_ = 0, trigLeft_ = 0;
	bool gateOpen_ = false, high_[kCol3 + 1] = {};
	unsigned lit_ = 1;
	int sig_ = -1, tabled_ = -1, back_[12] = {}, fwd_[12] = {};
	double knob_[16] = {}, notes_[16] = {}, raw_[16] = {};
};

} // namespace cm
