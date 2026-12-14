// The factory bank (core/tools/gen_presets.cpp). Slots count from 0, R is the bottom row. No published patch sheets with settings
// were found, so these are our own, from the usual 200 Series ways of working: the lopass gate struck by an envelope, the 259's
// timbre and modulation oscillator, and patches that play themselves from cycling envelopes and random voltages.
// Pitch: MIDI-CV's CV is 0 V at C4, where the 258 and 259 pitch knobs sit by default; an octave down is -1/12 (258), -1/8 (259).
// Envelope times: 281 0.15 about 5 ms, 0.333 30 ms, 0.667 0.3 s, 1 10 s.
#pragma once
#include <string>

namespace {

constexpr double k258C4 = 0.4753, k258Oct = 1.0 / 12.0; // the 258's knob at C4, and an octave of it
constexpr double k259C4 = 0.40625, k259Oct = 0.125;     // the 259's

// MIDI-CV (0), 259 (1), 281 (2), 292 (3): the 259 follows the keyboard, envelope A follows the gate and opens gate 1
Preset voice259(const char *folder, const char *name, std::vector<Set> set, std::vector<Patch> more = {})
{
	Preset p{folder, name, {"MIDI-CV", "259 COMPLEX OSC", "281 QUAD FUNCTION", "292 LOPASS GATE"}, {}, {}};
	p.set = {{2, "A MODE", 0}, {2, "A ATTACK", 0.15}, {2, "A DECAY", 0.55}};
	p.set.insert(p.set.end(), set.begin(), set.end());
	p.cables = {{0, "GATE", 2, "A TRIG"}, {2, "A OUT", 3, "CV 1"}, {1, "FINAL", 3, "IN 1"}, {3, "OUT 1", R, "L"}};
	p.cables.insert(p.cables.end(), more.begin(), more.end());
	p.focusSlot = 1;
	return p;
}

std::vector<Preset> bank()
{
	std::vector<Preset> b;
	b.push_back(voice259("Keys", "First Voice", {{1, "TIMBRE", 0.3}}));

	// ---- bass
	b.push_back(voice259("Bass", "Folded Bass", {{1, "PITCH", k259C4 - k259Oct}, {1, "TIMBRE", 0.3}, {1, "ORDER", 0.15}, {1, "TIMBRE CV AMT", 0.8},
	                                              {2, "A DECAY", 0.6}, {2, "B MODE", 1}, {2, "B DECAY", 0.55}},
	                     {{0, "GATE", 2, "B TRIG"}, {2, "B OUT", 1, "TIMBRE CV"}}));
	b.push_back(voice259("Bass", "Rubber", {{1, "PITCH", k259C4 - k259Oct}, {1, "TIMBRE", 0.55}, {1, "SYMMETRY", 0.7}, {2, "A MODE", 1},
	                                        {2, "A DECAY", 0.62}, {3, "1 MODE", 2}}));

	// ---- plucks, strikes and bells
	b.push_back(voice259("Pluck", "Bongo", {{1, "TIMBRE", 0.2}, {1, "TIMBRE CV AMT", 0.75}, {2, "A MODE", 1}, {2, "A ATTACK", 0.0}, {2, "A DECAY", 0.45}},
	                     {{2, "A OUT", 1, "TIMBRE CV"}}));
	b.push_back(voice259("Pluck", "FM Bell", {{1, "M RANGE", 1}, {1, "M FREQ", k259C4 + 0.1857}, {1, "PITCH MOD", 1}, {1, "MOD INDEX", 0.45},
	                                          {1, "INDEX CV AMT", 0.75}, {1, "TIMBRE", 0.05}, {2, "A MODE", 1}, {2, "A ATTACK", 0.0}, {2, "A DECAY", 0.78}},
	                     {{0, "CV", 1, "M KEY IN"}, {2, "A OUT", 1, "INDEX CV"}}));
	b.push_back(voice259("Pluck", "Struck Metal", {{1, "M RANGE", 1}, {1, "M FREQ", k259C4 + 0.1010}, {1, "AMPL MOD", 1}, {1, "MOD INDEX", 0.8},
	                                               {1, "ORDER", 0.5}, {1, "TIMBRE", 0.4}, {2, "A MODE", 1}, {2, "A ATTACK", 0.0}, {2, "A DECAY", 0.72}},
	                     {{0, "CV", 1, "M KEY IN"}}));

	// ---- leads
	b.push_back(voice259("Lead", "Wobble Fold", {{1, "M FREQ", 0.55}, {1, "M RANGE", 0}, {1, "TIMBRE MOD", 1}, {1, "MOD INDEX", 0.55},
	                                             {1, "TIMBRE", 0.55}, {1, "ORDER", 0.3}, {2, "A DECAY", 0.55}}));
	{ // two 258 oscillators a few cents apart, one gate each, mixed by the 292
		Preset p{"Lead", "Twin 258", {"MIDI-CV", "258 DUAL OSC", "281 QUAD FUNCTION", "292 LOPASS GATE"}, {}, {}};
		p.set = {{1, "1 SHAPE", 0.85}, {1, "2 SHAPE", 0.7}, {1, "2 FINE", 0.53}, {2, "A MODE", 0}, {2, "A ATTACK", 0.3}, {2, "A DECAY", 0.6}};
		p.cables = {{0, "GATE", 2, "A TRIG"}, {2, "A OUT", 3, "CV 1"}, {2, "A OUT", 3, "CV 2"}, {1, "1 OUT", 3, "IN 1"}, {1, "2 OUT", 3, "IN 2"},
		            {3, "ALL OUT", R, "L"}};
		p.focusSlot = 1;
		b.push_back(p);
	}

	// ---- keys and pads
	{ // four voices: the 258 through the lopass gate, one envelope a voice
		Preset p{"Pad", "Soft Four", {"KEYS", "258 DUAL OSC", "281 QUAD FUNCTION", "292 LOPASS GATE"}, {}, {}};
		p.set = {{0, "VOICES", 3}, {1, "1 SHAPE", 0.45}, {2, "A MODE", 0}, {2, "A ATTACK", 0.72}, {2, "A DECAY", 0.8}, {3, "1 MODE", 2}};
		p.cables = {{0, "CV", 1, "1 KEY IN"}, {0, "GATE", 2, "A TRIG"}, {2, "A OUT", 3, "CV 1"}, {1, "1 OUT", 3, "IN 1"}, {3, "OUT 1", R, "L"}};
		p.focusSlot = 2;
		p.level = 1.0;
		b.push_back(p);
	}
	{ // a sawtooth through both bandpass filters, their centres apart like a vowel's formants; envelope 1 of the 284 moves them
		Preset p{"Keys", "Two Formants", {"MIDI-CV", "258 DUAL OSC", "291 DUAL FILTER", "284 QUAD ENVELOPE", "292 LOPASS GATE"}, {}, {}};
		p.set = {{1, "1 SHAPE", 1.0}, {2, "1 CENTER FREQ", 0.46}, {2, "2 CENTER FREQ", 0.66}, {2, "1 BANDWIDTH", 0.3}, {2, "2 BANDWIDTH", 0.3},
		         {2, "1 Q", 0.6}, {2, "2 Q", 0.6}, {2, "1 CF CV AMT", 0.6}, {2, "2 CF CV AMT", 0.45},
		         {3, "1 ATTACK", 0.45}, {3, "1 DECAY", 0.6}, {3, "2 ATTACK", 0.2}, {3, "2 DECAY", 0.55}};
		p.cables = {{0, "GATE", 3, "1 PULSE IN"}, {0, "GATE", 3, "2 PULSE IN"}, {1, "1 OUT", 2, "1 SIGNAL"}, {1, "1 OUT", 2, "2 SIGNAL"},
		            {3, "1 OUT", 2, "1 CF CV"}, {3, "1 OUT", 2, "2 CF CV"}, {2, "1 OUT", 4, "IN 1"}, {2, "2 OUT", 4, "IN 2"},
		            {3, "2 OUT", 4, "CV 1"}, {3, "2 OUT", 4, "CV 2"}, {4, "ALL OUT", R, "L"}};
		p.focusSlot = 2;
		b.push_back(p);
	}

	// ---- percussion: the 266's noise struck through two gates, a low one and a short bright one
	{
		Preset p{"Perc", "Noise Hits", {"MIDI-CV", "266 UNCERTAINTY", "281 QUAD FUNCTION", "292 LOPASS GATE"}, {}, {}};
		p.set = {{2, "A ATTACK", 0.0}, {2, "A DECAY", 0.55}, {2, "B ATTACK", 0.0}, {2, "B DECAY", 0.36}, {3, "1 MODE", 2}, {3, "2 MODE", 1}};
		p.cables = {{0, "GATE", 2, "A TRIG"}, {0, "GATE", 2, "B TRIG"}, {1, "NOISE -3", 3, "IN 1"}, {1, "NOISE +3", 3, "IN 2"},
		            {2, "A OUT", 3, "CV 1"}, {2, "B OUT", 3, "CV 2"}, {3, "ALL OUT", R, "L"}};
		p.focusSlot = 2;
		b.push_back(p);
	}

	// ---- patches that play themselves
	{ // after the "Krell" idea: an envelope that restarts itself; each time round, new random voltages set the pitch, colour and length
		Preset p{"Self Playing", "Krell", {"281 QUAD FUNCTION", "266 UNCERTAINTY", "259 COMPLEX OSC", "292 LOPASS GATE"}, {}, {}};
		p.set = {{0, "A MODE", 2}, {0, "A ATTACK", 0.45}, {0, "A DECAY", 0.7}, {1, "QUANTIZE", 0.9}, {2, "PITCH", k259C4 - k259Oct},
		         {2, "PITCH CV AMT", 0.62}, {2, "TIMBRE CV AMT", 0.7}, {2, "TIMBRE", 0.15}, {2, "M RANGE", 0}, {2, "M FREQ", 0.5}};
		p.cables = {{0, "A PULSE", 1, "QUANT PULSE"}, {0, "A PULSE", 1, "STORED PULSE"}, {1, "2N OUT", 2, "PITCH CV"},
		            {1, "EVEN OUT", 2, "TIMBRE CV"}, {1, "FRV 1", 0, "A DECAY CV"}, {2, "FINAL", 3, "IN 1"}, {0, "A OUT", 3, "CV 1"},
		            {3, "OUT 1", R, "L"}};
		p.focusSlot = 0;
		p.free = true;
		b.push_back(p);
	}
	{ // two cycling envelopes at different speeds strike two tuned gates, placed left and right by the 207
		Preset p{"Self Playing", "Two Drips", {"281 QUAD FUNCTION", "266 UNCERTAINTY", "258 DUAL OSC", "292 LOPASS GATE", "207 MIXER"}, {}, {}};
		p.set = {{0, "A MODE", 2}, {0, "A ATTACK", 0.0}, {0, "A DECAY", 0.68}, {0, "C MODE", 2}, {0, "C ATTACK", 0.0}, {0, "C DECAY", 0.76},
		         {2, "1 FREQ", k258C4 + k258Oct}, {2, "2 FREQ", k258C4}, {2, "1 CV AMT", 0.6}, {2, "2 CV AMT", 0.6},
		         {4, "B LEVEL", 0.75}, {4, "C LEVEL", 0.75}, {4, "B PAN", 0.2}, {4, "C PAN", 0.8}};
		p.cables = {{0, "A PULSE", 1, "STORED PULSE"}, {0, "C PULSE", 1, "QUANT PULSE"}, {1, "EVEN OUT", 2, "1 CV"}, {1, "2N OUT", 2, "2 CV"},
		            {2, "1 OUT", 3, "IN 1"}, {2, "2 OUT", 3, "IN 2"}, {0, "A OUT", 3, "CV 1"}, {0, "C OUT", 3, "CV 2"},
		            {3, "OUT 1", 4, "IN B"}, {3, "OUT 2", 4, "IN C"}, {4, "L OUT", R, "L"}, {4, "R OUT", R, "R"}};
		p.focusSlot = 0;
		p.free = true;
		b.push_back(p);
	}
	{ // a drone: two 258s through the 291, its two bands slowly swept by envelopes cycling at different rates
		Preset p{"Self Playing", "Slow Tide", {"281 QUAD FUNCTION", "258 DUAL OSC", "291 DUAL FILTER", "205 MATRIX MIXER"}, {}, {}};
		p.set = {{0, "A MODE", 2}, {0, "A ATTACK", 0.93}, {0, "A DECAY", 0.95}, {0, "C MODE", 2}, {0, "C ATTACK", 0.97}, {0, "C DECAY", 0.9},
		         {1, "1 FREQ", k258C4 - 2 * k258Oct}, {1, "2 FREQ", k258C4 - 2 * k258Oct}, {1, "2 FINE", 0.52}, {1, "1 SHAPE", 0.8}, {1, "2 SHAPE", 0.5},
		         {2, "1 CENTER FREQ", 0.3}, {2, "2 CENTER FREQ", 0.45}, {2, "1 CF CV AMT", 0.62}, {2, "2 CF CV AMT", 0.6},
		         {2, "1 BANDWIDTH", 0.45}, {2, "2 BANDWIDTH", 0.4}, {3, "1>A", 1.0}, {3, "2>B", 1.0}};
		p.cables = {{1, "1 OUT", 2, "1 SIGNAL"}, {1, "2 OUT", 2, "2 SIGNAL"}, {0, "A OUT", 2, "1 CF CV"}, {0, "C OUT", 2, "2 CF CV"},
		            {2, "1 OUT", 3, "IN 1"}, {2, "2 OUT", 3, "IN 2"}, {3, "OUT A", R, "L"}, {3, "OUT B", R, "R"}};
		p.focusSlot = 2;
		p.free = true;
		b.push_back(p);
	}
	// a preset holds every control, so the keyboard's 0 V has to be set here to C4 (the rack does it only when a module is put in)
	for (Preset &p : b)
		if (std::string(p.rack[0]) == "MIDI-CV" || std::string(p.rack[0]) == "KEYS")
			p.set.push_back({0, "REFERENCE", 1});
	return b;
}

} // namespace
