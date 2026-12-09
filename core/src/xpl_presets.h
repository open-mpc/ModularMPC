// xpl_presets.h: MPC preset files (.xpl) for an SDK plugin, header-only (C++11, POSIX).
//
// Device-verified on an MPC Live III, 2026-12-02/03.
// See README.md here for what the MPC does with these files and the traps.
//
//   xplkit::userDir(folder)                         where the MPC keeps a plugin's user presets (its own save icon writes here)
//   xplkit::makeChunk / makeBank / makeXpl          a state chunk -> VST bank -> the .xpl text
//   xplkit::writeUser(info, name, chunk)            write <userDir>/<name>.xpl atomically
//   xplkit::parseXpl(path, cb)                      read either state encoding (the MPC's own <state>, or <state64>), call cb(id, plain)
//   xplkit::retargetPresets(folder, lib)            replace the SDK's "@LIBRARY@" placeholder in <folder>/Presets/*.xpl (a hand-copied install)
//   xplkit::mirrorUser(folder)                      copy the user presets into <folder>/Presets/ as 100-User-<name>.xpl so the MPC's
//                                                   PRESET picker lists them (it reads Presets/ only; the user folder only shows in the load browser)
#pragma once
#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <ctime>
#include <functional>
#include <string>
#include <vector>
#include <dirent.h>
#include <strings.h>
#include <sys/stat.h>

