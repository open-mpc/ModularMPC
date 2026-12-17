// CV-CC: four voltages to MIDI control changes, out through the rack's MIDI port (core/src/cm/midiout.h). Each input has a controller number
// and a channel of its own. RANGE: 0 to 10 V is 0 to 127, or -5 to +5 V is 0 to 127. A value is sent when it changes (at most every 4 ms for one
// controller), and once when a cable goes in or the number or channel is changed. An input with no cable sends nothing. Our own.
#pragma once

#include <algorithm>
#include <cmath>

#include "midiout.h"
#include "module.h"

namespace cm {

class CvCc : public Module, public MidiSource {
public:
	MidiSource *midiSource() override { return this; }
	// Jack and control numbers are what saved patches hold: never reorder or remove, only append (sdk/docs/CONTRACT.md 2).
	enum { kIn1, kIn2, kIn3, kIn4 };
	enum { cCc1, cCc2, cCc3, cCc4, cCh1, cCh2, cCh3, cCh4, cRange };
	static constexpr int kInputs = 4;

	CvCc()
	{
		static const char *in[] = {"IN 1", "IN 2", "IN 3", "IN 4"}, *cc[] = {"CC 1", "CC 2", "CC 3", "CC 4"}, *ch[] = {"CH 1", "CH 2", "CH 3", "CH 4"};
		for (const char *n : in)
			addIn(n);
		static const int def[] = {1, 11, 74, 71};   // mod wheel, expression, cutoff, resonance
		for (int i = 0; i < kInputs; ++i)
			addControl(cc[i], def[i], 128);
		for (int i = 0; i < kInputs; ++i)
			addControl(ch[i], 0, 16);
		addControl("RANGE", 0, 2);
		keepAllControls();
		addLamps({"SENT 1", "SENT 2", "SENT 3", "SENT 4"});
		for (int i = 0; i < kInputs; ++i)
			m_last[i] = -1;
	}
	const char *type() const override { return "CV-CC"; }
	int oversample() const override { return 0; }
	void prepare(double fs) override
	{
		m_fs = fs;
		m_gap = std::max(1, (int)std::lround(0.004 * fs));
	}

	void tick(const Bus &) override
	{
		const bool bipolar = c(cRange) > 0.5;
		unsigned lit = 0;
		for (int i = 0; i < kInputs; ++i) {
			const int cc = std::clamp((int)std::lround(c(cCc1 + i)), 0, 127), ch = std::clamp((int)std::lround(c(cCh1 + i)), 0, 15);
			if (!jacks[size_t(i)].plugged) {
				m_last[i] = -1;
				m_flash[i].tick(false, m_fs);
				continue;
			}
			if (cc != m_cc[i] || ch != m_ch[i]) { // another controller or channel: the value is sent there too
				m_cc[i] = cc;
				m_ch[i] = ch;
				m_last[i] = -1;
			}
			if (m_wait[i] > 0)
				--m_wait[i];
			const double v = jacks[size_t(i)].read();
			const int val = std::clamp((int)std::lround((bipolar ? (v + 5.0) / 10.0 : v / 10.0) * 127.0), 0, 127);
			bool sent = false;
			if (val != m_last[i] && m_wait[i] == 0 && push(uint8_t(0xB0 | ch), uint8_t(cc), uint8_t(val))) {
				m_last[i] = val;
				m_wait[i] = m_gap;
				sent = true;
			}
			m_flash[i].tick(sent, m_fs);
			if (m_flash[i].lit())
				lit |= 1u << i;
		}
		m_lit = lit;
	}
	unsigned lamps() const override { return m_lit; }
	int heldOffs(MidiMsg *, int) override { return 0; }

private:
	double m_fs = 48000;
	int m_gap = 192, m_last[kInputs], m_wait[kInputs] = {}, m_cc[kInputs] = {-1, -1, -1, -1}, m_ch[kInputs] = {-1, -1, -1, -1};
	Flash m_flash[kInputs];
	unsigned m_lit = 0;
};

} // namespace cm
