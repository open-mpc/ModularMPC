// MIDI out of the rack. MPC OS throws away the MIDI a plugin hands the host (mpc-vst-plugins NOTES.md, 2026-09-23), so the plugin opens a
// client of its own on the ALSA sequencer, "ModularMPC", with one port, "MIDI Out". MPC finds the port by itself; in Preferences > MIDI it can be
// switched on as an input for a track (or any other program can subscribe to it). Nothing leaves the audio thread:
//   a module (the audio thread) pushes messages into its own MidiSource queue; the plugin's worker thread takes them out and sends them through
//   the one MidiOutHub of the process, which owns the port.
// Echo: if a track's MIDI input is this port and the track plays ModularMPC, our own notes come back through the host. MidiEcho counts what was sent
// and the plugin swallows exactly that much of the same notes coming in (not for longer than 0.4 s: a port nobody routes back would otherwise eat
// real notes later).
// The ALSA library is loaded when the port is first opened (dlopen; no header, no link), like cv_port.h.
//   MMPC_MIDI_SINK=<file> (tests): the bytes (status, d1, d2 of each message) go to that file instead.
#pragma once

#include <dlfcn.h>
#include <atomic>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <mutex>
#include <string>

namespace cm {

struct MidiMsg {
	uint8_t status = 0, d1 = 0, d2 = 0;
};

inline int64_t midiNowMs()
{
	return std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now().time_since_epoch()).count();
}

// What was sent and has not come back yet: a count per note on, note off and control, per channel
class MidiEcho {
public:
	static MidiEcho &get()
	{
		static MidiEcho e;
		return e;
	}
	void sent(const MidiMsg &m) // the worker thread
	{
		Slot *s = slot(m.status, m.d1, m.d2);
		if (!s)
			return;
		s->t.store(midiNowMs(), std::memory_order_relaxed);
		s->n.fetch_add(1, std::memory_order_relaxed);
	}
	bool swallow(const uint8_t *d) // an incoming message: the audio thread
	{
		Slot *s = slot(d[0], d[1], d[2]);
		if (!s)
			return false;
		const uint16_t n = s->n.load(std::memory_order_relaxed);
		if (n == 0)
			return false;
		if (midiNowMs() - s->t.load(std::memory_order_relaxed) > kLife) { // stale: nothing is coming back
			s->n.store(0, std::memory_order_relaxed);
			return false;
		}
		s->n.store(uint16_t(n - 1), std::memory_order_relaxed);
		return true;
	}

private:
	static constexpr int64_t kLife = 400; // ms
	struct Slot {
		std::atomic<uint16_t> n{0};
		std::atomic<int64_t> t{0};
	};
	Slot m_slot[3][16][128];
	Slot *slot(uint8_t status, uint8_t d1, uint8_t d2)
	{
		const int ch = status & 15, d = d1 & 127;
		switch (status & 0xF0) {
		case 0x90: return &m_slot[d2 ? 0 : 1][ch][d];
		case 0x80: return &m_slot[1][ch][d];
		case 0xB0: return &m_slot[2][ch][d];
		}
		return nullptr;
	}
};

// A module's outbox: one thread pushes (the audio thread), one takes out (the worker thread)
class MidiSource {
public:
	virtual ~MidiSource() = default;
	bool push(uint8_t status, uint8_t d1, uint8_t d2) // false when full (the message is dropped)
	{
		const unsigned h = m_head.load(std::memory_order_relaxed), n = (h + 1) % kCap;
		if (n == m_tail.load(std::memory_order_acquire))
			return false;
		m_q[h] = {status, d1, d2};
		m_head.store(n, std::memory_order_release);
		return true;
	}
	bool pop(MidiMsg &m)
	{
		const unsigned t = m_tail.load(std::memory_order_relaxed);
		if (t == m_head.load(std::memory_order_acquire))
			return false;
		m = m_q[t];
		m_tail.store((t + 1) % kCap, std::memory_order_release);
		return true;
	}
	// the note offs for what is sounding (and forget it): when the module is bypassed or removed. Returns how many were written.
	virtual int heldOffs(MidiMsg *out, int max) = 0;

private:
	static constexpr unsigned kCap = 1024;
	MidiMsg m_q[kCap];
	std::atomic<unsigned> m_head{0}, m_tail{0};
};

class MidiOutHub {
public:
	static MidiOutHub &get()
	{
		static MidiOutHub h;
		return h;
	}
	~MidiOutHub() { close(); }