namespace xplkit {

struct Info {
	std::string name;        // the plugin's name as in plugin.json / PluginInfo (e.g. "Jupe-6 Beta")
	std::string vendor;      // manufacturer
	std::string library;     // full path of the library as the MPC loaded it (mpc::detail::libraryPath())
	std::string folder;      // the plugin folder (mpc::detail::computePluginFolder())
	uint32_t uid = 0;        // PluginInfo::uniqueId
	int version = 1000;      // PluginInfo::version (1000 = 1.0.0.0)
	int numPrograms = 0;     // programs the plugin reports (any number; the MPC does not compare it)
	bool instrument = true;
};

inline std::string readAll(const std::string &path)
{
	std::string out;
	if (FILE *f = std::fopen(path.c_str(), "rb")) {
		char b[4096];
		size_t n;
		while ((n = std::fread(b, 1, sizeof b, f)) > 0 && out.size() < (1u << 20))
			out.append(b, n);
		std::fclose(f);
	}
	return out;
}

inline void makeDirs(const std::string &path)
{
	for (size_t i = 1; i <= path.size(); ++i)
		if (i == path.size() || path[i] == '/')
			::mkdir(path.substr(0, i).c_str(), 0755);
}

// <drive>/VST2 Plugins/<Manufacturer - VST - Name> -> <drive>/MPC Documents/Plugin Presets/Instruments/<Manufacturer - VST - Name>
// ("Insert Effects" for an effect). "" when the folder is not inside a "VST2 Plugins" folder.
inline std::string userDir(const std::string &folder, bool instrument = true)
{
	const size_t a = folder.rfind('/');
	if (a == std::string::npos || a == 0)
		return "";
	const size_t b = folder.rfind('/', a - 1);
	if (b == std::string::npos || b == 0)
		return "";
	return folder.substr(0, b) + "/MPC Documents/Plugin Presets/" + (instrument ? "Instruments/" : "Insert Effects/") + folder.substr(a + 1);
}

// ---- encoding --------------------------------------------------------------------------------------------------------------
inline std::string base64(const std::vector<uint8_t> &d)
{
	static const char *t = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
	std::string o;
	for (size_t i = 0; i < d.size(); i += 3) {
		const uint32_t v = (uint32_t(d[i]) << 16) | (i + 1 < d.size() ? uint32_t(d[i + 1]) << 8 : 0) | (i + 2 < d.size() ? d[i + 2] : 0);
		o += t[(v >> 18) & 63];
		o += t[(v >> 12) & 63];
		o += i + 1 < d.size() ? t[(v >> 6) & 63] : '=';
		o += i + 2 < d.size() ? t[v & 63] : '=';
	}
	return o;
}

inline std::vector<uint8_t> unbase64(const std::string &t)
{
	std::vector<uint8_t> o;
	uint32_t acc = 0;
	int bits = 0;
	for (char c : t) {
		int v;
		if (c >= 'A' && c <= 'Z') v = c - 'A';
		else if (c >= 'a' && c <= 'z') v = c - 'a' + 26;
		else if (c >= '0' && c <= '9') v = c - '0' + 52;
		else if (c == '+') v = 62;
		else if (c == '/') v = 63;
		else continue;
		acc = (acc << 6) | uint32_t(v);
		bits += 6;
		if (bits >= 8) {
			bits -= 8;
			o.push_back(uint8_t(acc >> bits));
			acc &= (1u << bits) - 1;
		}
	}
	return o;
}

// JUCE's own base 64, what the MPC writes in <state>: "<size>.<data>", six bits at a time, low bits first.
inline std::vector<uint8_t> unbase64Juce(const std::string &t)
{
	static const char *chars = ".ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+";
	const size_t dot = t.find('.');
	if (dot == std::string::npos)
		return {};
	const size_t size = size_t(std::atoi(t.c_str()));
	if (size == 0 || size > (1u << 20))
		return {};
	std::vector<uint8_t> o(size, 0);
	size_t k = 0;
	for (size_t i = dot + 1; i < t.size(); ++i, ++k) {
		const char *c = std::strchr(chars, t[i]);
		if (!c || !*c)
			continue;
		const int v = int(c - chars);
		for (int b = 0; b < 6; ++b) {
			const size_t pos = k * 6 + size_t(b);
			if ((pos >> 3) < size && ((v >> b) & 1))
				o[pos >> 3] |= uint8_t(1u << (pos & 7));
		}
	}
	return o;
}

inline std::string xmlEscape(const std::string &s)
{
	std::string o;
	for (char c : s)
		switch (c) {
		case '&': o += "&amp;"; break;
		case '<': o += "&lt;"; break;
		case '>': o += "&gt;"; break;
		case '"': o += "&quot;"; break;
		default: o += c;
		}
	return o;
}

// One parameter of a state chunk: its id, plain value and normalised value (the framework stores both).
struct Value { std::string id; float plain; float norm; };

// The SDK framework's state chunk: "MPCP" | u32 version 2 | u32 n | { u8 idLen, id, f32 plain, f32 norm }* | u32 extraLen | extra.
// The values must be ALL the plugin's parameters, in its order. extra = what the plugin's saveExtraState writes.
inline std::vector<uint8_t> makeChunk(const std::vector<Value> &vals, const std::vector<uint8_t> &extra)
{
	std::vector<uint8_t> c;
	auto u32 = [&c](uint32_t v) { for (int i = 0; i < 4; ++i) c.push_back(uint8_t(v >> (8 * i))); };
	auto f32 = [&u32](float f) { uint32_t v; std::memcpy(&v, &f, 4); u32(v); };
	c.insert(c.end(), {'M', 'P', 'C', 'P'});
	u32(2);
	u32(uint32_t(vals.size()));
	for (const Value &v : vals) {
		c.push_back(uint8_t(v.id.size()));
		c.insert(c.end(), v.id.begin(), v.id.end());
		f32(v.plain);
		f32(v.norm);
	}
	u32(uint32_t(extra.size()));
	c.insert(c.end(), extra.begin(), extra.end());
	return c;
}

// The VST bank JUCE's host writes for a plugin that uses chunks ('FBCh', big-endian, 160 header bytes): what the MPC stores as a state.
inline std::vector<uint8_t> makeBank(const Info &in, const std::vector<uint8_t> &chunk)
{
	std::vector<uint8_t> b;
	auto be32 = [&b](uint32_t v) { for (int i = 3; i >= 0; --i) b.push_back(uint8_t(v >> (8 * i))); };
	b.insert(b.end(), {'C', 'c', 'n', 'K'});
	be32(uint32_t(160 + chunk.size() - 8));
	b.insert(b.end(), {'F', 'B', 'C', 'h'});
	be32(1);
	be32(in.uid);
	be32(uint32_t(in.version));
	be32(uint32_t(in.numPrograms));
	b.resize(156, 0);
	be32(uint32_t(chunk.size()));
	b.insert(b.end(), chunk.begin(), chunk.end());
	return b;
}

inline std::string makeXpl(const Info &in, const std::string &presetName, const std::vector<uint8_t> &bank)
{
	const int v = in.version;
	char ver[32], uid[16], when[32], head[1024];
	std::snprintf(ver, sizeof ver, "%d.%d.%d.%d", v / 1000, v / 100 % 10, v / 10 % 10, v % 10);
	std::snprintf(uid, sizeof uid, "%08x", unsigned(in.uid));
	const std::time_t t = std::time(nullptr);
	std::strftime(when, sizeof when, "%Y-%m-%d-%H-%M", std::localtime(&t));
	std::snprintf(head, sizeof head,
		"<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n\n<pluginstate>\n  <version file=\"1\" date=\"%s\"/>\n"
		"  <PLUGIN name=\"%s\" format=\"VST\" category=\"%s\" manufacturer=\"%s\"\n          version=\"%s\" file=\"%s\"\n"
		"          uid=\"%s\" isInstrument=\"%d\" fileTime=\"0\" infoUpdateTime=\"0\"\n          numInputs=\"%d\" numOutputs=\"2\" isShell=\"0\"/>\n",
		when, xmlEscape(in.name).c_str(), in.instrument ? "Synth" : "Effect", xmlEscape(in.vendor).c_str(), ver,
		xmlEscape(in.library).c_str(), uid, in.instrument ? 1 : 0, in.instrument ? 0 : 2);
	return std::string(head) + "  <preset>" + xmlEscape(presetName) + "</preset>\n  <state64>" + base64(bank) + "</state64>\n</pluginstate>\n";
}

// A file name the MPC reads as a plain name: none of / \ : * ? " < > |, and no '-' (it splits numbered names there).
inline std::string safeName(const std::string &raw)
{
	std::string n;
	for (char c : raw)
		n += (std::strchr("/\\:*?\"<>|-", c) ? ' ' : c);
	return n.empty() ? std::string("User") : n;
}

// Writes <userDir>/<name>.xpl (tmp + rename). Returns the path, "" on failure.
inline std::string writeUser(const Info &in, const std::string &rawName, const std::vector<uint8_t> &chunk)
{
	const std::string dir = userDir(in.folder, in.instrument);
	if (dir.empty())
		return "";
	const std::string name = safeName(rawName);
	makeDirs(dir);
	const std::string path = dir + "/" + name + ".xpl", tmp = path + ".tmp";
	const std::string text = makeXpl(in, name, makeBank(in, chunk));
	FILE *f = std::fopen(tmp.c_str(), "w");
	if (!f)
		return "";
	const bool ok = std::fwrite(text.data(), 1, text.size(), f) == text.size();
	if (std::fclose(f) != 0 || !ok) {
		std::remove(tmp.c_str());
		return "";
	}
	std::rename(tmp.c_str(), path.c_str());
	return path;
}

// ---- reading ---------------------------------------------------------------------------------------------------------------
inline std::string between(const std::string &t, const char *open, const char *close)
{
	const size_t a = t.find(open);
	if (a == std::string::npos)
		return "";
	const size_t b = t.find(close, a + std::strlen(open));
	return b == std::string::npos ? "" : t.substr(a + std::strlen(open), b - a - std::strlen(open));
}

// Reads a preset file (the MPC's own <state> or the SDK's <state64>) and calls cb(id, plain) for every parameter in its chunk.
// extra (optional) gets the plugin's extra state. False if the file is not a framework state.
inline bool parseXpl(const std::string &path, const std::function<void(const std::string &, float)> &cb, std::string *extra = nullptr)
{
	const std::string text = readAll(path);
	std::vector<uint8_t> bank;
	const std::string s64 = between(text, "<state64>", "</state64>"), sj = between(text, "<state>", "</state>");
	if (!s64.empty())
		bank = unbase64(s64);
	else if (!sj.empty())
		bank = unbase64Juce(sj);
	if (bank.size() < 160 + 12 || std::memcmp(bank.data(), "CcnK", 4) != 0 || std::memcmp(bank.data() + 8, "FBCh", 4) != 0)
		return false;
	const uint8_t *c = bank.data() + 160;
	const size_t n = bank.size() - 160;
	if (n < 12 || std::memcmp(c, "MPCP", 4) != 0)
		return false;
	auto u32 = [&](size_t at) { return uint32_t(c[at]) | uint32_t(c[at + 1]) << 8 | uint32_t(c[at + 2]) << 16 | uint32_t(c[at + 3]) << 24; };
	const uint32_t version = u32(4), count = u32(8);
	size_t pos = 12;
	for (uint32_t k = 0; k < count; ++k) {
		if (pos + 1 > n)
			return false;
		const size_t idLen = c[pos++];
		const size_t step = 4 + (version >= 2 ? 4 : 0);
		if (pos + idLen + step > n)
			return false;
		const std::string id(reinterpret_cast<const char *>(c + pos), idLen);
		pos += idLen;
		float plain;
		const uint32_t raw = u32(pos);
		std::memcpy(&plain, &raw, 4);
		pos += step;
		cb(id, plain);
	}
	if (extra && pos + 4 <= n) {
		const size_t len = u32(pos);
		if (pos + 4 + len <= n)
			extra->assign(reinterpret_cast<const char *>(c + pos + 4), len);
	}
	return true;
}

// ---- the PRESET picker ------------------------------------------------------------------------------------------------------
// The MPC's PRESET picker lists the plugin's own Presets/ folder (read when the plugin loads), not the user-preset folder. So every
// user preset is copied to <folder>/Presets/100-User-<name>.xpl (a folder "User" in the picker, after the factory numbers), and a copy
// whose source has gone is removed. Only files starting "100-User-" are ever touched. Call at load and now and then (a few seconds);
// the picker shows new copies after the plugin is next loaded.
inline void mirrorUser(const std::string &folder, bool instrument = true)
{
	const std::string dir = userDir(folder, instrument), pdir = folder + "/Presets";
	struct stat st;
	if (dir.empty() || ::stat(pdir.c_str(), &st) != 0)
		return;
	std::vector<std::string> files;
	if (DIR *d = ::opendir(dir.c_str())) {
		while (dirent *e = ::readdir(d)) {
			const std::string n = e->d_name;
			if (n.size() > 4 && ::strcasecmp(n.c_str() + n.size() - 4, ".xpl") == 0)
				files.push_back(n);
		}
		::closedir(d);
	}
	std::vector<std::string> want;
	for (const std::string &n : files) {
		std::string m = n.substr(0, n.size() - 4);
		for (char &c : m)
			if (c == '-')
				c = ' ';
		m = "100-User-" + m + ".xpl";
		want.push_back(m);
		const std::string src = readAll(dir + "/" + n), dst = pdir + "/" + m;
		if (src.empty() || readAll(dst) == src)
			continue;
		if (FILE *f = std::fopen((dst + ".tmp").c_str(), "wb")) {
			const bool ok = std::fwrite(src.data(), 1, src.size(), f) == src.size();
			if (std::fclose(f) == 0 && ok)
				std::rename((dst + ".tmp").c_str(), dst.c_str());
			else
				std::remove((dst + ".tmp").c_str());
		}
	}
	std::vector<std::string> stale;
	if (DIR *d = ::opendir(pdir.c_str())) {
		while (dirent *e = ::readdir(d)) {
			const std::string n = e->d_name;
			if (n.compare(0, 9, "100-User-") == 0 && n.size() > 13 && n.compare(n.size() - 4, 4, ".xpl") == 0 &&
			    std::find(want.begin(), want.end(), n) == want.end())
				stale.push_back(n);
		}
		::closedir(d);
	}
	for (const std::string &n : stale)
		std::remove((pdir + "/" + n).c_str());
}

// A folder copied by hand still has the SDK's placeholder "@LIBRARY@" as each preset's library path, and the MPC loads a preset only when
// that path is the library's own. Call once at load (the picker shows the files from the next load): the placeholder becomes `library`.
inline void retargetPresets(const std::string &folder, const std::string &library)
{
	if (folder.empty() || library.empty())
		return;
	std::vector<std::string> files;
	if (DIR *d = ::opendir((folder + "/Presets").c_str())) {
		while (dirent *e = ::readdir(d)) {
			const std::string n = e->d_name;
			if (n.size() > 4 && ::strcasecmp(n.c_str() + n.size() - 4, ".xpl") == 0)
				files.push_back(folder + "/Presets/" + n);
		}
		::closedir(d);
	}
	// The 900 Series was called SYS-55 in beta 1: an update copied over the folder leaves both sets of factory presets. A file of the old
	// name goes when the new one with the same number is there. (Only the factory folder: the user's own presets are elsewhere.)
	const size_t head = (folder + "/Presets/").size();
	for (size_t i = 0; i < files.size();) {
		const std::string name = files[i].substr(head);
		bool stale = false;
		if (name.size() > 11 && name.compare(3, 7, "-SYS-55") == 0 && (name[10] == ' ' || name[10] == '-'))
			for (const std::string &o : files)
				stale = stale || o.compare(head, 14, name.substr(0, 4) + "900 Series") == 0;
		if (stale && std::remove(files[i].c_str()) == 0) files.erase(files.begin() + long(i));
		else ++i;
	}
	const std::string marker = "@LIBRARY@", path = xmlEscape(library);
	for (const std::string &f : files) {
		std::string t = readAll(f);
		size_t at = t.find(marker);
		if (at == std::string::npos)
			continue;
		for (; at != std::string::npos; at = t.find(marker, at + path.size()))
			t.replace(at, marker.size(), path);
		if (FILE *o = std::fopen((f + ".tmp").c_str(), "wb")) {
			const bool ok = std::fwrite(t.data(), 1, t.size(), o) == t.size();
			if (std::fclose(o) == 0 && ok)
				std::rename((f + ".tmp").c_str(), f.c_str());
			else
				std::remove((f + ".tmp").c_str());
		}
	}
}

} // namespace xplkit
