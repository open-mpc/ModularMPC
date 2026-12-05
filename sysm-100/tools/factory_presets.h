// The factory bank (tools/gen_presets.cpp). Slots count from 0, R is the bottom row. Normals do the rest: a 110's VCO feeds its VCF,
// the VCF its VCA, the keyboard's CV its VCO and VCF; a cable into VCF MOD IN 2 also reaches VCA MOD IN 1.
// 140 switches: ENV GATE 0 GATE+TRIG, 1 GATE, 2 EXT; FREQ RANGE 0 L, 1 M, 2 H; WAVEFORM 0 sine, 1 triangle, 2 square, 3 up, 4 down.
// 110 / 112: WAVE 0 triangle, 1 saw, 2 pulse; RANGE 0 32' .. 4 2'.
#pragma once

#include <cmath>

namespace {

// 182: the step slider that gives v volts on the low range (m182.h level())
double step(double volts)
{
	const double line = 10.0 * 120e3 / 82e3, gain = 82e3 * 39e3 / 121e3;
	double lo = 0, hi = 1;
	for (int i = 0; i < 40; ++i) {
		const double a = 0.5 * (lo + hi), v = line * a / (120e3 + a * (1 - a) * 50e3) * gain;
		(v < volts ? lo : hi) = a;
	}
	return 0.5 * (lo + hi);
}
double semi(int s) { return step(s / 12.0); }

// the usual voice: MIDI-CV (0), 110 (1), 140 (2); ENV-1 on the filter and the amplifier
Preset voice(const char *folder, const char *name, std::vector<Set> set, std::vector<Patch> more = {})
{
	Preset p{folder, name, {"MIDI-CV", "110", "140S"}, {}, {{2, "ENV-1 OUT 1", 1, "VCF MOD IN 2"}, {1, "VCA OUT HIGH", R, "MONO"}}};
	p.set = {{1, "CUTOFF", 0.45}, {1, "RES", 0.35}, {1, "VCF MOD 2", 0.45}, {1, "VCA MOD 1", 0.9},
	         {2, "ENV-1 ATTACK", 0.0}, {2, "ENV-1 DECAY", 0.45}, {2, "ENV-1 SUSTAIN", 0.4}, {2, "ENV-1 RELEASE", 0.35}};
	p.set.insert(p.set.end(), set.begin(), set.end());
	p.cables.insert(p.cables.end(), more.begin(), more.end());
	p.focusSlot = 1;
	p.focusBank = 1;
	return p;
}

std::vector<Preset> bank()
{
	std::vector<Preset> b;
	b.push_back(voice("", "Init", {}));

	// ---- init patches: the usual layouts, ready to be turned into something
	{
		// MIDI-CV (0), 112 (1), 121 (2), 130 (3), 140 (4): two VCOs, a filter, an amplifier, ENV-1 on the filter, ENV-2 on the VCA
		Preset p{"Init", "Dual VCO Dual ADSR", {"MIDI-CV", "112", "121S", "130S", "140"},
		         {{1, "B PITCH", 0.505}, {1, "B MOD 1", 1}, {2, "A SIG 1", 0.75}, {2, "A SIG 2", 0.75}, {2, "A CUTOFF", 0.45}, {2, "A RES", 0.2},
		          {2, "A MOD 2", 0.4}, {3, "A MOD 1", 0.85},
		          {4, "ENV-1 ATTACK", 0.0}, {4, "ENV-1 DECAY", 0.45}, {4, "ENV-1 SUSTAIN", 0.4}, {4, "ENV-1 RELEASE", 0.35},
		          {4, "ENV-2 ATTACK", 0.0}, {4, "ENV-2 DECAY", 0.5}, {4, "ENV-2 SUSTAIN", 0.85}, {4, "ENV-2 RELEASE", 0.35}},
		         {{1, "A VCO OUT 1", 2, "A SIG IN 1"}, {1, "B VCO OUT 1", 2, "A SIG IN 2"}, {4, "ENV-1 OUT 1", 2, "A MOD IN 2"},
		          {2, "A VCF OUT 1", 3, "A SIG IN 1"}, {4, "ENV-2 OUT 1", 3, "A MOD IN 1"}, {3, "A VCA OUT HIGH", R, "MONO"}}};
		p.focusSlot = 2;
		b.push_back(p);
	}
	{
		// MIDI-CV (0), 112 (1), 110 (2), 121 (3), 130 (4), 140 (5): the 112's pair and the 110's VCO an octave down
		Preset p{"Init", "Triple VCO", {"MIDI-CV", "112", "110", "121S", "130S", "140"},
		         {{1, "B PITCH", 0.507}, {1, "B MOD 1", 1}, {2, "RANGE", 1}, {3, "A SIG 1", 0.65}, {3, "A SIG 2", 0.65}, {3, "A SIG 3", 0.65},
		          {3, "A CUTOFF", 0.46}, {3, "A RES", 0.2}, {3, "A MOD 2", 0.4}, {4, "A MOD 1", 0.85},
		          {5, "ENV-1 ATTACK", 0.0}, {5, "ENV-1 DECAY", 0.45}, {5, "ENV-1 SUSTAIN", 0.4}, {5, "ENV-1 RELEASE", 0.35},
		          {5, "ENV-2 ATTACK", 0.0}, {5, "ENV-2 DECAY", 0.5}, {5, "ENV-2 SUSTAIN", 0.85}, {5, "ENV-2 RELEASE", 0.35}},
		         {{1, "A VCO OUT 1", 3, "A SIG IN 1"}, {1, "B VCO OUT 1", 3, "A SIG IN 2"}, {2, "VCO OUT", 3, "A SIG IN 3"},
		          {5, "ENV-1 OUT 1", 3, "A MOD IN 2"}, {3, "A VCF OUT 1", 4, "A SIG IN 1"}, {5, "ENV-2 OUT 1", 4, "A MOD IN 1"},
		          {4, "A VCA OUT HIGH", R, "MONO"}}};
		p.focusSlot = 3;
		b.push_back(p);
	}

	// ---- FM: the 112's B is the modulator; its depth runs through the 130's second VCA under ENV-2 (exponential FM, as the modules do it)
	auto fm = [](const char *name, std::vector<Set> more, std::vector<Patch> extra) {
		Preset p{"FM", name, {"MIDI-CV", "112", "130", "140"},
		         {{1, "A WAVE", 0}, {1, "B WAVE", 0}, {1, "A RANGE", 2}, {1, "B RANGE", 3}, {1, "B MOD 1", 1}, {1, "A MOD 2", 0.8},
		          {2, "B SIG 1", 0.9}, {2, "B MOD 1", 0.8}, {2, "A MOD 1", 0.85},
		          {3, "ENV-1 ATTACK", 0.0}, {3, "ENV-1 DECAY", 0.55}, {3, "ENV-1 SUSTAIN", 0.3}, {3, "ENV-1 RELEASE", 0.45},
		          {3, "ENV-2 ATTACK", 0.0}, {3, "ENV-2 DECAY", 0.45}, {3, "ENV-2 SUSTAIN", 0.15}, {3, "ENV-2 RELEASE", 0.4}},
		         {{1, "B VCO OUT 1", 2, "B SIG IN 1"}, {3, "ENV-2 OUT 1", 2, "B MOD IN 1"}, {2, "B VCA OUT LOW", 1, "A MOD IN 2"},
		          {1, "A VCO OUT 1", 2, "A SIG IN 1"}, {3, "ENV-1 OUT 1", 2, "A MOD IN 1"}, {2, "A VCA OUT HIGH", R, "MONO"}}};
		p.set.insert(p.set.end(), more.begin(), more.end());
		p.cables.insert(p.cables.end(), extra.begin(), extra.end());
		p.focusSlot = 1;
		return p;
	};
	b.push_back(fm("Bell", {{1, "B RANGE", 4}, {1, "B PITCH", 0.79}, {3, "ENV-1 DECAY", 0.66}, {3, "ENV-1 SUSTAIN", 0.0}, {3, "ENV-1 RELEASE", 0.6},
	                        {3, "ENV-2 DECAY", 0.58}, {3, "ENV-2 SUSTAIN", 0.0}}, {}));
	b.push_back(fm("Bass", {{1, "A RANGE", 1}, {1, "B RANGE", 1}, {1, "A MOD 2", 0.9}, {3, "ENV-1 SUSTAIN", 0.5}, {3, "ENV-1 RELEASE", 0.2},
	                        {3, "ENV-2 DECAY", 0.34}, {3, "ENV-2 SUSTAIN", 0.2}}, {}));
	b.push_back(fm("Reed", {{1, "B RANGE", 2}, {1, "A MOD 2", 0.62}, {3, "ENV-1 ATTACK", 0.25}, {3, "ENV-1 SUSTAIN", 0.85},
	                        {3, "ENV-2 ATTACK", 0.35}, {3, "ENV-2 SUSTAIN", 0.6}}, {}));
	{
		Preset p = fm("Three Operator Metal", {{1, "B PITCH", 0.68}, {1, "B MOD 2", 0.42}, {4, "RANGE", 4}, {4, "WAVE", 0}, {4, "PITCH", 0.76},
		                                       {3, "ENV-1 SUSTAIN", 0.1}, {3, "ENV-2 DECAY", 0.52}},
		              {{4, "VCO OUT", 1, "B MOD IN 2"}});
		p.rack.push_back("110");
		b.push_back(p);
	}
	b.push_back(voice("FM", "Filter Growl", {{1, "RANGE", 1}, {1, "CUTOFF", 0.38}, {1, "RES", 0.66}, {1, "VCF MOD 1", 0.42}, {1, "VCF MOD 2", 0.4},
	                                          {2, "ENV-1 SUSTAIN", 0.6}},
	                  {{1, "VCO OUT", 1, "VCF MOD IN 1"}}));

	// ---- experimental: these play themselves
	auto self = [](const char *name, std::vector<const char *> rack, std::vector<Set> set, std::vector<Patch> cables, int focus) {
		Preset p{"Experimental", name, std::move(rack), std::move(set), std::move(cables)};
		p.focusSlot = focus;
		p.free = true;
		return p;
	};
	// 140 LFO's square keys ENV-1; the 150 picks a new pitch from its noise on its own clock
	b.push_back(self("Random Walker", {"150", "110", "140S", "172"},
	                 {{0, "S&H SOURCE", 0}, {0, "CLOCK RATE", 0.62}, {0, "LAG TIME", 0.12}, {1, "VCO MOD 1", 0.42}, {1, "CUTOFF", 0.4}, {1, "RES", 0.55},
	                  {1, "VCF MOD 2", 0.5}, {1, "VCA MOD 1", 0.9},
	                  {2, "ENV-1 GATE", 2}, {2, "ENV-1 DECAY", 0.4}, {2, "ENV-1 SUSTAIN", 0.1}, {2, "ENV-1 RELEASE", 0.45},
	                  {2, "WAVEFORM", 2}, {2, "FREQ RANGE", 1}, {2, "FREQ", 0.55}, {3, "DELAY TIME", 0.95}, {3, "DELAY RESONANCE", 0.65}},
	                 {{2, "LFO OUT 1", 2, "EXT GATE 1"}, {0, "S&H OUT", 1, "VCO MOD IN 1"}, {2, "ENV-1 OUT 1", 1, "VCF MOD IN 2"},
	                  {1, "VCA OUT HIGH", 3, "DELAY SIG IN"}, {3, "DELAY SIG OUT", R, "MONO"}}, 0));
	// a ringing filter retuned by sample and hold; the 150's clock, stretched by the 172's gate delay, keys it
	b.push_back(self("Drip Cave", {"150", "121S", "130S", "140S", "172"},
	                 {{0, "S&H SOURCE", 0}, {0, "CLOCK RATE", 0.66}, {1, "A SIG 1", 0}, {1, "A RES", 0.92}, {1, "A CUTOFF", 0.58}, {1, "A MOD 1", 0.4},
	                  {2, "A MOD 1", 0.9}, {3, "ENV-1 GATE", 2}, {3, "ENV-1 DECAY", 0.4}, {3, "ENV-1 SUSTAIN", 0.0}, {3, "ENV-1 RELEASE", 0.45},
	                  {4, "THRESHOLD", 0.1}, {4, "GATE DELAY TIME", 0.1}, {4, "GATE TIME", 0.35}, {4, "DELAY TIME", 1.0}, {4, "DELAY RESONANCE", 0.75}},
	                 {{0, "S&H OUT", 1, "A MOD IN 1"}, {0, "CLOCK OUT", 4, "GATE IN"}, {4, "GATE OUT", 3, "EXT GATE 1"},
	                  {1, "A VCF OUT 1", 2, "A SIG IN 1"}, {3, "ENV-1 OUT 1", 2, "A MOD IN 1"}, {2, "A VCA OUT HIGH", 4, "DELAY SIG IN"},
	                  {4, "DELAY SIG OUT", R, "MONO"}}, 4));
	// two VCOs modulating each other, a filter swept by a slow LFO
	b.push_back(self("Cross Talk", {"112", "121S", "130S", "140S", "150"},
	                 {{0, "A WAVE", 0}, {0, "B WAVE", 0}, {0, "A RANGE", 1}, {0, "B RANGE", 2}, {0, "B PITCH", 0.64}, {0, "A MOD 2", 0.5},
	                  {0, "B MOD 2", 0.44}, {1, "A SIG 1", 0.7}, {1, "A CUTOFF", 0.5}, {1, "A RES", 0.55}, {1, "A MOD 2", 0.4}, {1, "A MOD 3", 0.3},
	                  {2, "A INITIAL GAIN", 0.55}, {3, "FREQ RANGE", 0}, {3, "FREQ", 0.62}, {3, "WAVEFORM", 1},
	                  {4, "FREQ RANGE", 1}, {4, "FREQ", 0.3}, {4, "WAVEFORM", 0}},
	                 {{0, "A VCO OUT 2", 0, "B MOD IN 2"}, {0, "B VCO OUT 2", 0, "A MOD IN 2"}, {0, "A VCO OUT 1", 1, "A SIG IN 1"},
	                  {3, "LFO OUT 1", 1, "A MOD IN 2"}, {4, "LFO OUT 1", 1, "A MOD IN 3"}, {1, "A VCF OUT 1", 2, "A SIG IN 1"},
	                  {2, "A VCA OUT HIGH", R, "MONO"}}, 0));
	// the sequencer's tempo thrown about by the sample and hold
	{
		Preset p = self("Stumbling Machine", {"182", "110", "140S", "150"},
		                {{0, "MODE", 2}, {0, "START/STOP", 1}, {0, "TEMPO", 0.55}, {0, "GATE TIME", 0.4}, {0, "CH-1 RANGE", 0},
		                 {1, "RANGE", 1}, {1, "WAVE", 2}, {1, "CUTOFF", 0.36}, {1, "RES", 0.6}, {1, "VCF MOD 2", 0.55}, {1, "VCA MOD 1", 0.9},
		                 {2, "ENV-1 GATE", 1}, {2, "ENV-1 DECAY", 0.34}, {2, "ENV-1 SUSTAIN", 0.1}, {2, "ENV-1 RELEASE", 0.3},
		                 {3, "S&H SOURCE", 0}, {3, "CLOCK RATE", 0.5}},
		                {{0, "CH-1 CV OUT", R, "CV IN"}, {0, "GATE OUT", R, "GATE IN"}, {3, "S&H OUT", 0, "TEMPO CV IN"},
		                 {2, "ENV-1 OUT 1", 1, "VCF MOD IN 2"}, {1, "VCA OUT HIGH", R, "MONO"}}, 0);
		static const char *names[8] = {"CH-1 STEP 1", "CH-1 STEP 2", "CH-1 STEP 3", "CH-1 STEP 4", "CH-1 STEP 5", "CH-1 STEP 6", "CH-1 STEP 7", "CH-1 STEP 8"};
		const int notes[8] = {0, 12, 3, 15, 7, 0, 22, 10};
		for (int i = 0; i < 8; ++i) p.set.push_back({0, names[i], semi(notes[i])});
		b.push_back(p);
	}
	// noise through a resonant filter, two slow LFOs and the phaser
	b.push_back(self("Slow Weather", {"150", "121S", "140S", "172"},
	                 {{0, "FREQ RANGE", 0}, {0, "FREQ", 0.55}, {0, "WAVEFORM", 1}, {1, "A SIG 1", 0.9}, {1, "A CUTOFF", 0.48}, {1, "A RES", 0.7},
	                  {1, "A MOD 1", 0.42}, {1, "A MOD 2", 0.35}, {2, "FREQ RANGE", 0}, {2, "FREQ", 0.8}, {2, "WAVEFORM", 0},
	                  {3, "PHASE MOD INTENSITY", 0.7}, {3, "PHASE RESONANCE", 0.7}, {3, "LFO FREQ", 0.2}},
	                 {{0, "PINK 1", 1, "A SIG IN 1"}, {0, "LFO OUT 1", 1, "A MOD IN 1"}, {2, "LFO OUT 1", 1, "A MOD IN 2"},
	                  {1, "A VCF OUT 1", 3, "PHASE SIG IN"}, {3, "PHASE SIG OUT", R, "MONO"}}, 1));

	// ---- bass
	b.push_back(voice("Bass", "Round Bass", {{1, "RANGE", 1}, {1, "CUTOFF", 0.36}, {1, "RES", 0.2}, {1, "VCF MOD 2", 0.4},
	                                          {2, "ENV-1 DECAY", 0.42}, {2, "ENV-1 SUSTAIN", 0.35}, {2, "ENV-1 RELEASE", 0.2}}));
	b.push_back(voice("Bass", "Squelch", {{1, "RANGE", 1}, {1, "CUTOFF", 0.27}, {1, "RES", 0.62}, {1, "VCF MOD 2", 0.62},
	                                       {2, "ENV-1 DECAY", 0.36}, {2, "ENV-1 SUSTAIN", 0.12}, {2, "ENV-1 RELEASE", 0.22}}));
	b.push_back(voice("Bass", "Pulse Sub", {{1, "WAVE", 2}, {1, "RANGE", 0}, {1, "CUTOFF", 0.40}, {1, "RES", 0.1}, {1, "VCF MOD 2", 0.3},
	                                         {2, "ENV-1 SUSTAIN", 0.7}, {2, "ENV-1 RELEASE", 0.2}}));

	// ---- leads
	b.push_back(voice("Lead", "Vibrato Square", {{1, "WAVE", 2}, {1, "CUTOFF", 0.6}, {1, "RES", 0.2}, {1, "VCF MOD 2", 0.2},
	                                              {1, "VCO MOD 2", 0.13}, {2, "ENV-1 ATTACK", 0.12}, {2, "ENV-1 SUSTAIN", 0.8},
	                                              {2, "WAVEFORM", 0}, {2, "FREQ RANGE", 1}, {2, "FREQ", 0.72}, {2, "DELAY", 0.35}},
	                  {{2, "LFO OUT 1", 1, "VCO MOD IN 2"}}));
	b.push_back(voice("Lead", "Glide Saw", {{0, "PORTAMENTO", 0.45}, {1, "RANGE", 3}, {1, "CUTOFF", 0.52}, {1, "RES", 0.45},
	                                         {2, "ENV-1 SUSTAIN", 0.6}, {2, "ENV-1 RELEASE", 0.45}}));
	{
		Preset p{"Lead", "Sync Sweep", {"MIDI-CV", "112", "121S", "130S", "140"},
		         {{1, "B SYNC", 0}, {1, "B PITCH", 0.8}, {1, "B MOD 2", 0.45},
		          {2, "A CUTOFF", 0.62}, {2, "A RES", 0.2}, {2, "A MOD 2", 0.2},
		          {3, "A MOD 1", 0.9},
		          {4, "ENV-1 DECAY", 0.35}, {4, "ENV-1 SUSTAIN", 0.8}, {4, "ENV-2 DECAY", 0.6}, {4, "ENV-2 SUSTAIN", 0.15}},
		         {{1, "A VCO OUT 1", 1, "B SYNC IN"}, {1, "B VCO OUT 1", 2, "A SIG IN 1"}, {4, "ENV-2 OUT 1", 1, "B MOD IN 2"},
		          {4, "ENV-2 OUT 2", 2, "A MOD IN 2"}, {2, "A VCF OUT 1", 3, "A SIG IN 1"}, {4, "ENV-1 OUT 1", 3, "A MOD IN 1"},
		          {3, "A VCA OUT HIGH", R, "MONO"}}};
		p.focusSlot = 1;
		b.push_back(p);
	}

	// ---- keys
	b.push_back(voice("Keys", "Pluck", {{1, "RANGE", 3}, {1, "CUTOFF", 0.34}, {1, "RES", 0.3}, {1, "VCF MOD 2", 0.62},
	                                     {2, "ENV-1 DECAY", 0.34}, {2, "ENV-1 SUSTAIN", 0.0}, {2, "ENV-1 RELEASE", 0.34}}));
	{
		Preset p{"Keys", "Brass Pair", {"MIDI-CV", "112", "121S", "130S", "140S"},
		         {{1, "B PITCH", 0.515}, {1, "B MOD 1", 1}, {2, "A SIG 2", 0.8}, {2, "A CUTOFF", 0.36}, {2, "A RES", 0.15}, {2, "A MOD 2", 0.55},
		          {3, "A MOD 1", 0.9},
		          {4, "ENV-1 ATTACK", 0.28}, {4, "ENV-1 DECAY", 0.55}, {4, "ENV-1 SUSTAIN", 0.65}, {4, "ENV-1 RELEASE", 0.35}},
		         {{1, "A VCO OUT 1", 2, "A SIG IN 1"}, {1, "B VCO OUT 1", 2, "A SIG IN 2"}, {4, "ENV-1 OUT 1", 2, "A MOD IN 2"},
		          {2, "A VCF OUT 1", 3, "A SIG IN 1"}, {4, "ENV-1 OUT 2", 3, "A MOD IN 1"}, {3, "A VCA OUT HIGH", R, "MONO"}}};
		p.focusSlot = 2;
		b.push_back(p);
	}
	b.push_back(voice("Keys", "Hollow Organ", {{1, "WAVE", 2}, {1, "RANGE", 3}, {1, "CUTOFF", 0.58}, {1, "RES", 0.05}, {1, "VCF MOD 2", 0.05},
	                                            {2, "ENV-1 ATTACK", 0.05}, {2, "ENV-1 SUSTAIN", 1.0}, {2, "ENV-1 RELEASE", 0.15}}));

	// ---- pads: CV EXP gives the other keys
	{
		Preset p{"Pad", "Two Voices", {"MIDI-CV", "CV EXP", "110", "110", "140", "131"},
		         {{2, "CUTOFF", 0.42}, {2, "RES", 0.2}, {2, "VCF MOD 2", 0.35}, {2, "VCA MOD 1", 0.9},
		          {3, "CUTOFF", 0.42}, {3, "RES", 0.2}, {3, "VCF MOD 2", 0.35}, {3, "VCA MOD 1", 0.9}, {3, "PITCH", 0.505},
		          {4, "ENV-1 ATTACK", 0.5}, {4, "ENV-1 SUSTAIN", 0.8}, {4, "ENV-1 RELEASE", 0.55},
		          {4, "ENV-2 GATE", 2}, {4, "ENV-2 ATTACK", 0.5}, {4, "ENV-2 SUSTAIN", 0.8}, {4, "ENV-2 RELEASE", 0.55},
		          {5, "PANPOT 1", 0.25}, {5, "PANPOT 2", 0.75}},
		         {{1, "CV 2", 3, "VCO MOD IN 1"}, {1, "CV 2", 3, "VCF MOD IN 1"}, {1, "GATE 2", 4, "EXT GATE 2"},
		          {4, "ENV-1 OUT 1", 2, "VCF MOD IN 2"}, {4, "ENV-2 OUT 1", 3, "VCF MOD IN 2"},
		          {2, "VCA OUT HIGH", 5, "INPUT 1"}, {3, "VCA OUT HIGH", 5, "INPUT 2"},
		          {5, "LEFT OUTPUT", R, "L"}, {5, "RIGHT OUTPUT", R, "R"}}};
		p.focusSlot = 4;
		b.push_back(p);
	}
	{
		Preset p{"Pad", "Four Voices", {"MIDI-CV", "CV EXP", "110", "110", "110", "110", "140", "140", "131"}, {}, {}};
		for (int v = 0; v < 4; ++v) {
			const int s = 2 + v;
			p.set.insert(p.set.end(), {{s, "CUTOFF", 0.4}, {s, "RES", 0.2}, {s, "VCF MOD 2", 0.35}, {s, "VCA MOD 1", 0.85}, {s, "PITCH", 0.497 + 0.002 * v}});
		}
		for (int s : {6, 7}) {
			p.set.insert(p.set.end(), {{s, "ENV-1 ATTACK", 0.42}, {s, "ENV-1 SUSTAIN", 0.75}, {s, "ENV-1 RELEASE", 0.5},
			                           {s, "ENV-2 GATE", 2}, {s, "ENV-2 ATTACK", 0.42}, {s, "ENV-2 SUSTAIN", 0.75}, {s, "ENV-2 RELEASE", 0.5}});
		}
		p.set.insert(p.set.end(), {{6, "ENV-1 GATE", 1}, {7, "ENV-1 GATE", 2},
		                           {8, "VOLUME 1", 0.55}, {8, "VOLUME 2", 0.55}, {8, "VOLUME 3", 0.55}, {8, "VOLUME 4", 0.55},
		                           {8, "PANPOT 1", 0.15}, {8, "PANPOT 2", 0.62}, {8, "PANPOT 3", 0.38}, {8, "PANPOT 4", 0.85}});
		p.cables = {{1, "CV 2", 3, "VCO MOD IN 1"}, {1, "CV 2", 3, "VCF MOD IN 1"}, {1, "CV 3", 4, "VCO MOD IN 1"}, {1, "CV 3", 4, "VCF MOD IN 1"},
		            {1, "CV 4", 5, "VCO MOD IN 1"}, {1, "CV 4", 5, "VCF MOD IN 1"},
		            {1, "GATE 2", 6, "EXT GATE 2"}, {1, "GATE 3", 7, "EXT GATE 1"}, {1, "GATE 4", 7, "EXT GATE 2"},
		            {6, "ENV-1 OUT 1", 2, "VCF MOD IN 2"}, {6, "ENV-2 OUT 1", 3, "VCF MOD IN 2"},
		            {7, "ENV-1 OUT 1", 4, "VCF MOD IN 2"}, {7, "ENV-2 OUT 1", 5, "VCF MOD IN 2"},
		            {2, "VCA OUT HIGH", 8, "INPUT 1"}, {3, "VCA OUT HIGH", 8, "INPUT 2"}, {4, "VCA OUT HIGH", 8, "INPUT 3"},
		            {5, "VCA OUT HIGH", 8, "INPUT 4"}, {8, "LEFT OUTPUT", R, "L"}, {8, "RIGHT OUTPUT", R, "R"}};
		p.focusSlot = 6;
		b.push_back(p);
	}
	{
		Preset p{"Pad", "Phased Strings", {"MIDI-CV", "112", "121S", "130S", "140S", "172"},
		         {{1, "B PITCH", 0.512}, {1, "B RANGE", 3}, {2, "A SIG 2", 0.75}, {2, "A CUTOFF", 0.55}, {2, "A RES", 0.1}, {2, "A MOD 2", 0.15},
		          {3, "A MOD 1", 0.9},
		          {4, "ENV-1 ATTACK", 0.5}, {4, "ENV-1 SUSTAIN", 0.85}, {4, "ENV-1 RELEASE", 0.55},
		          {5, "PHASE MOD INTENSITY", 0.55}, {5, "PHASE RESONANCE", 0.55}, {5, "LFO FREQ", 0.3}},
		         {{1, "A VCO OUT 1", 2, "A SIG IN 1"}, {1, "B VCO OUT 1", 2, "A SIG IN 2"}, {4, "ENV-1 OUT 1", 2, "A MOD IN 2"},
		          {2, "A VCF OUT 1", 3, "A SIG IN 1"}, {4, "ENV-1 OUT 2", 3, "A MOD IN 1"}, {3, "A VCA OUT HIGH", 5, "PHASE SIG IN"},
		          {5, "PHASE SIG OUT", R, "MONO"}}};
		p.focusSlot = 5;
		b.push_back(p);
	}

	// ---- effects and modulation
	{
		Preset p = voice("FX", "Wind", {{1, "VCF SIG 1", 0}, {1, "VCF SIG 2", 0.9}, {1, "CUTOFF", 0.5}, {1, "RES", 0.72}, {1, "VCF MOD 2", 0.25},
		                                 {2, "ENV-1 ATTACK", 0.55}, {2, "ENV-1 SUSTAIN", 0.9}, {2, "ENV-1 RELEASE", 0.6}});
		p.rack.push_back("150");
		p.set.insert(p.set.end(), {{3, "FREQ RANGE", 0}, {3, "FREQ", 0.75}, {3, "WAVEFORM", 0}, {1, "VCF MOD 1", 0.38}});
		p.cables.insert(p.cables.end(), {{3, "PINK 1", 1, "VCF SIG IN 2"}, {3, "LFO OUT 1", 1, "VCF MOD IN 1"}});
		p.focusSlot = 3;
		p.focusBank = 0;
		b.push_back(p);
	}
	{
		Preset p{"FX", "Ring Bells", {"MIDI-CV", "112", "150", "130S", "140S"},
		         {{1, "A WAVE", 0}, {1, "A RANGE", 3}, {1, "B WAVE", 0}, {1, "B RANGE", 4}, {1, "B PITCH", 0.82}, {1, "B MOD 1", 1},
		          {3, "A MOD 1", 0.9}, {3, "A CURVE", 1},
		          {4, "ENV-1 DECAY", 0.62}, {4, "ENV-1 SUSTAIN", 0.0}, {4, "ENV-1 RELEASE", 0.6}},
		         {{1, "A VCO OUT 1", 2, "RING X"}, {1, "B VCO OUT 1", 2, "RING Y"}, {2, "RING MOD OUT", 3, "A SIG IN 1"},
		          {4, "ENV-1 OUT 1", 3, "A MOD IN 1"}, {3, "A VCA OUT HIGH", R, "MONO"}}};
		p.focusSlot = 1;
		b.push_back(p);
	}
	{
		Preset p = voice("FX", "Sample And Hold", {{1, "CUTOFF", 0.42}, {1, "RES", 0.65}, {1, "VCF MOD 1", 0.45}, {2, "ENV-1 SUSTAIN", 0.8}});
		p.rack.push_back("150");
		p.set.insert(p.set.end(), {{3, "S&H SOURCE", 0}, {3, "CLOCK RATE", 0.72}, {3, "LAG TIME", 0.05}});
		p.cables.push_back({3, "S&H OUT", 1, "VCF MOD IN 1"});
		p.focusSlot = 3;
		p.focusBank = 0;
		b.push_back(p);
	}
	{
		Preset p = voice("FX", "Echo Pluck", {{1, "RANGE", 3}, {1, "CUTOFF", 0.44}, {1, "VCF MOD 2", 0.6}, {2, "ENV-1 DECAY", 0.38}, {2, "ENV-1 SUSTAIN", 0.0}, {1, "VCA SIG 1", 1.0}});
		p.level = 1.0;
		p.rack.push_back("172");
		p.set.insert(p.set.end(), {{3, "DELAY TIME", 0.95}, {3, "DELAY RESONANCE", 0.7}, {3, "DELAY MOD INTENSITY", 0.1}});
		p.cables = {{2, "ENV-1 OUT 1", 1, "VCF MOD IN 2"}, {1, "VCA OUT HIGH", 3, "DELAY SIG IN"}, {3, "DELAY SIG OUT", R, "MONO"}};
		p.focusSlot = 3;
		p.focusBank = 0;
		b.push_back(p);
	}
	{
		Preset p = voice("FX", "Slow Glide 165", {{1, "RANGE", 2}, {1, "CUTOFF", 0.5}, {2, "ENV-1 SUSTAIN", 0.75}, {2, "ENV-1 RELEASE", 0.55}});
		p.rack.push_back("165S");
		p.set.insert(p.set.end(), {{3, "CH-1 INITIAL", 0.93}});
		p.cables.insert(p.cables.end(), {{3, "CH-1 CV OUT", 1, "VCO MOD IN 1"}, {3, "CH-1 CV OUT", 1, "VCF MOD IN 1"}});
		p.focusSlot = 3;
		p.focusBank = 0;
		b.push_back(p);
	}

	// ---- sequences: the 182 drives the keyboard bus through the bottom row
	auto sequence = [](const char *name, const int (&notes)[8], double tempo, std::vector<Set> more) {
		Preset p{"Sequence", name, {"182", "110", "140S"},
		         {{0, "MODE", 2}, {0, "START/STOP", 1}, {0, "TEMPO", tempo}, {0, "GATE TIME", 0.45}, {0, "CH-1 RANGE", 0},
		          {1, "RANGE", 1}, {1, "CUTOFF", 0.34}, {1, "RES", 0.55}, {1, "VCF MOD 2", 0.55}, {1, "VCA MOD 1", 0.9},
		          {2, "ENV-1 GATE", 1}, {2, "ENV-1 DECAY", 0.36}, {2, "ENV-1 SUSTAIN", 0.15}, {2, "ENV-1 RELEASE", 0.28}},
		         {{0, "CH-1 CV OUT", R, "CV IN"}, {0, "GATE OUT", R, "GATE IN"}, {2, "ENV-1 OUT 1", 1, "VCF MOD IN 2"},
		          {1, "VCA OUT HIGH", R, "MONO"}}};
		static const char *names[8] = {"CH-1 STEP 1", "CH-1 STEP 2", "CH-1 STEP 3", "CH-1 STEP 4", "CH-1 STEP 5", "CH-1 STEP 6", "CH-1 STEP 7", "CH-1 STEP 8"};
		for (int i = 0; i < 8; ++i) p.set.push_back({0, names[i], semi(notes[i])});
		p.set.insert(p.set.end(), more.begin(), more.end());
		p.focusSlot = 0;
		p.free = true;
		return p;
	};
	b.push_back(sequence("Step Bass", {0, 0, 12, 0, 3, 0, 10, 7}, 0.62, {}));
	b.push_back(sequence("Rising Line", {12, 15, 19, 22, 24, 22, 19, 15}, 0.58,
	                     {{1, "RANGE", 2}, {1, "WAVE", 2}, {1, "RES", 0.35}, {2, "ENV-1 DECAY", 0.42}}));

	// ---- a case to start from
	{
		Preset p{"Case", "Empty Rack", {}, {}, {}};
		p.focusSlot = -1;
		p.free = true;
		b.push_back(p);
	}
	return b;
}

} // namespace
