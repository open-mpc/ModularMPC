// The plugin's side of module packs (pack_abi.h): load <folder>/Packs/*.so once, and hand out their modules as ordinary cm::Modules.
// A pack's module with the id of a built-in one takes its place (how the trial is run). No Packs folder: nothing changes.
// Libraries are never unloaded: modules and the names they point at live in them.
#pragma once
#include <algorithm>
#include <atomic>
#include <cstdio>
#include <cstring>
#include <functional>
#include <dirent.h>
#include <dlfcn.h>
#include <elf.h>
#include <link.h>
#include <memory>
#include <mutex>
#include <string>
#include <unistd.h>
#include <vector>

#include "module.h"
#include "pack_abi.h"

namespace cm {

struct PackEntry { const MpkPack *pack; uint32_t index; };

struct Packs {
	std::once_flag once;
	std::vector<PackEntry> modules;
	std::vector<std::string> log;                 // what happened, for the plugin's log
	std::atomic<bool> audio{false};               // a pack module has been ticked
};
inline Packs &packs()
{
	static Packs &p = *new Packs();
	return p;
}

class PackModule : public Module {
public:
	PackModule(const MpkPack *pack, uint32_t index) : m_pack(pack), m_info(pack->modules[index]), m_live(pack->create(index))
	{
		for (int i = 0; i < m_info.nJacks; ++i)
			m_info.jacks[i].output ? addOut(m_info.jacks[i].name) : addIn(m_info.jacks[i].name);
		for (int i = 0; i < m_info.nControls; ++i) addControl(m_info.controls[i].name, m_info.controls[i].value, m_info.controls[i].steps);
		for (int i = 0; i < m_info.nLamps; ++i) lampNames.push_back(m_info.lamps[i]);
		for (int g = 0, at = 0; g < m_info.nLinks; ++g) {
			const int n = m_info.links[at++];
			links.emplace_back(m_info.links + at, m_info.links + at + n);
			at += n;
		}
		m_wires.resize(jacks.size() * MPK_CABLES);
		m_state.assign(jacks.size(), 0);
		for (size_t i = 0; i < jacks.size(); ++i) {
			for (int k = 0; k < (jacks[i].isOutput ? 1 : MPK_CABLES); ++k) m_pack->wire(m_live, uint32_t(i), uint32_t(k), &m_wires[size_t(k) * jacks.size() + i]);
			(jacks[i].isOutput ? m_outs : m_ins).push_back(int(i));
		}
		for (size_t i = 0; i < controls.size(); ++i) m_controls.push_back(m_pack->control(m_live, uint32_t(i)));
	}
	~PackModule() override { m_pack->destroy(m_live); }
	const char *type() const override { return m_info.type; }
	int oversample() const override { return m_info.oversample; }
	void prepare(double fs) override { m_pack->prepare(m_live, fs); }
	void seed(unsigned s) override { m_pack->seed(m_live, s); }
	unsigned lamps() const override { return m_pack->lamps(m_live); }
	void tick(const Bus &bus) override
	{
		for (size_t i = 0; i < m_controls.size(); ++i) *m_controls[i] = controls[i].value;
		for (const int i : m_ins) {
			const Jack &j = jacks[size_t(i)];
			const int n = j.plugged ? int(std::min<size_t>(j.net.size(), MPK_CABLES)) : 0;
			if (m_state[size_t(i)] != (j.plugged ? 1 + n : 0)) plugIn(i, n);
			const MpkWire *w = &m_wires[size_t(i)];
			for (int k = 0; k < n; ++k, w += jacks.size()) {
				const Jack &s = *j.net[size_t(k)];
				*w->first = s.out;
				*w->channels = s.channels;
				for (int c = 1; c < s.channels && c < MPK_VOICES; ++c) w->more[c - 1] = s.more[c - 1];
			}
		}
		for (const int i : m_outs)
			if (m_state[size_t(i)] != (jacks[size_t(i)].plugged ? 1 : 0)) plugIn(i, 0);
		const double b[3] = {bus.cv, bus.gate, bus.trig};
		m_pack->tick(m_live, b);
		for (const int i : m_outs) {
			Jack &j = jacks[size_t(i)];
			const MpkWire &w = m_wires[size_t(i)];
			j.out = *w.first;
			j.channels = *w.channels;
			for (int c = 1; c < j.channels && c < MPK_VOICES; ++c) j.more[c - 1] = w.more[c - 1];
		}
		if (!packs().audio.load(std::memory_order_relaxed)) packs().audio.store(true, std::memory_order_relaxed);
	}

private:
	const MpkPack *m_pack;
	const MpkModule &m_info;
	void *m_live;
	void plugIn(int i, int cables) // tells the pack when a jack's cables change
	{
		const int state = jacks[size_t(i)].plugged ? 1 + cables : 0;
		if (state == m_state[size_t(i)]) return;
		m_state[size_t(i)] = state;
		m_pack->plug(m_live, uint32_t(i), jacks[size_t(i)].plugged, cables);
	}
	std::vector<MpkWire> m_wires;
	std::vector<int> m_state;
	std::vector<int> m_ins, m_outs;
	std::vector<double *> m_controls;
};

// True if the file is an ELF library for this processor with all the parts its headers name inside it.
inline bool intactLibrary(const std::string &path)
{
	FILE *f = std::fopen(path.c_str(), "rb");
	if (!f) return false;
	std::fseek(f, 0, SEEK_END);
	const long long size = std::ftell(f);
	ElfW(Ehdr) h {};
	std::fseek(f, 0, SEEK_SET);
	bool ok = size > (long long)sizeof h && std::fread(&h, sizeof h, 1, f) == 1 && !std::memcmp(h.e_ident, ELFMAG, SELFMAG)
	          && h.e_ident[EI_CLASS] == (sizeof(void *) == 8 ? ELFCLASS64 : ELFCLASS32) && h.e_type == ET_DYN && h.e_phentsize == sizeof(ElfW(Phdr));
#if defined(__aarch64__)
	ok = ok && h.e_machine == EM_AARCH64;
#elif defined(__arm__)
	ok = ok && h.e_machine == EM_ARM;
#elif defined(__x86_64__)
	ok = ok && h.e_machine == EM_X86_64;
#endif
	ok = ok && (long long)(h.e_shoff + (unsigned long long)h.e_shnum * h.e_shentsize) <= size && (long long)(h.e_phoff + (unsigned long long)h.e_phnum * h.e_phentsize) <= size;
	for (int i = 0; ok && i < h.e_phnum; ++i) {
		ElfW(Phdr) p {};
		ok = !std::fseek(f, long(h.e_phoff + (size_t)i * sizeof p), SEEK_SET) && std::fread(&p, sizeof p, 1, f) == 1 && (long long)(p.p_offset + p.p_filesz) <= size;
	}
	std::fclose(f);
	return ok;
}

// The bounds the rack was built to (lay::kJacks, kControls and the panel's lamps).
constexpr int kPackJacks = 48, kPackControls = 32, kPackLamps = 8, kPackModules = 64;

// Why a pack's module cannot be used, or "" if it can. `builtin` (may be empty) gives the module of this id already in the plugin: a
// replacement has to have the same jacks and controls in the same order, since patches and cables hold their numbers.
inline std::string packFault(const MpkModule &m, const std::function<std::unique_ptr<Module>(const std::string &)> &builtin)
{
	auto text = [](const char *s) { return s && s[0] && ::strnlen(s, 64) < 64; };
	if (!text(m.id) || !text(m.type)) return "a module with no id or type";
	const std::string who = m.id;
	if (m.oversample < 0 || m.oversample > 2) return who + ": rate " + std::to_string(m.oversample);
	if (m.nJacks < 0 || m.nJacks > kPackJacks || (m.nJacks && !m.jacks)) return who + ": " + std::to_string(m.nJacks) + " jacks";
	if (m.nControls < 0 || m.nControls > kPackControls || (m.nControls && !m.controls)) return who + ": " + std::to_string(m.nControls) + " controls";
	if (m.nLamps < 0 || m.nLamps > kPackLamps || (m.nLamps && !m.lamps)) return who + ": " + std::to_string(m.nLamps) + " lamps";
	for (int i = 0; i < m.nJacks; ++i)
		if (!text(m.jacks[i].name)) return who + ": a jack with no name";
	for (int i = 0; i < m.nControls; ++i)
		if (!text(m.controls[i].name) || m.controls[i].steps < 0 || m.controls[i].steps > 64) return who + ": a bad control";
	if (m.nLinks < 0 || m.nLinks > kPackJacks || (m.nLinks && !m.links)) return who + ": bad internal wiring";
	for (int g = 0, at = 0; g < m.nLinks; ++g) {
		const int n = m.links[at++];
		if (n < 0 || n > m.nJacks) return who + ": bad internal wiring";
		for (int k = 0; k < n; ++k, ++at)
			if (m.links[at] < 0 || m.links[at] >= m.nJacks) return who + ": bad internal wiring";
	}
	if (const std::unique_ptr<Module> own = builtin ? builtin(who) : nullptr) {
		bool same = int(own->jacks.size()) == m.nJacks && int(own->controls.size()) == m.nControls && int(own->lampNames.size()) == m.nLamps;
		for (int i = 0; same && i < m.nJacks; ++i) same = !std::strcmp(own->jacks[size_t(i)].name, m.jacks[i].name) && own->jacks[size_t(i)].isOutput == (m.jacks[i].output != 0);
		for (int i = 0; same && i < m.nControls; ++i) same = !std::strcmp(own->controls[size_t(i)].name, m.controls[i].name) && own->controls[size_t(i)].steps == m.controls[i].steps;
		if (!same) return who + ": jacks or controls differ from the module it replaces";
	}
	return "";
}

inline void loadPacks(const std::string &folder, const std::function<std::unique_ptr<Module>(const std::string &)> &builtin = {})
{
	std::call_once(packs().once, [&] {
		const std::string dir = folder + "/Packs";
		DIR *d = ::opendir(dir.c_str());
		if (!d) return;
#if defined(__aarch64__)
		const std::string suffix = "-arm64.so";
#elif defined(__arm__)
		const std::string suffix = "-arm32.so";
#else
		const std::string suffix = "-native.so";
#endif
		std::vector<std::string> files;
		while (const dirent *e = ::readdir(d)) {
			const std::string n = e->d_name;
			if (n.size() > suffix.size() && n.compare(n.size() - suffix.size(), suffix.size(), suffix) == 0) files.push_back(dir + "/" + n);
		}
		::closedir(d);
		std::sort(files.begin(), files.end());
		for (const std::string &f : files) {
			// A pack that takes MPC down while loading would do so at every start. So a mark is left while it loads; a pack whose mark is
			// still there crashed last time and is left alone (delete the .failed file to try it again).
			const std::string mark = f + ".failed";
			if (::access(mark.c_str(), F_OK) == 0) { packs().log.push_back("pack " + f.substr(dir.size() + 1) + ": skipped, it failed while loading before"); continue; }
			if (FILE *m = std::fopen(mark.c_str(), "w")) std::fclose(m);
			// A cut-off file (a download that stopped) can kill the process inside the system's loader, so its shape is checked first.
			if (!intactLibrary(f)) { packs().log.push_back("pack " + f.substr(dir.size() + 1) + ": not a whole library for this processor"); std::remove(mark.c_str()); continue; }
			void *h = ::dlopen(f.c_str(), RTLD_NOW | RTLD_LOCAL);
			MpkEntry entry = h ? reinterpret_cast<MpkEntry>(::dlsym(h, "mpk_pack")) : nullptr;
			const MpkPack *p = entry ? entry() : nullptr;
			const std::string name = f.substr(dir.size() + 1);
			std::string fault;
			if (!p) fault = std::string("not loaded (") + (h ? "no mpk_pack" : ::dlerror()) + ")";
			else if (p->abi != MPK_ABI) fault = "made for another version";
			else if (!p->count || p->count > uint32_t(kPackModules) || !p->modules || !p->create || !p->destroy || !p->prepare || !p->seed || !p->wire || !p->plug ||
			         !p->control || !p->tick || !p->lamps) fault = "an incomplete pack";
			int added = 0;
			std::string firstId;
			for (uint32_t i = 0; fault.empty() && i < p->count; ++i) {
				std::string bad = packFault(p->modules[i], builtin);
				for (const PackEntry &e : packs().modules)
					if (bad.empty() && !std::strcmp(e.pack->modules[e.index].id, p->modules[i].id)) bad = std::string(p->modules[i].id) + ": already in another pack";
				if (bad.empty()) {          // make one, run it a moment, throw it away: a pack that cannot do this must not get into a rack
					if (void *live = p->create(i)) {
						double nothing[3] = {};
						p->prepare(live, 96000.0);
						for (int n = 0; n < 64; ++n) p->tick(live, nothing);
						p->destroy(live);
					} else bad = std::string(p->modules[i].id) + ": could not be made";
				}
				if (bad.empty()) { packs().modules.push_back({p, i}); if (!added++) firstId = p->modules[i].id; }
				else packs().log.push_back("pack " + name + ": " + bad);
			}
			packs().log.push_back("pack " + name + ": " + (fault.empty() ? std::to_string(added) + " module(s)" + (added ? std::string(", first ") + firstId : "") : fault));
			std::remove(mark.c_str());
		}
	});
}

// the pack's module of this id, if a pack has one
inline std::unique_ptr<Module> makeFromPack(const std::string &id)
{
	for (const PackEntry &e : packs().modules)
		if (id == e.pack->modules[e.index].id) return std::make_unique<PackModule>(e.pack, e.index);
	return nullptr;
}

} // namespace cm