	// opened by the worker thread once a module that sends MIDI is in the rack (so that MPC lists the port), and again by any send
	void ensureOpen()
	{
		std::lock_guard<std::mutex> l(m_mu);
		open();
	}
	void send(const MidiMsg &m) // not for the audio thread
	{
		std::lock_guard<std::mutex> l(m_mu);
		if (!open())
			return;
		if (m_file) {
			const unsigned char b[3] = {m.status, m.d1, m.d2};
			std::fwrite(b, 1, 3, m_file);
			std::fflush(m_file);
			return;
		}
		Event e;
		std::memset(&e, 0, sizeof e);
		const uint8_t ch = m.status & 15;
		switch (m.status & 0xF0) {
		case 0x90:
		case 0x80:
			e.type = (m.status & 0xF0) == 0x90 && m.d2 ? kNoteOn : kNoteOff;
			e.note.channel = ch;
			e.note.note = m.d1;
			e.note.velocity = m.d2;
			break;
		case 0xB0:
			e.type = kController;
			e.ctl.channel = ch;
			e.ctl.param = m.d1;
			e.ctl.value = m.d2;
			break;
		case 0xE0:
			e.type = kPitchBend;
			e.ctl.channel = ch;
			e.ctl.value = ((m.d2 << 7) | m.d1) - 8192;
			break;
		default:
			return;
		}
		e.queue = kQueueDirect;
		e.src_port = uint8_t(m_port);
		e.dst_client = kSubscribers;
		e.dst_port = kAllPorts;
		if (m_output(m_seq, &e) >= 0)
			MidiEcho::get().sent(m);
	}
	void close()
	{
		std::lock_guard<std::mutex> l(m_mu);
		if (m_seq && m_closeFn)
			m_closeFn(m_seq);
		if (m_file)
			std::fclose(m_file);
		m_seq = nullptr;
		m_file = nullptr;
		m_tried = false;
	}
	std::string state()
	{
		std::lock_guard<std::mutex> l(m_mu);
		return m_state;
	}

private:
	// snd_seq_event_t (alsa/seq_event.h), 28 bytes: the fields we use, at the offsets the library has them
	static constexpr uint8_t kNoteOn = 6, kNoteOff = 7, kController = 10, kPitchBend = 13, kQueueDirect = 253, kSubscribers = 254, kAllPorts = 253;
	struct Event {
		uint8_t type, flags, tag, queue;
		uint32_t time[2];
		uint8_t src_client, src_port, dst_client, dst_port;
		union {
			struct { uint8_t channel, note, velocity, off_velocity; uint32_t duration; } note;
			struct { uint8_t channel, unused[3]; uint32_t param; int32_t value; } ctl;
		};
	};
	static_assert(sizeof(Event) == 28, "snd_seq_event_t is 28 bytes");

	bool open()
	{
		if (m_seq || m_file)
			return true;
		if (m_tried)
			return false;
		m_tried = true;
		if (const char *sink = std::getenv("MMPC_MIDI_SINK")) {
			m_file = std::fopen(sink, "ab");
			m_state = m_file ? "writing to a file" : "cannot write the file";
			return m_file != nullptr;
		}
		void *lib = dlopen("libasound.so.2", RTLD_NOW | RTLD_LOCAL);
		if (!lib) {
			m_state = "no ALSA library";
			return false;
		}
		auto openFn = reinterpret_cast<int (*)(void **, const char *, int, int)>(dlsym(lib, "snd_seq_open"));
		auto name = reinterpret_cast<int (*)(void *, const char *)>(dlsym(lib, "snd_seq_set_client_name"));
		auto port = reinterpret_cast<int (*)(void *, const char *, unsigned, unsigned)>(dlsym(lib, "snd_seq_create_simple_port"));
		m_output = reinterpret_cast<int (*)(void *, void *)>(dlsym(lib, "snd_seq_event_output_direct"));
		m_closeFn = reinterpret_cast<int (*)(void *)>(dlsym(lib, "snd_seq_close"));
		if (!openFn || !name || !port || !m_output || !m_closeFn) {
			m_state = "ALSA sequencer functions missing";
			return false;
		}
		constexpr int kOutputStream = 1, kNonblock = 1;               // SND_SEQ_OPEN_OUTPUT, SND_SEQ_NONBLOCK
		constexpr unsigned kCaps = 1u | 32u, kType = 2u | (1u << 20); // READ | SUBS_READ; MIDI_GENERIC | APPLICATION
		void *seq = nullptr;
		if (openFn(&seq, "default", kOutputStream, kNonblock) < 0 || !seq) {
			m_state = "cannot open the ALSA sequencer";
			return false;
		}
		name(seq, "ModularMPC");
		const int p = port(seq, "MIDI Out", kCaps, kType);
		if (p < 0) {
			m_closeFn(seq);
			m_state = "cannot create the MIDI port";
			return false;
		}
		m_seq = seq;
		m_port = p;
		m_state = "port ModularMPC / MIDI Out";
		return true;
	}

	std::mutex m_mu;
	void *m_seq = nullptr;
	std::FILE *m_file = nullptr;
	int m_port = 0;
	bool m_tried = false;
	int (*m_output)(void *, void *) = nullptr;
	int (*m_closeFn)(void *) = nullptr;
	std::string m_state;
};

} // namespace cm
