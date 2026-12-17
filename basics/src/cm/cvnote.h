// CV-NOTE: pitch, gate and velocity to MIDI notes, out through the rack's MIDI port (core/src/cm/midiout.h). Polyphonic: each voice of PITCH and
// GATE is a note of its own. 1 V/oct with C2 = 0 V, as the KEYS and MIDI-CV have it, so they play the same notes; OCTAVE moves them. A gate going
// high starts the note (VELOCITY: 0 to 10 V; with nothing in it 100), going low ends it; the pitch moving a semitone or more while the gate is high
// plays the new note and then lets the old one go (legato). Our own.
#pragma once

#include <algorithm>
#include <cmath>

#include "midiout.h"
#include "module.h"

namespace cm {

class CvNote : public Module, public MidiSource {
public:
	MidiSource *midiSource() override { return this; }
	// Jack and control numbers are what saved patches hold: never reorder or remove, only append (sdk/docs/CONTRACT.md 2).
	enum { kPitch, kGate, kVelocity };
	enum { cChannel, cOctave };
	static constexpr int kVoices = 16;

	CvNote()
	{
		addIn("PITCH");
		addIn("GATE");
		addIn("VELOCITY");
		addControl("CHANNEL", 0, 16);
		addControl("OCTAVE", 3, 7);   // -3 .. +3
		keepAllControls();
		addLamps({"GATE", "SENT"});
		for (int v = 0; v < kVoices; ++v)
			m_note[v] = -1;
	}
	~CvNote() override // a note still sounding is ended
	{
		MidiMsg off[kVoices];
		const int n = heldOffs(off, kVoices);
		for (int i = 0; i < n; ++i)
			MidiOutHub::get().send(off[i]);
	}
	const char *type() const override { return "CV-NOTE"; }
	int oversample() const override { return 0; }
	void prepare(double fs) override { m_fs = fs; }

	void tick(const Bus &) override
	{
		const uint8_t ch = uint8_t(std::clamp((int)std::lround(c(cChannel)), 0, 15));
		const double shift = 36.0 + 12.0 * (std::clamp((int)std::lround(c(cOctave)), 0, 6) - 3);
		const int n = std::clamp(std::max(jacks[kPitch].netChannels(), jacks[kGate].netChannels()), 1, kVoices);
		bool any = false, sent = false;
		for (int v = 0; v < kVoices; ++v) {
			if (v >= n) { // a voice that is gone
				if (m_note[v] >= 0) {
					sent |= push(uint8_t(0x80 | m_ch[v]), uint8_t(m_note[v]), 0);
					m_note[v] = -1;
				}
				m_high[v] = false;
				continue;
			}
			const double g = jacks[kGate].readVoice(v);
			const double x = jacks[kPitch].readVoice(v) * 12.0 + shift;
			if (!m_high[v] && g > 1.5) {
				m_high[v] = true;
				const int note = std::clamp((int)std::lround(x), 0, 127);
				const int vel = std::clamp((int)std::lround(jacks[kVelocity].readVoice(v, 7.87) * 12.7), 1, 127);
				if (m_note[v] >= 0)
					push(uint8_t(0x80 | m_ch[v]), uint8_t(m_note[v]), 0);
				if (push(uint8_t(0x90 | ch), uint8_t(note), uint8_t(vel))) {
					m_note[v] = note;
					m_ch[v] = ch;
					m_vel[v] = vel;
					sent = true;
				}
			} else if (m_high[v] && g < 0.7) {
				m_high[v] = false;
				if (m_note[v] >= 0) {
					sent |= push(uint8_t(0x80 | m_ch[v]), uint8_t(m_note[v]), 0);
					m_note[v] = -1;
				}
			} else if (m_high[v] && m_note[v] >= 0 && std::fabs(x - m_note[v]) > 1.0) {   // legato: the new note, then the old one off
				const int note = std::clamp((int)std::lround(x), 0, 127);
				if (note != m_note[v] && push(uint8_t(0x90 | m_ch[v]), uint8_t(note), uint8_t(m_vel[v]))) {
					push(uint8_t(0x80 | m_ch[v]), uint8_t(m_note[v]), 0);
					m_note[v] = note;
					sent = true;
				}
			}
			any |= m_high[v];
		}
		m_flash.tick(sent, m_fs);
		m_lit = (any ? 1u : 0u) | (m_flash.lit() ? 2u : 0u);
	}
	unsigned lamps() const override { return m_lit; }

	int heldOffs(MidiMsg *out, int max) override
	{
		int k = 0;
		for (int v = 0; v < kVoices && k < max; ++v) {
			if (m_note[v] >= 0)
				out[k++] = {uint8_t(0x80 | m_ch[v]), uint8_t(m_note[v]), 0};
			m_note[v] = -1;
			m_high[v] = false;
		}
		return k;
	}

private:
	double m_fs = 48000;
	int m_note[kVoices], m_vel[kVoices] = {};
	uint8_t m_ch[kVoices] = {};
	bool m_high[kVoices] = {};
	Flash m_flash;
	unsigned m_lit = 0;
};

} // namespace cm
