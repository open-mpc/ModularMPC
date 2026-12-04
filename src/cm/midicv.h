// MIDI-CV: our own module, in the 100M's manner: the MPC's MIDI as the voltages a 180 / 184 keyboard would give.
// CV 1 V/oct with MIDI note 36 (C2) = 0 V: as the 180 (C2 = 2 V with TRANSPOSE at L, 1 V = 130.8 Hz at 8'), so 8' plays at
// concert pitch. GATE -0.96 / +13.6 V, TRIG +15 V for 2 ms, portamento VR1 2M (A) into 1 uF (Service Notes p.16). Four CV / GATE pairs (MONO: last note on all
// four; POLY: a note each; UNISON: as MONO with the poly outputs free to detune by patching). The first pair also feeds the
// case's keyboard bus. Not circuit-modelled.
#pragma once

#include <algorithm>
#include <cmath>
#include <vector>

#include "module.h"

namespace cm {

class MidiCv : public Module {
public:
	enum { kCv1, kGate1 = 4, kTrig = 8, kVel, kMod, kBend };
	enum { cMode, cPorta, cTranspose, cBendRange };
	enum Mode { kMono, kPoly };

	MidiCv()
	{
		static const char *cv[] = {"CV 1", "CV 2", "CV 3", "CV 4"}, *gt[] = {"GATE 1", "GATE 2", "GATE 3", "GATE 4"};
		for (const char *n : cv)
			addOut(n);
		for (const char *n : gt)
			addOut(n);
		addOut("TRIG");
		addOut("VELOCITY");
		addOut("MOD");
		addOut("BEND");
		addControl("MODE", kMono, 2);
		addControl("PORTAMENTO", 0);
		addControl("TRANSPOSE", 2, 5); // -2 .. +2 octaves
		addControl("BEND RANGE", 2, 13); // semitones
	}
	const char *type() const override { return "MIDI-CV"; }

	void prepare(double fs) override
	{
		m_fs = fs;
		allOff();
		for (int v = 0; v < 4; ++v) {
			m_note[v] = 60;
			m_cv[v] = volts(60);
		}
	}

	static double volts(int note) { return (note - 36) / 12.0; }

	void noteOn(int note, int velocity)
	{
		if (velocity <= 0) {
			noteOff(note);
			return;
		}
		release(note);
		const bool legato = !m_held.empty();
		m_held.push_back(note);
		m_velocity = velocity / 127.0;
		if (int(c(cMode)) == kPoly) {
			int pick = -1;
			for (int v = 0; v < 4; ++v) // a free voice, longest released first; else the oldest note
				if (!m_gate[v] && (pick < 0 || m_age[v] < m_age[pick]))
					pick = v;
			if (pick < 0) {
				pick = 0;
				for (int v = 1; v < 4; ++v)
					if (m_age[v] < m_age[pick])
						pick = v;
			}
			start(pick, note);
		} else {
			for (int v = 0; v < 4; ++v)
				start(v, note);
			if (legato)
				return; // a 180 keyboard's TRIG fires for each new key; its GATE stays up
		}
	}

	void noteOff(int note)
	{
		if (!release(note))
			return;
		if (int(c(cMode)) == kPoly) {
			for (int v = 0; v < 4; ++v)
				if (m_gate[v] && m_note[v] == note) {
					m_gate[v] = false;
					m_age[v] = ++m_clock;
				}
		} else if (m_held.empty()) {
			for (bool &g : m_gate)
				g = false;
		} else {
			for (int v = 0; v < 4; ++v)
				m_note[v] = m_held.back();
		}
	}

	void allOff()
	{
		m_held.clear();
		for (bool &g : m_gate)
			g = false;
		m_trig = 0;
	}
	void pitchBend(double b) { m_bend = std::clamp(b, -1.0, 1.0); } // -1 .. 1
	void modWheel(double m) { m_modw = std::clamp(m, 0.0, 1.0); }

	void tick(const Bus &) override
	{
		const double porta = c(cPorta);
		const double a = porta <= 0 ? 1.0 : 1 - std::exp(-1 / (std::max(1e-4, audioTaper(porta) * 2.0) * m_fs));
		const double shift = (int(c(cTranspose)) - 2) + m_bend * int(c(cBendRange)) / 12.0;
		for (int v = 0; v < 4; ++v) {
			m_cv[v] += a * (volts(m_note[v]) - m_cv[v]);
			jacks[size_t(kCv1 + v)].out = m_cv[v] + shift;
			// a retrigger drops the gate for 1 ms so envelopes restart
			jacks[size_t(kGate1 + v)].out = m_gate[v] && m_gap[v] <= 0 ? kGate : kGateLow;
			if (m_gap[v] > 0)
				--m_gap[v];
		}
		jacks[kTrig].out = m_trig > 0 ? cm::kTrig : 0;
		if (m_trig > 0)
			--m_trig;
		jacks[kVel].out = 10 * m_velocity;
		jacks[kMod].out = 10 * m_modw;
		jacks[kBend].out = 5 * m_bend;
	}

	Bus bus() const { return {jacks[kCv1].out, jacks[kGate1].out, jacks[kTrig].out}; }

private:
	void start(int v, int note)
	{
		if (m_gate[v] && int(c(cMode)) == kPoly)
			m_gap[v] = int(0.001 * m_fs);
		m_note[v] = note;
		m_gate[v] = true;
		m_age[v] = ++m_clock;
		m_trig = int(0.002 * m_fs);
	}
	bool release(int note)
	{
		for (size_t i = 0; i < m_held.size(); ++i)
			if (m_held[i] == note) {
				m_held.erase(m_held.begin() + long(i));
				return true;
			}
		return false;
	}

	double m_fs = 96000, m_velocity = 0, m_modw = 0, m_bend = 0, m_cv[4] = {};
	int m_note[4] = {60, 60, 60, 60}, m_gap[4] = {}, m_trig = 0;
	bool m_gate[4] = {};
	long m_age[4] = {}, m_clock = 0;
	std::vector<int> m_held;
};

} // namespace cm
