// Reads the layouts of pack modules (Packs/*.module.json) into the rack's catalog (lay::extras), so that a module the plugin was not built
// with can be placed, patched and played. Include after layout.h; call after cm::loadPacks (the library must have the module).
#pragma once
#include <algorithm>
#include <cstring>
#include <deque>
#include <dirent.h>
#include <string>
#include <vector>

#include "pack_store.h"

namespace cm {

inline void loadPackLayouts(const std::string &folder)
{
	static bool done = false;
	if (done) return;
	done = true;
	const std::string dir = folder + "/Packs";
	std::vector<std::string> files;
	if (DIR *d = ::opendir(dir.c_str())) {
		while (const dirent *e = ::readdir(d)) {
			const std::string n = e->d_name;
			if (n.size() > 12 && n.compare(n.size() - 12, 12, ".module.json") == 0) files.push_back(dir + "/" + n);
		}
		::closedir(d);
	}
	std::sort(files.begin(), files.end());
	static std::deque<std::string> &keep = *new std::deque<std::string>(); // the strings lay::Type points at
	auto text = [&](const std::string &s) { keep.push_back(s); return keep.back().c_str(); };
	for (const std::string &file : files) {
		const std::string name = file.substr(dir.size() + 1);
		try {
			const skin::J m = skin::Parser(skin::readFile(file)).parse();
			const std::string id = m.at("id").s, type = m.at("type").s;
			const std::unique_ptr<Module> dsp = makeFromPack(id);
			if (!dsp) { packs().log.push_back(name + ": no library has " + id); continue; }
			bool taken = false;
			for (int c = 0; c < lay::kCatalogSize; ++c) taken = taken || id == lay::kCatalog[c].id || type == lay::kCatalog[c].name;
			for (const lay::Type &t : lay::extras()) taken = taken || id == t.id || type == t.name;
			if (taken) { packs().log.push_back(name + ": " + type + " is already there"); continue; }
			const skin::J &l = m.at("layout");
			auto real = [](const skin::J &v) { return float(v.t == skin::J::Real ? v.d : double(v.i)); };
			lay::Type t{};
			t.name = text(type);
			t.id = text(id);
			t.halves = l.at("halves").num();
			t.numJacks = int(l.at("jacks").size());
			t.numControls = int(l.at("controls").size());
			t.numBanks = int(l.at("banks").size());
			if (t.halves < 1 || t.halves > 16 || t.numJacks != int(dsp->jacks.size()) || t.numControls != int(dsp->controls.size()) || t.numJacks > lay::kJacks ||
			    t.numControls > lay::kControls || t.numBanks > lay::kBanks) { packs().log.push_back(name + ": the card does not match the module"); continue; }
			for (int i = 0; i < t.numJacks; ++i) t.jacks[i] = {real(l.at("jacks").at(size_t(i)).at(0)), real(l.at("jacks").at(size_t(i)).at(1))};
			for (int i = 0; i < t.numControls; ++i) {
				const skin::J &c = l.at("controls").at(size_t(i));
				t.controls[i] = {lay::CtlKind(std::clamp(c.at(0).num(), 0, 3)), {real(c.at(1)), real(c.at(2))}, text(c.at(3).s), text(c.at(4).s)};
			}
			for (int b = 0; b < t.numBanks; ++b) {
				const skin::J &bk = l.at("banks").at(size_t(b));
				t.banks[b] = {text(bk.at(0).s), real(bk.at(1)), real(bk.at(2)), int(std::min<size_t>(bk.at(3).size(), lay::kQ)), {}};
				for (int i = 0; i < t.banks[b].n; ++i) t.banks[b].ctl[i] = bk.at(3).at(size_t(i)).num();
				for (int i = 0; i < t.banks[b].n; ++i)
					if (t.banks[b].ctl[i] < -1 || t.banks[b].ctl[i] >= t.numControls) throw std::runtime_error("a Q-Link on a control that is not there");
			}
			lay::extras().push_back(t);
			packModuleFiles().push_back(file);
			packs().log.push_back(name + ": " + type + " added to the catalog");
		} catch (const std::exception &e) {
			packs().log.push_back(name + ": not read (" + e.what() + ")");
		}
	}
}

} // namespace cm
