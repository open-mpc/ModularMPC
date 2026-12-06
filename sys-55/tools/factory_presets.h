// The factory bank (core/tools/gen_presets.cpp). Slots count from 0, R is the bottom row. Nothing is wired inside these modules: every
// signal is a cable. 921 RANGE 0 LO, 1 32', 2 16', 3 8', 4 4', 5 2'; 904 RANGE 0..2 (low, mid, high); 902 RESPONSE 0 linear, 1 exponential.
// Pitch: MIDI-CV's CV is 0 V at C2, which is the 921's 8' at its FREQUENCY centre.
#pragma once

namespace {

// MIDI-CV (0), 921 (1), 904A (2), 911 (3), 902 (4): keyboard, oscillator, filter, one envelope on the filter and the amplifier
Preset voice(const char *folder, const char *name, std::vector<Set> set, std::vector<Patch> more = {})
{
	Preset p{folder, name, {"MIDI-CV", "921", "904A", "911", "902"}, {}, {}};
	p.set = {{1, "RANGE", 3}, {2, "RANGE", 1}, {2, "FIXED CONTROL VOLTAGE", 0.36}, {2, "REGENERATION", 0.25},
	         {3, "T1 ATTACK", 0.1}, {3, "T2 DECAY", 0.5}, {3, "E SUS", 0.6}, {3, "T3 RELEASE", 0.5}, {4, "RESPONSE", 0}};
	p.set.insert(p.set.end(), set.begin(), set.end());
	p.cables = {{0, "CV", 1, "FREQ IN 1"}, {0, "CV", 2, "CONTROL IN 1"}, {0, "GATE", 3, "TRIGGER IN"}, {1, "SAWTOOTH", 2, "SIGNAL IN"},
	            {3, "OUTPUT", 2, "CONTROL IN 2"}, {2, "LOW PASS OUT", 4, "SIGNAL IN 1"}, {3, "OUTPUT", 4, "CONTROL IN 1"}, {4, "OUTPUT", R, "L"}};
	p.cables.insert(p.cables.end(), more.begin(), more.end());
	p.focusSlot = 2;
	return p;
}

std::vector<Preset> bank()
{
	std::vector<Preset> b;
	b.push_back(voice("", "Init", {}));

	// ---- bass
	b.push_back(voice("Bass", "Ladder Bass", {{1, "RANGE", 2}, {2, "FIXED CONTROL VOLTAGE", 0.30}, {2, "REGENERATION", 0.45}, {3, "T2 DECAY", 0.35},
	                                          {3, "E SUS", 0.25}, {3, "T3 RELEASE", 0.3}}));
	b.push_back(voice("Bass", "Squelch", {{1, "RANGE", 2}, {1, "WIDTH", 0.3}, {2, "FIXED CONTROL VOLTAGE", 0.22}, {2, "REGENERATION", 0.68},
	                                      {3, "T2 DECAY", 0.3}, {3, "E SUS", 0.5}, {3, "T3 RELEASE", 0.28}, {4, "RESPONSE", 0}}, {}));
	{
		Preset p = voice("Bass", "Pulse Sub", {{1, "RANGE", 1}, {2, "FIXED CONTROL VOLTAGE", 0.34}, {2, "REGENERATION", 0.3}, {3, "T2 DECAY", 0.45}});
		p.cables[3] = {1, "PULSE", 2, "SIGNAL IN"};
		b.push_back(p);
	}

	// ---- lead: two oscillators in the CP3A mixer
	{
		Preset p{"Lead", "Two Oscillators", {"MIDI-CV", "921", "921", "CP3A", "904A", "911", "902"}, {}, {}};
		p.set = {{1, "RANGE", 3}, {2, "RANGE", 3}, {2, "FREQUENCY", 0.507}, {3, "LEVEL 1", 0.6}, {3, "LEVEL 2", 0.6}, {3, "MASTER", 0.8},
		         {4, "RANGE", 1}, {4, "FIXED CONTROL VOLTAGE", 0.38}, {4, "REGENERATION", 0.3},
		         {5, "T1 ATTACK", 0.12}, {5, "T2 DECAY", 0.55}, {5, "E SUS", 0.65}, {5, "T3 RELEASE", 0.5}, {6, "RESPONSE", 0}};
		p.cables = {{0, "CV", 1, "FREQ IN 1"}, {0, "CV", 2, "FREQ IN 1"}, {0, "CV", 4, "CONTROL IN 1"}, {0, "GATE", 5, "TRIGGER IN"},
		            {1, "SAWTOOTH", 3, "INPUT 1"}, {2, "SAWTOOTH", 3, "INPUT 2"}, {3, "OUTPUT +", 4, "SIGNAL IN"}, {5, "OUTPUT", 4, "CONTROL IN 2"},
		            {4, "LOW PASS OUT", 6, "SIGNAL IN 1"}, {5, "OUTPUT", 6, "CONTROL IN 1"}, {6, "OUTPUT", R, "L"}};
		p.focusSlot = 4;
		b.push_back(p);
	}
	{ // hard sync: the second oscillator is reset by the first and its pitch swept by the envelope through a 995
		Preset p{"Lead", "Sync Sweep", {"MIDI-CV", "921", "921", "995", "904A", "911", "902"}, {}, {}};
		p.set = {{1, "RANGE", 3}, {2, "RANGE", 4}, {3, "LEVEL 1", 0.3}, {4, "RANGE", 2}, {4, "FIXED CONTROL VOLTAGE", 0.45}, {4, "REGENERATION", 0.2},
		         {5, "T1 ATTACK", 0.05}, {5, "T2 DECAY", 0.62}, {5, "E SUS", 0.5}, {5, "T3 RELEASE", 0.45}, {6, "RESPONSE", 0}};
		p.cables = {{0, "CV", 1, "FREQ IN 1"}, {0, "CV", 2, "FREQ IN 1"}, {0, "CV", 4, "CONTROL IN 1"}, {0, "GATE", 5, "TRIGGER IN"},
		            {1, "PULSE", 2, "SYNC IN"}, {5, "OUTPUT", 3, "INPUT 1"}, {3, "OUTPUT 1", 2, "FREQ IN 2"}, {2, "SAWTOOTH", 4, "SIGNAL IN"},
		            {4, "LOW PASS OUT", 6, "SIGNAL IN 1"}, {5, "OUTPUT", 6, "CONTROL IN 1"}, {6, "OUTPUT", R, "L"}};
		p.focusSlot = 2;
		b.push_back(p);
	}

	// ---- the filter on its own
	{ // regeneration high enough to sing: noise gives it a start, the keyboard tunes it, the envelope opens it
		Preset p{"FX", "Whistle", {"MIDI-CV", "903A", "904A", "911", "902"}, {}, {}};
		p.set = {{1, "LEVEL", 0.3}, {2, "RANGE", 1}, {2, "FIXED CONTROL VOLTAGE", 0.5}, {2, "REGENERATION", 0.9},
		         {3, "T1 ATTACK", 0.35}, {3, "T2 DECAY", 0.6}, {3, "E SUS", 0.9}, {3, "T3 RELEASE", 0.55}, {4, "RESPONSE", 0}};
		p.cables = {{0, "CV", 2, "CONTROL IN 1"}, {0, "GATE", 3, "TRIGGER IN"}, {1, "PINK NOISE", 2, "SIGNAL IN"}, {2, "LOW PASS OUT", 4, "SIGNAL IN 1"},
		            {3, "OUTPUT", 4, "CONTROL IN 1"}, {4, "OUTPUT", R, "L"}};
		p.focusSlot = 2;
		b.push_back(p);
	}
	{ // wind: pink noise through the filter, swept by the envelope
		Preset p{"FX", "Wind", {"MIDI-CV", "903A", "904A", "911", "902"}, {}, {}};
		p.set = {{1, "LEVEL", 0.9}, {2, "RANGE", 1}, {2, "FIXED CONTROL VOLTAGE", 0.34}, {2, "REGENERATION", 0.55},
		         {3, "T1 ATTACK", 0.7}, {3, "T2 DECAY", 0.75}, {3, "E SUS", 0.5}, {3, "T3 RELEASE", 0.8}, {4, "RESPONSE", 0}};
		p.cables = {{0, "GATE", 3, "TRIGGER IN"}, {1, "WHITE NOISE", 2, "SIGNAL IN"}, {3, "OUTPUT", 2, "CONTROL IN 2"}, {2, "LOW PASS OUT", 4, "SIGNAL IN 1"},
		            {3, "OUTPUT", 4, "CONTROL IN 1"}, {4, "OUTPUT", R, "L"}};
		p.focusSlot = 2;
		b.push_back(p);
	}
	{ // the fixed filter bank as a vowel
		Preset p{"Keys", "Formant", {"MIDI-CV", "921", "907", "911", "902"}, {}, {}};
		p.set = {{1, "RANGE", 3}, {1, "WIDTH", 0.2}, {2, "LOW PASS", 0.0}, {2, "250 HZ", 0.9}, {2, "350 HZ", 0.7}, {2, "500 HZ", 0.2}, {2, "700 HZ", 0.0},
		         {2, "1000 HZ", 0.4}, {2, "1400 HZ", 0.0}, {2, "2000 HZ", 0.5}, {2, "2800 HZ", 0.2}, {2, "HIGH PASS", 0.0},
		         {3, "T1 ATTACK", 0.08}, {3, "T2 DECAY", 0.5}, {3, "E SUS", 0.7}, {3, "T3 RELEASE", 0.45}, {4, "RESPONSE", 0}};
		p.cables = {{0, "CV", 1, "FREQ IN 1"}, {0, "GATE", 3, "TRIGGER IN"}, {1, "PULSE", 2, "SIGNAL IN"}, {2, "SIGNAL OUT", 4, "SIGNAL IN 1"},
		            {3, "OUTPUT", 4, "CONTROL IN 1"}, {4, "OUTPUT", R, "L"}};
		p.focusSlot = 2;
		b.push_back(p);
	}
	// ---- the sequencer: the 960's row A plays the oscillator and the filter, its clock triggers the envelope
	{
		Preset p{"Sequence", "Eight Steps", {"960", "921", "904A", "911", "902"}, {}, {}};
		static const int semis[8] = {0, 0, 12, 0, 3, 0, 10, 7};
		static const char *steps[8] = {"A 1", "A 2", "A 3", "A 4", "A 5", "A 6", "A 7", "A 8"};
		for (int i = 0; i < 8; ++i) p.set.push_back({0, steps[i], semis[i] / 24.0});
		p.set.insert(p.set.end(), {{0, "RANGE A", 0}, {0, "CLOCK RANGE", 2}, {0, "CLOCK", 0.62}, {0, "RUN", 1},
		                           {1, "RANGE", 2}, {2, "RANGE", 1}, {2, "FIXED CONTROL VOLTAGE", 0.3}, {2, "REGENERATION", 0.55},
		                           {3, "T1 ATTACK", 0.02}, {3, "T2 DECAY", 0.3}, {3, "E SUS", 0.15}, {3, "T3 RELEASE", 0.25}, {4, "RESPONSE", 0}});
		p.cables = {{0, "A OUT", 1, "FREQ IN 1"}, {0, "A OUT", 2, "CONTROL IN 1"}, {0, "CLOCK OUT", 3, "TRIGGER IN"}, {1, "SAWTOOTH", 2, "SIGNAL IN"},
		            {3, "OUTPUT", 2, "CONTROL IN 2"}, {2, "LOW PASS OUT", 4, "SIGNAL IN 1"}, {3, "OUTPUT", 4, "CONTROL IN 1"}, {4, "OUTPUT", R, "L"}};
		p.focusSlot = 0;
		p.free = true;
		b.push_back(p);
	}
	// ---- the spring: the usual voice into the 905
	{
		Preset p = voice("FX", "Spring Pluck", {{3, "T2 DECAY", 0.45}, {3, "E SUS", 0.3}, {3, "T3 RELEASE", 0.45}, {2, "REGENERATION", 0.4}, {5, "REVERBERATION", 0.5}});
		p.rack.push_back("905");
		p.cables.back() = {4, "OUTPUT", 5, "SIGNAL IN"};
		p.cables.push_back({5, "SIGNAL OUT", R, "L"});
		b.push_back(p);
	}
	// ---- the extended filter bank on a pulse
	{
		Preset p{"Keys", "Twelve Bands", {"MIDI-CV", "921", "914", "911", "902"}, {}, {}};
		p.set = {{1, "RANGE", 3}, {1, "WIDTH", 0.15}, {2, "LOW PASS", 0.0}, {2, "125 HZ", 0.3}, {2, "175 HZ", 0.6}, {2, "250 HZ", 0.2}, {2, "350 HZ", 0.0},
		         {2, "500 HZ", 0.0}, {2, "700 HZ", 0.7}, {2, "1000 HZ", 0.3}, {2, "1400 HZ", 0.0}, {2, "2000 HZ", 0.0}, {2, "2800 HZ", 0.6},
		         {2, "4000 HZ", 0.3}, {2, "5600 HZ", 0.0}, {2, "HIGH PASS", 0.0},
		         {3, "T1 ATTACK", 0.08}, {3, "T2 DECAY", 0.5}, {3, "E SUS", 0.7}, {3, "T3 RELEASE", 0.45}, {4, "RESPONSE", 0}};
		p.cables = {{0, "CV", 1, "FREQ IN 1"}, {0, "GATE", 3, "TRIGGER IN"}, {1, "PULSE", 2, "SIGNAL IN"}, {2, "SIGNAL OUT", 4, "SIGNAL IN 1"},
		            {3, "OUTPUT", 4, "CONTROL IN 1"}, {4, "OUTPUT", R, "L"}};
		p.focusSlot = 2;
		b.push_back(p);
	}
	{
		Preset p{"Case", "Empty Rack", {}, {}, {}};
		p.focusSlot = -1;
		p.free = true;
		b.push_back(p);
	}
	return b;
}

} // namespace
