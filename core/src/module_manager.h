// Which module types this copy of ModularMPC carries, and changing that: the model behind the MODULES tab.
//
//  - The catalog is the store the build writes (<plugin folder>/Store/store.json); the installed set is rackset.txt (one id a line,
//    in the skin's order; no file: every module in the store).
//  - At most `kLimit` module types are installed (the skin's widget count sets load and tab-switch time on the device: measured
//    2026-12-05, tests/widget-scale). Types are counted, not instances: five VCOs in a rack cost one.
//  - A catalog (pack_download.h) adds modules that can be downloaded; they are listed, not installable until their pack is here.
//  - Changes are queued (add / remove), then apply() composes the skin once (core/src/skin_compose.h) and writes it; MPC reads a
//    plugin's skin when the plugin is added to a track, so the user re-adds the plugin to see it (needsReadd()).
//  - Nothing here touches the audio thread, and a failed apply leaves the old skin and rackset.txt as they were.
#pragma once

#include <algorithm>
#include <mutex>
#include <string>
#include <vector>

#include "pack_download.h"
#include "pack_store.h"
#include "skin_compose.h"

namespace mm {

constexpr int kLimit = 64;

struct Module {
	std::string type;      // the store's name for it ("110", "MIDI-CV")
	std::string id;        // the stable id ("sysm100.110")
	std::string family;
	std::vector<std::string> categories;
	std::string name, sentence;                          // the full name ("Voltage controlled oscillator") and one sentence
	double units = 1;                                    // width in units
	std::vector<std::string> controls, inputs, outputs;  // as the card names them
	bool installed = false;
	bool queued = false;   // a change is waiting: an install if not installed, a removal if installed
	std::string pack;      // a module the catalog offers and this folder does not have yet: its pack (else empty)
	size_t packSize = 0;
	int picture = 0;       // its card picture on the page: 1.. in the skin's order, 0 none
	bool remote() const { return !pack.empty(); }
};

class Manager {
public:
	explicit Manager(std::string folder, int limit = kLimit) : folder_(std::move(folder)), limit_(limit) {}

	// What the downloads offer (pack_download.h); the next load() lists those not here.
	void setCatalog(std::vector<dl::Pack> c) { std::lock_guard<std::mutex> l(mu_); catalog_ = std::move(c); }

	// Reads the store and the installed set. False (and error()) if the store is missing or unreadable. Queued changes are kept.
	bool load()
	{
		std::lock_guard<std::mutex> l(mu_);
		std::vector<std::string> queued;
		for (const Module &m : mods_)
			if (m.queued) queued.push_back(m.id);
		try {
			st_ = skin::loadStore(folder_ + "/Store");
			const std::vector<std::string> fromPacks = skin::mergePacks(st_); // modules added by packs (pack_store.h)
			mods_.clear();
			const skin::J &pm = st_.s.at("picker").at("modules");
			for (const skin::J &t : st_.s.at("order").a) {
				Module m;
				m.type = t.s;
				m.id = st_.s.at("modules").at(t.s).at("id").s;
				m.family = pm.at(t.s).at("family").s;
				m.categories = skin::strList(pm.at(t.s).at("categories"));
				const skin::J &pj = pm.at(t.s);
				if (pj.has("name")) {
					m.name = pj.at("name").s;
					m.sentence = pj.at("sentence").s;
					m.units = pj.at("units").t == skin::J::Real ? pj.at("units").d : double(pj.at("units").i);
					m.controls = skin::strList(pj.at("controls"));
					m.inputs = skin::strList(pj.at("inputs"));
					m.outputs = skin::strList(pj.at("outputs"));
				}
				m.picture = int(mods_.size()) + 1;
				mods_.push_back(std::move(m));
			}
			// the card pictures are those of the skin MPC has read: keep the numbers it was composed with
			if (!pictures_.empty())
				for (Module &m : mods_) { const auto at = std::find(pictures_.begin(), pictures_.end(), m.id); m.picture = at == pictures_.end() ? 0 : int(at - pictures_.begin()) + 1; }
			else
				for (const Module &m : mods_) pictures_.push_back(m.id);
			std::vector<std::string> ids;
			if (!readSet(ids)) {
				if (loaded_) ids = order_; // a load after a download: what the skin shows stays the set until the user applies another
				else for (const Module &m : mods_)   // no set chosen yet: the modules the plugin came with (a downloaded pack's are installed by the user)
					if (std::find(fromPacks.begin(), fromPacks.end(), m.id) == fromPacks.end()) ids.push_back(m.id);
			}
			for (Module &m : mods_) m.installed = std::find(ids.begin(), ids.end(), m.id) != ids.end();
			order_ = ids;
			for (const dl::Pack &p : catalog_)
				for (const dl::Remote &r : p.modules) {
					bool here = false;
					for (const Module &m : mods_) here = here || m.id == r.id || m.type == r.type;
					if (here) continue;
					Module m;
					m.type = r.type;
					m.id = r.id;
					m.family = r.series;
					m.categories = r.categories;
					m.name = r.name;
					m.sentence = r.sentence;
					m.units = r.units;
					m.controls = r.controls;
					m.inputs = r.inputs;
					m.outputs = r.outputs;
					m.pack = p.pack;
					m.packSize = p.size;
					mods_.push_back(std::move(m));
				}
			for (Module &m : mods_) m.queued = !m.remote() && std::find(queued.begin(), queued.end(), m.id) != queued.end();
			loaded_ = true;
			err_.clear();
		} catch (const std::exception &e) {
			loaded_ = false;
			err_ = e.what();
		}
		return loaded_;
	}
	bool loaded() const { return loaded_; }
	const std::string &error() const { return err_; }

