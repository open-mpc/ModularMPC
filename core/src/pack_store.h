// A module pack's screen parts, merged into the store the build wrote. A pack brings, beside its library (cm/pack_abi.h):
//   Packs/<name>.module.json     its layout and the store entries below (core/tools/make_pack.py writes it)
//   Plugin Skins/<pictures>      what those entries draw
//   Store/cells/<key>.rgba       its cell in the rack bar
// Only files whose module the packs' libraries actually provide are used (listed by cm::packModuleFiles(), filled at load).
#pragma once
#include <string>
#include <sys/stat.h>
#include <vector>

#include "skin_compose.h"

namespace cm {
inline std::vector<std::string> &packModuleFiles()      // the accepted .module.json files, full paths
{
	static std::vector<std::string> &v = *new std::vector<std::string>();
	return v;
}
} // namespace cm

namespace skin {

inline J *member(J &o, const std::string &k)
{
	for (auto &kv : o.o)
		if (kv.first == k) return &kv.second;
	return nullptr;
}

// Throws unless the entry has everything the Modules page and the composer will read, in the shape they read it: one bad pack must not
// stop the page, or write a skin MPC cannot read.
inline void checkEntry(const J &m, const Store &st)
{
	auto need = [](bool ok, const char *what) { if (!ok) throw std::runtime_error(what); };
	auto strings = [&](const J &a) {
		need(a.t == J::Arr, "not a list");
		for (const J &x : a.a) need(x.t == J::Str, "not a name");
	};
	auto word = [&](const J &v) { need(v.t == J::Str && !v.s.empty() && v.s.size() < 200, "not a word"); };
	auto widgets = [&](const std::string &text) { // a run of widgets as JSON, as it will sit in the skin
		std::string t = "[" + text + "]";
		for (size_t at = t.find("{TI}"); at != std::string::npos; at = t.find("{TI}", at)) t.replace(at, 4, "1");
		int depth = 0;
		bool in = false;
		for (size_t i = 0; i < t.size(); ++i) {
			const char c = t[i];
			if (in) { if (c == '\\') ++i; else if (c == '"') in = false; continue; }
			if (c == '"') in = true;
			else if (c == '[' || c == '{') need(++depth < 40, "too deep");
			else if (c == ']' || c == '}') need(--depth >= 0, "unbalanced");
		}
		need(depth == 0 && !in, "unbalanced");
		const J v = Parser(t).parse();
		for (const J &w : v.a) need(w.t == J::Obj && w.has("componentData") && w.has("bounds"), "not a widget");
	};
	word(m.at("type"));
	word(m.at("id"));
	need(m.at("type").s.size() < 24 && m.at("id").s.size() < 64 && m.at("id").s.find_first_of("\n\r ") == std::string::npos && m.at("type").s != "Empty", "bad name");
	const J &frags = m.at("frags");
	for (const char *layer : {"art", "lamp", "jack", "ctl", "focus", "dim"}) {
		need(frags.at(layer).t == J::Arr && int(frags.at(layer).size()) == st.s.at("cols").num(), "columns");
		for (const J &p : frags.at(layer).a) {
			need(p.t == J::Str, "not widgets");
			if (!p.s.empty()) widgets(p.s);
		}
	}
	const J &info = m.at("info");
	for (const char *k : {"family", "shown", "id", "name"}) word(info.at(k));
	need(info.at("sentence").t == J::Str, "no sentence");
	need(info.at("units").t == J::Int || info.at("units").t == J::Real, "no width");
	for (const char *k : {"categories", "controls", "inputs", "outputs"}) strings(info.at(k));
	need(info.at("shown").s == m.at("type").s, "shown as another module");
	word(m.at("cell"));
	need(m.at("cell").s.find('/') == std::string::npos, "bad cell name");
	const J &cell = st.s.at("cell");
	need(readFile(st.dir + "/cells/" + m.at("cell").s + ".rgba").size() == size_t(cell.at(0).num()) * size_t(2 * cell.at(1).num()) * 4, "cell picture");
	const J &tile = m.at("images").at("tile").at(m.at("type").s);
	strings(tile);
	need(tile.size() == 2, "tile");
	if (!st.s.at("picker").at("images").at("chip").has(info.at("family").s)) {
		const J &chip = m.at("images").at("chip").at(info.at("family").s);
		strings(chip);
		need(chip.size() == 2, "chip");
	}
	if (m.has("definitions")) {
		need(m.at("definitions").t == J::Arr, "definitions");
		for (const J &d : m.at("definitions").a) word(d.at("key"));
	}
}

// Adds each accepted pack module to the store. Returns the ids added. A file that does not read, or whose type is already there, is left out.
inline std::vector<std::string> mergePacks(Store &st)
{
	std::vector<std::string> added;
	for (const std::string &file : cm::packModuleFiles()) {
		try {
			const J m = Parser(readFile(file)).parse();
			const std::string type = m.at("type").s, id = m.at("id").s;
			J *modules = member(st.s, "modules"), *frags = member(st.s, "frags"), *picker = member(st.s, "picker"), *cells = member(st.s, "cells"),
			  *order = member(st.s, "order");
			if (!modules || !frags || !picker || !cells || !order || modules->has(type)) continue;
			J *pm = member(*picker, "modules"), *images = member(*picker, "images");
			if (!pm || !images) continue;
			checkEntry(m, st); // all of it, before changing anything
			bool taken = false;
			for (const auto &kv : modules->o) taken = taken || kv.second.at("id").s == id;
			if (taken) continue;
			const J &frag = m.at("frags"), &info = m.at("info"), &cell = m.at("cell");
			J *tmpl = member(st.s, "template");
			if (m.has("definitions") && m.at("definitions").size()) { // controls of sizes the plugin's own modules do not have
				const std::string open = "\"localComponentDefinitions\":[";
				const size_t at = tmpl ? tmpl->s.find(open) : std::string::npos;
				if (at == std::string::npos) continue;
				std::string add;
				for (const J &d : m.at("definitions").a)
					if (tmpl->s.find("\"key\":\"" + d.at("key").s + "\"") == std::string::npos) add += dumps(d) + ",";
				tmpl->s.insert(at + open.size(), add);
			}
			J self = J::obj();
			self.add("id", J(id));
			for (const char *kind : {"tile", "sub", "plate", "chip"}) {
				J *into = member(*images, kind);
				if (!into || !m.has("images") || !m.at("images").has(kind)) continue;
				for (const auto &kv : m.at("images").at(kind).o)
					if (!into->has(kv.first)) into->add(kv.first, kv.second);
			}
			modules->add(type, self);
			frags->add(type, frag);
			pm->add(type, info);
			cells->add(type, cell);
			order->push(J(type));
			added.push_back(id);
		} catch (const std::exception &) {
		}
	}
	return added;
}

// The skin on disk made to match the installed set. An update of the plugin brings a skin with every module in it, while rackset.txt keeps
// what the user chose: without this the screen would show one set and the rack hold another. Call when the plugin starts, before MPC
// shows it. An id nobody has any more keeps its place, empty (lay::install does the same). Nothing is written if all is well.
// What refresh() reads, by size and time: when none of it changed since the last check, the check is skipped (it costs about 50 ms on a
// Live III, at every load of the plugin).
inline std::string refreshStamp(const std::string &folder)
{
	std::string s;
	std::vector<std::string> files = {folder + "/Store/store.json", folder + "/Plugin Skins/TUI.json", folder + "/rackset.txt"};
	files.insert(files.end(), cm::packModuleFiles().begin(), cm::packModuleFiles().end());
	for (const std::string &f : files) {
		struct stat st {};
		if (::stat(f.c_str(), &st) == 0)
			s += f + " " + std::to_string((long long)st.st_size) + " " + std::to_string((long long)st.st_mtime) + " " + std::to_string((long long)st.st_mtim.tv_nsec) + "\n";
		else
			s += f + " -\n";
	}
	return s;
}

inline bool refresh(const std::string &folder)
{
	const std::string stampFile = folder + "/skin.checked"; // (not in Plugin Skins: MPC reads that folder)
	const std::string before = refreshStamp(folder);
	try {
		if (readFile(stampFile) == before) return false;
	} catch (const std::exception &) {
	}
	auto stamp = [&] { try { writeAtomic(stampFile, refreshStamp(folder)); } catch (const std::exception &) {} };
	try {
		std::vector<std::string> ids;
		FILE *f = std::fopen((folder + "/rackset.txt").c_str(), "r");
		if (!f) return false;
		char line[128];
		while (std::fgets(line, sizeof line, f)) {
			std::string s(line);
			while (!s.empty() && (s.back() == '\n' || s.back() == '\r' || s.back() == ' ')) s.pop_back();
			if (!s.empty() && s[0] != '#') ids.push_back(s);
		}
		std::fclose(f);
		Store st = loadStore(folder + "/Store");
		mergePacks(st);
		std::vector<std::string> types;
		for (const std::string &id : ids) {
			std::string type;
			for (const auto &kv : st.s.at("modules").o)
				if (kv.second.at("id").s == id) type = kv.first;
			if (int(types.size()) < st.s.at("places").num()) types.push_back(type);
		}
		types.resize(size_t(st.s.at("places").num()));
		const std::string tui = compose(st.s, types), path = folder + "/Plugin Skins/TUI.json";
		if (tui == readFile(path)) { stamp(); return false; }
		writeAtomic(folder + "/Plugin Skins/cells.png", cellsPng(st, types));
		writeAtomic(path, tui);
		stamp();
		return true;
	} catch (const std::exception &) {
		return false;
	}
}

} // namespace skin
