// The MPC's CV / Gate outputs, as MPC itself feeds them (mpc-vst-plugins docs/CV_OUTPUTS.md): the ALSA rawmidi port "Private"
// of MPC's own card, two control changes on channel 16 per update, CC 2n = the high 7 bits and CC 2n+1 = the low 7 of a 14-bit
// value for slot n. Seen on a Live III for slot 0 only; the other slots' numbers and which jack each drives are NOT yet measured.
// MPC holds the port in append mode, so it is opened the same way: each message goes in whole beside MPC's own. A slot a CV
// track drives is rewritten by MPC every few ms and cannot be shared. Nothing is opened until a value is first sent.
//   MMPC_CV_SINK=<file> (tests): the bytes go to that file instead.
#pragma once

#include <dlfcn.h>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>

namespace cm {

class CvPort {
public:
	static constexpr int kSlots = 8;
	~CvPort() { close(); }

	// value 0..1 of full scale to slot 0..7; sent only when it changes. Not for the audio thread.
	void send(int slot, float value)
	{
		if (slot < 0 || slot >= kSlots)
			return;
		const int x = int(value * 16383.0f + 0.5f);
		if (m_used[slot] && x == m_last[slot])
			return;
		if (!open())
			return;
		const unsigned char msg[6] = {0xBF, static_cast<unsigned char>(2 * slot), static_cast<unsigned char>(x >> 7 & 0x7F),
		                              0xBF, static_cast<unsigned char>(2 * slot + 1), static_cast<unsigned char>(x & 0x7F)};
		if (write(msg, sizeof msg)) { // (a full buffer: tried again next time)
			m_used[slot] = true;
			m_last[slot] = x;
		}
	}
	// a slot no channel drives any more: left at 0 V
	void release(int slot)
	{
		if (slot >= 0 && slot < kSlots && m_used[slot]) {
			send(slot, 0.f);
			m_used[slot] = false;
		}
	}
	void close()
	{
		for (int s = 0; s < kSlots; ++s)
			release(s);
		if (m_midi && m_close)
			m_close(m_midi);
		if (m_file)
			std::fclose(m_file);
		m_midi = nullptr;
		m_file = nullptr;
		m_tried = false;
	}
	const std::string &state() const { return m_state; } // for the log

private:
	bool open()
	{
		if (m_midi || m_file)
			return true;
		if (m_tried)
			return false;
		m_tried = true;
		if (const char *sink = std::getenv("MMPC_CV_SINK")) {
			m_file = std::fopen(sink, "ab");
			m_state = m_file ? "writing to a file" : "cannot write the file";
			return m_file != nullptr;
		}
		void *lib = dlopen("libasound.so.2", RTLD_NOW | RTLD_LOCAL);
		if (!lib) {
			m_state = "no ALSA library";
			return false;
		}
		const std::string name = find(lib);
		if (name.empty()) {
			m_state = "no CV port on this machine";
			return false;
		}
		auto openFn = reinterpret_cast<int (*)(void **, void **, const char *, int)>(dlsym(lib, "snd_rawmidi_open"));
		m_write = reinterpret_cast<long (*)(void *, const void *, size_t)>(dlsym(lib, "snd_rawmidi_write"));
		m_close = reinterpret_cast<int (*)(void *)>(dlsym(lib, "snd_rawmidi_close"));
		constexpr int kAppend = 1, kNonblock = 2; // SND_RAWMIDI_APPEND | SND_RAWMIDI_NONBLOCK
		const int err = openFn && m_write && m_close ? openFn(nullptr, &m_midi, name.c_str(), kAppend | kNonblock) : -1;
		if (err < 0) {
			m_midi = nullptr;
			m_state = "cannot open " + name + " (" + std::to_string(err) + ")";
			return false;
		}
		m_state = "open: " + name;
		return true;
	}
	// "hw:c,d,s" of the output named Private, on a card that also has one named Public (MPC's own)
	static std::string find(void *lib)
	{
		auto next = reinterpret_cast<int (*)(int *)>(dlsym(lib, "snd_card_next"));
		auto ctlOpen = reinterpret_cast<int (*)(void **, const char *, int)>(dlsym(lib, "snd_ctl_open"));
		auto ctlClose = reinterpret_cast<int (*)(void *)>(dlsym(lib, "snd_ctl_close"));
		auto nextDev = reinterpret_cast<int (*)(void *, int *)>(dlsym(lib, "snd_ctl_rawmidi_next_device"));
		auto info = reinterpret_cast<int (*)(void *, void *)>(dlsym(lib, "snd_ctl_rawmidi_info"));
		auto size = reinterpret_cast<size_t (*)()>(dlsym(lib, "snd_rawmidi_info_sizeof"));
		auto setDevice = reinterpret_cast<void (*)(void *, unsigned)>(dlsym(lib, "snd_rawmidi_info_set_device"));
		auto setSub = reinterpret_cast<void (*)(void *, unsigned)>(dlsym(lib, "snd_rawmidi_info_set_subdevice"));
		auto setStream = reinterpret_cast<void (*)(void *, int)>(dlsym(lib, "snd_rawmidi_info_set_stream"));
		auto subName = reinterpret_cast<const char *(*)(const void *)>(dlsym(lib, "snd_rawmidi_info_get_subdevice_name"));
		auto subCount = reinterpret_cast<unsigned (*)(const void *)>(dlsym(lib, "snd_rawmidi_info_get_subdevices_count"));
		if (!next || !ctlOpen || !ctlClose || !nextDev || !info || !size || !setDevice || !setSub || !setStream || !subName || !subCount)
			return "";
		void *i = std::calloc(1, size());
		std::string found;
		for (int card = -1; found.empty() && next(&card) == 0 && card >= 0;) {
			void *ctl = nullptr;
			char hw[32];
			std::snprintf(hw, sizeof hw, "hw:%d", card);
			if (ctlOpen(&ctl, hw, 0) < 0)
				continue;
			for (int dev = -1; found.empty() && nextDev(ctl, &dev) == 0 && dev >= 0;) {
				std::string mine;
				bool mpc = false;
				unsigned count = 1;
				for (unsigned sub = 0; sub < count; ++sub) {
					std::memset(i, 0, size());
					setDevice(i, unsigned(dev));
					setSub(i, sub);
					setStream(i, 0); // output
					if (info(ctl, i) < 0)
						break;
					count = subCount(i);
					const std::string n = subName(i);
					if (n.find("Public") != std::string::npos)
						mpc = true;
					if (n.find("Private") != std::string::npos)
						mine = std::string(hw) + "," + std::to_string(dev) + "," + std::to_string(sub);
				}
				if (mpc)
					found = mine;
			}
			ctlClose(ctl);
		}
		std::free(i);
		return found;
	}
	bool write(const unsigned char *b, size_t n)
	{
		if (m_file) {
			const bool ok = std::fwrite(b, 1, n, m_file) == n;
			std::fflush(m_file);
			return ok;
		}
		return m_write(m_midi, b, n) == long(n);
	}

	void *m_midi = nullptr;
	long (*m_write)(void *, const void *, size_t) = nullptr;
	int (*m_close)(void *) = nullptr;
	FILE *m_file = nullptr;
	bool m_tried = false, m_used[kSlots] = {};
	int m_last[kSlots] = {};
	std::string m_state = "not used";
};

} // namespace cm