	std::vector<Module> modules() const { std::lock_guard<std::mutex> l(mu_); return mods_; }
	int installedCount() const { std::lock_guard<std::mutex> l(mu_); return countLocked(false); }
	int limit() const { return limit_; }
	// After the queued changes: the installed count the user would have, and what is left of the allowance.
	int afterCount() const { std::lock_guard<std::mutex> l(mu_); return countLocked(true); }
	int free() const { return limit_ - afterCount(); }
	int pending() const { std::lock_guard<std::mutex> l(mu_); int n = 0; for (const Module &m : mods_) n += m.queued; return n; }
	bool needsReadd() const { return readd_; }

	// Queue an install or a removal; false if the id is unknown, or it would pass the allowance (nothing is queued then).
	bool queueInstall(const std::string &id)
	{
		std::lock_guard<std::mutex> l(mu_);
		Module *m = find(id);
		if (!m || m->remote()) return false;
		if (m->installed) { m->queued = false; return true; }         // (cancels a queued removal)
		if (!m->queued && countLocked(true) >= limit_) return false;
		m->queued = true;
		return true;
	}
	bool queueRemove(const std::string &id)
	{
		std::lock_guard<std::mutex> l(mu_);
		Module *m = find(id);
		if (!m) return false;
		if (!m->installed) { m->queued = false; return true; }        // (cancels a queued install)
		m->queued = true;
		return true;
	}
	void clearQueue() { std::lock_guard<std::mutex> l(mu_); for (Module &m : mods_) m.queued = false; }

	// Composes and writes the skin for the set the queue makes; the installed set and the queue change only if that worked.
	bool apply()
	{
		std::lock_guard<std::mutex> l(mu_);
		if (!loaded_) return false;
		std::vector<std::string> ids;
		for (const std::string &id : order_) { // (the skin's order: kept, so places don't move)
			const Module *m = findConst(id);
			if (m && !(m->installed && m->queued)) ids.push_back(id);
		}
		for (const Module &m : mods_)
			if (!m.installed && m.queued) ids.push_back(m.id);
		if (int(ids.size()) > limit_) { err_ = "over the allowance"; return false; }
		try {
			skin::write(st_, ids, folder_ + "/Plugin Skins", folder_ + "/rackset.txt");
		} catch (const std::exception &e) {
			err_ = e.what();
			return false;
		}
		for (Module &m : mods_) {
			m.installed = std::find(ids.begin(), ids.end(), m.id) != ids.end();
			m.queued = false;
		}
		order_ = ids;
		readd_ = true;
		err_.clear();
		return true;
	}

private:
	std::string folder_;
	int limit_;
	skin::Store st_;
	std::vector<Module> mods_;
	std::vector<dl::Pack> catalog_;
	std::vector<std::string> pictures_; // ids in the order the skin's card pictures are numbered
	std::vector<std::string> order_; // installed ids in the skin's order
	bool loaded_ = false, readd_ = false;
	std::string err_;
	mutable std::mutex mu_;

	Module *find(const std::string &id) { for (Module &m : mods_) if (m.id == id) return &m; return nullptr; }
	const Module *findConst(const std::string &id) const { for (const Module &m : mods_) if (m.id == id) return &m; return nullptr; }
	int countLocked(bool withQueue) const
	{
		int n = 0;
		for (const Module &m : mods_) n += withQueue ? (m.installed != m.queued) : m.installed;
		return n;
	}
	bool readSet(std::vector<std::string> &ids) const
	{
		FILE *f = std::fopen((folder_ + "/rackset.txt").c_str(), "r");
		if (!f) return false;
		char line[128];
		while (std::fgets(line, sizeof line, f)) {
			std::string s(line);
			while (!s.empty() && (s.back() == '\n' || s.back() == '\r' || s.back() == ' ')) s.pop_back();
			if (!s.empty() && s[0] != '#') ids.push_back(s);
		}
		std::fclose(f);
		return true;
	}
};

} // namespace mm
