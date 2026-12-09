// The tests' view of a plugin folder: lay::kType filled with its installed set (skin.set or rackset.txt), pack modules included, so that a
// test can look places, names and jacks up as the plugin does. Needs -I ../core/src.
#pragma once
#include <deque>
#include <dirent.h>
#include <string>
#include <vector>

#include "layout.h"
#include "pack_modules.h"

inline void usePlaces(const std::string &folder)
{
	static std::deque<std::string> keep;
	auto text = [](const std::string &s) { keep.push_back(s); return keep.back().c_str(); };
	if (DIR *d = ::opendir((folder + "/Packs").c_str())) {
		while (const dirent *e = ::readdir(d)) {
			const std::string n = e->d_name;
			if (n.size() <= 12 || n.compare(n.size() - 12, 12, ".module.json")) continue;
			const skin::J m = skin::Parser(skin::readFile(folder + "/Packs/" + n)).parse();
			lay::extras().push_back(cm::layoutOf(m, text(m.at("type").s), text(m.at("id").s), text));
		}
		::closedir(d);
	}
	std::vector<std::string> ids;
	if (!skin::readIds(folder + "/rackset.txt", ids) && !skin::readIds(folder + "/skin.set", ids)) return;
	std::vector<const char *> p;
	for (const std::string &s : ids) p.push_back(s.c_str());
	lay::install(p.data(), int(p.size()));
}
