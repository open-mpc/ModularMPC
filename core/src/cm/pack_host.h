// The plugin's side of module packs (pack_abi.h): load <folder>/Packs/*.so once, and hand out their modules as ordinary cm::Modules.
// A pack's module with the id of a built-in one takes its place (how the trial is run). No Packs folder: nothing changes.
// Libraries are never unloaded: modules and the names they point at live in them.
#pragma once
#include <algorithm>
#include <atomic>
#include <cstring>
#include <dirent.h>
#include <dlfcn.h>
#include <memory>
#include <mutex>
#include <string>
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
		m_wires.resize(jacks.size());
		m_plugged.assign(jacks.size(), 0);
		for (size_t i = 0; i < jacks.size(); ++i) {
			m_pack->wire(m_live, uint32_t(i), &m_wires[i]);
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
			if (j.plugged != bool(m_plugged[size_t(i)])) plugIn(i);
			if (!j.plugged) continue;
			const MpkWire &w = m_wires[size_t(i)];
			if (j.net.size() == 1 && j.net[0]->channels == 1) {      // the usual case: one mono cable
				*w.first = j.net[0]->out;
				*w.channels = 1;
				continue;
			}
			const int n = std::clamp(j.netChannels(), 1, MPK_VOICES);
			*w.channels = n;
			*w.first = j.read();
			for (int c = 1; c < n; ++c) w.more[c - 1] = j.readVoice(c);
		}
		for (const int i : m_outs)
			if (jacks[size_t(i)].plugged != bool(m_plugged[size_t(i)])) plugIn(i);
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
	void plugIn(int i)
	{
		m_plugged[size_t(i)] = jacks[size_t(i)].plugged;
		m_pack->plug(m_live, uint32_t(i), m_plugged[size_t(i)]);
	}
	std::vector<MpkWire> m_wires;
	std::vector<char> m_plugged;
	std::vector<int> m_ins, m_outs;
	std::vector<double *> m_controls;
};

inline void loadPacks(const std::string &folder)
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
			void *h = ::dlopen(f.c_str(), RTLD_NOW | RTLD_LOCAL);
			MpkEntry entry = h ? reinterpret_cast<MpkEntry>(::dlsym(h, "mpk_pack")) : nullptr;
			const MpkPack *p = entry ? entry() : nullptr;
			const std::string name = f.substr(dir.size() + 1);
			if (!p) { packs().log.push_back("pack " + name + ": not loaded (" + (h ? "no mpk_pack" : ::dlerror()) + ")"); continue; }
			if (p->abi != MPK_ABI) { packs().log.push_back("pack " + name + ": made for another version"); continue; }
			for (uint32_t i = 0; i < p->count; ++i) packs().modules.push_back({p, i});
			packs().log.push_back("pack " + name + ": " + std::to_string(p->count) + " module(s), first " + (p->count ? p->modules[0].id : "-"));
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
