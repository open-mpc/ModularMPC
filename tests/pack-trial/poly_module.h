// A polyphonic module for the tests: each voice of IN, times GAIN, plus the same voice of ADD; ONE is the voices mixed.
#pragma once
#include "module.h"

class PolyTest : public cm::Module {
public:
	PolyTest()
	{
		addIn("IN"); addIn("ADD"); addOut("OUT"); addOut("ONE");
		addControl("GAIN", 0.5);
		links = {};
	}
	const char *type() const override { return "POLY"; }
	void prepare(double) override { m_n = 0; }
	void tick(const cm::Bus &bus) override
	{
		const int n = std::max({1, jacks[0].netChannels(), jacks[1].netChannels()});
		jacks[2].channels = n;
		for (int c = 0; c < n; ++c) jacks[2].setVoltage(c, jacks[0].readVoice(c, 0.25) * c_() + jacks[1].readVoice(c, 0) + bus.cv + (jacks[2].plugged ? 0.001 : 0));
		jacks[3].out = jacks[0].readSum(0.5) + (++m_n % 1000) * 1e-6;
	}

private:
	double c_() const { return controls[0].value; }
	long m_n = 0;
};
