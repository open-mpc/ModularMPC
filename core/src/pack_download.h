// Downloading module packs for the Modules page.
//   The catalog is a file of this plugin build's own: <base>/<abi stamp>-<screen stamp>/catalog.json, so a pack that would not load is never
//   offered. <base> is the project's site; <plugin folder>/catalog.url overrides it (one line; for testing, also http:// or file://).
//   A pack is one .mpk file ("MPK1", a "path<TAB>size" line per file, an empty line, the bytes) with its size and SHA-256 in the catalog
//   (core/tools/make_pack.py). It is checked whole, then each file is written beside its place and moved in.
// Network and files only, on a thread of its own; the MPC's libcurl is loaded when first needed. Nothing here touches the audio thread.
#pragma once
#include <algorithm>
#include <atomic>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <dlfcn.h>
#include <mutex>
#include <set>
#include <string>
#include <sys/stat.h>
#include <sys/statvfs.h>
#include <thread>
#include <unistd.h>
#include <vector>

#include "cm/abi_stamp.h"
#include "skin_compose.h"

namespace dl {

constexpr const char *kBase = "https://open-mpc.github.io/ModularMPC/packs/";
constexpr size_t kMaxPack = 64u << 20, kMaxCatalog = 4u << 20;

// ---- SHA-256 ----------------------------------------------------------------------------------------------------------------
inline std::string sha256(const std::string &data)
{
	static const uint32_t k[64] = {
		0x428a2f98, 0x71374491, 0xb5c0fbcf, 0xe9b5dba5, 0x3956c25b, 0x59f111f1, 0x923f82a4, 0xab1c5ed5, 0xd807aa98, 0x12835b01, 0x243185be,
		0x550c7dc3, 0x72be5d74, 0x80deb1fe, 0x9bdc06a7, 0xc19bf174, 0xe49b69c1, 0xefbe4786, 0x0fc19dc6, 0x240ca1cc, 0x2de92c6f, 0x4a7484aa,
		0x5cb0a9dc, 0x76f988da, 0x983e5152, 0xa831c66d, 0xb00327c8, 0xbf597fc7, 0xc6e00bf3, 0xd5a79147, 0x06ca6351, 0x14292967, 0x27b70a85,
		0x2e1b2138, 0x4d2c6dfc, 0x53380d13, 0x650a7354, 0x766a0abb, 0x81c2c92e, 0x92722c85, 0xa2bfe8a1, 0xa81a664b, 0xc24b8b70, 0xc76c51a3,
		0xd192e819, 0xd6990624, 0xf40e3585, 0x106aa070, 0x19a4c116, 0x1e376c08, 0x2748774c, 0x34b0bcb5, 0x391c0cb3, 0x4ed8aa4a, 0x5b9cca4f,
		0x682e6ff3, 0x748f82ee, 0x78a5636f, 0x84c87814, 0x8cc70208, 0x90befffa, 0xa4506ceb, 0xbef9a3f7, 0xc67178f2};
	uint32_t h[8] = {0x6a09e667, 0xbb67ae85, 0x3c6ef372, 0xa54ff53a, 0x510e527f, 0x9b05688c, 0x1f83d9ab, 0x5be0cd19};
	std::string m = data;
	m += char(0x80);
	while (m.size() % 64 != 56) m += char(0);
	const uint64_t bits = uint64_t(data.size()) * 8;
	for (int i = 7; i >= 0; --i) m += char(bits >> (8 * i) & 0xff);
	auto ror = [](uint32_t x, int n) { return x >> n | x << (32 - n); };
	for (size_t at = 0; at < m.size(); at += 64) {
		uint32_t w[64], v[8];
		for (int i = 0; i < 16; ++i)
			w[i] = uint32_t(uint8_t(m[at + 4 * i])) << 24 | uint32_t(uint8_t(m[at + 4 * i + 1])) << 16 | uint32_t(uint8_t(m[at + 4 * i + 2])) << 8 | uint8_t(m[at + 4 * i + 3]);
		for (int i = 16; i < 64; ++i)
			w[i] = w[i - 16] + (ror(w[i - 15], 7) ^ ror(w[i - 15], 18) ^ w[i - 15] >> 3) + w[i - 7] + (ror(w[i - 2], 17) ^ ror(w[i - 2], 19) ^ w[i - 2] >> 10);
		std::memcpy(v, h, sizeof v);
		for (int i = 0; i < 64; ++i) {
			const uint32_t t1 = v[7] + (ror(v[4], 6) ^ ror(v[4], 11) ^ ror(v[4], 25)) + ((v[4] & v[5]) ^ (~v[4] & v[6])) + k[i] + w[i];
			const uint32_t t2 = (ror(v[0], 2) ^ ror(v[0], 13) ^ ror(v[0], 22)) + ((v[0] & v[1]) ^ (v[0] & v[2]) ^ (v[1] & v[2]));
			for (int j = 7; j > 0; --j) v[j] = v[j - 1];
			v[4] += t1;
			v[0] = t1 + t2;
		}
		for (int i = 0; i < 8; ++i) h[i] += v[i];
	}
	char out[65];
	for (int i = 0; i < 8; ++i) std::snprintf(out + 8 * i, 9, "%08x", h[i]);
	return out;
}

// ---- fetching, with the system's libcurl --------------------------------------------------------------------------------------
struct Sink { std::string *out; size_t limit; };
inline size_t curlWrite(char *p, size_t a, size_t b, void *u)
{
	Sink &s = *static_cast<Sink *>(u);
	if (s.out->size() + a * b > s.limit) return 0;
	s.out->append(p, a * b);
	return a * b;
}
inline int curlProgress(void *u, long long, long long, long long, long long) { return static_cast<std::atomic<bool> *>(u)->load() ? 1 : 0; }

// "" or why it failed. protocols: what the URL (and a redirect) may be.
inline std::string fetch(const std::string &url, const char *protocols, size_t limit, std::atomic<bool> &stop, std::string &out)
{
	static void *lib = ::dlopen("libcurl.so.4", RTLD_NOW | RTLD_LOCAL);
	if (!lib) return "this system has no libcurl";
	auto init = reinterpret_cast<void *(*)()>(::dlsym(lib, "curl_easy_init"));
	auto set = reinterpret_cast<int (*)(void *, int, ...)>(::dlsym(lib, "curl_easy_setopt"));
	auto perform = reinterpret_cast<int (*)(void *)>(::dlsym(lib, "curl_easy_perform"));
	auto cleanup = reinterpret_cast<void (*)(void *)>(::dlsym(lib, "curl_easy_cleanup"));
	auto why = reinterpret_cast<const char *(*)(int)>(::dlsym(lib, "curl_easy_strerror"));
	if (!init || !set || !perform || !cleanup || !why) return "this libcurl is not usable";
	void *c = init();
	if (!c) return "libcurl would not start";
	out.clear();
	Sink sink{&out, limit};
	// (option numbers from curl.h: they are part of its ABI)
	set(c, 10002, url.c_str());                          // URL
	set(c, 20011, curlWrite);                            // WRITEFUNCTION
	set(c, 10001, &sink);                                // WRITEDATA
	set(c, 20219, curlProgress);                         // XFERINFOFUNCTION
	set(c, 10057, &stop);                                // XFERINFODATA
	set(c, 43, 0L);                                      // NOPROGRESS
	set(c, 52, 1L);                                      // FOLLOWLOCATION
	set(c, 68, 5L);                                      // MAXREDIRS
	set(c, 45, 1L);                                      // FAILONERROR
	set(c, 78, 10L);                                     // CONNECTTIMEOUT
	set(c, 13, 180L);                                    // TIMEOUT
	set(c, 99, 1L);                                      // NOSIGNAL
	set(c, 10018, "ModularMPC");                         // USERAGENT
	if (set(c, 10318, protocols) != 0) { cleanup(c); return "this libcurl is too old"; } // PROTOCOLS_STR
	set(c, 10319, protocols);                            // REDIR_PROTOCOLS_STR
	const int rc = perform(c);
	cleanup(c);
	return rc ? std::string(why(rc)) : std::string();
}

// ---- a pack file ----------------------------------------------------------------------------------------------------------------
inline bool endsWith(const std::string &s, const std::string &e) { return s.size() >= e.size() && s.compare(s.size() - e.size(), e.size(), e) == 0; }

// May `path` be written by pack `pack` holding modules `ids`? Only into the three places a pack has, with plain names.
inline bool allowedPath(const std::string &path, const std::string &pack, const std::set<std::string> &ids)
{
	std::string dir, name;
	for (const char *d : {"Packs/", "Plugin Skins/", "Store/cells/"})
		if (path.compare(0, std::strlen(d), d) == 0) { dir = d; name = path.substr(std::strlen(d)); }
	if (dir.empty() || name.empty() || name[0] == '.' || name.size() > 120) return false;
	for (const char c : name)
		if (!(std::isalnum(static_cast<unsigned char>(c)) || c == '.' || c == '_' || c == '-')) return false;
	if (dir == "Plugin Skins/") return endsWith(name, ".png");
	if (dir == "Store/cells/") return endsWith(name, ".rgba");
	if (name == pack + "-arm64.so" || name == pack + "-arm32.so" || name == pack + "-native.so") return true;
	return endsWith(name, ".module.json") && ids.count(name.substr(0, name.size() - 12));
}

inline bool exists(const std::string &p) { struct stat st {}; return ::stat(p.c_str(), &st) == 0; }

// Puts a pack's files into the plugin folder: "" or why not (then nothing was changed). A picture the folder already has is left as it is if
// it is the same; a different one is replaced only if an earlier copy of this pack wrote it (Packs/<pack>.files).
inline std::string unpack(const std::string &mpk, const std::string &folder, const std::string &pack, const std::set<std::string> &ids)
{
	if (mpk.compare(0, 5, "MPK1\n") != 0) return "not a pack file";
	struct File { std::string path; size_t size, at; };
	std::vector<File> files;
	std::set<std::string> names;
	size_t at = 5, total = 0;
	for (;;) {
		const size_t end = mpk.find('\n', at);
		if (end == std::string::npos) return "the pack file is cut off";
		if (end == at) { ++at; break; }
		const std::string line = mpk.substr(at, end - at);
		const size_t tab = line.find('\t');
		if (tab == std::string::npos || line.size() - tab > 10) return "the pack file is damaged";
		File f{line.substr(0, tab), 0, 0};
		for (size_t i = tab + 1; i < line.size(); ++i) {
			if (line[i] < '0' || line[i] > '9') return "the pack file is damaged";
			f.size = f.size * 10 + size_t(line[i] - '0');
		}
		if (f.size > kMaxPack || !allowedPath(f.path, pack, ids) || !names.insert(f.path).second) return "the pack holds a file it may not: " + f.path.substr(0, 60);
		total += f.size;
		files.push_back(f);
		at = end + 1;
		if (files.size() > 4000) return "too many files";
	}
	if (total != mpk.size() - at) return "the pack file is cut off";
	for (File &f : files) { f.at = at; at += f.size; }
	const std::string list = folder + "/Packs/" + pack + ".files";
	std::set<std::string> mine;
	try {
		const std::string old = skin::readFile(list);
		for (size_t a = 0, e; (e = old.find('\n', a)) != std::string::npos; a = e + 1) mine.insert(old.substr(a, e - a));
	} catch (const std::exception &) {
	}
	std::vector<const File *> write;
	for (const File &f : files) {
		const std::string to = folder + "/" + f.path;
		if (exists(to) && !mine.count(f.path)) {
			std::string old;
			try { old = skin::readFile(to); } catch (const std::exception &) { return "a file in the folder cannot be read"; }
			if (old.size() != f.size || mpk.compare(f.at, f.size, old) != 0) return "it would change a file that is not its own: " + f.path.substr(0, 60);
			continue;
		}
		write.push_back(&f);
	}
	struct statvfs v {};
	if (::statvfs(folder.c_str(), &v) == 0 && uint64_t(v.f_bavail) * v.f_frsize < uint64_t(total) + (32u << 20)) return "not enough space";
	for (const char *d : {"/Packs", "/Plugin Skins", "/Store", "/Store/cells"}) ::mkdir((folder + d).c_str(), 0755);
	// all of it beside its place first, then moved in; libraries and then the module files last, so a half-done pack is never loaded
	std::stable_sort(write.begin(), write.end(), [](const File *a, const File *b) {
		auto order = [](const std::string &p) { return endsWith(p, ".module.json") ? 2 : endsWith(p, ".so") ? 1 : 0; };
		return order(a->path) < order(b->path);
	});
	std::string record;
	for (const File &f : files) record += f.path + "\n";
	try {
		for (const File *f : write) {
			FILE *o = std::fopen((folder + "/" + f->path + ".new").c_str(), "wb");
			const bool ok = o && std::fwrite(mpk.data() + f->at, 1, f->size, o) == f->size;
			if (o && std::fclose(o) != 0) throw std::runtime_error("write");
			if (!ok) throw std::runtime_error("write");
		}
		skin::writeAtomic(list, record);
	} catch (const std::exception &) {
		for (const File *f : write) std::remove((folder + "/" + f->path + ".new").c_str());
		return "the files could not be written";
	}
	for (const File *f : write) {
		const std::string to = folder + "/" + f->path;
		if (std::rename((to + ".new").c_str(), to.c_str()) != 0) return "the files could not be moved into place";
		if (endsWith(to, ".so")) std::remove((to + ".failed").c_str());
	}
	return "";
}

// ---- the catalog and the downloads -----------------------------------------------------------------------------------------
struct Remote { // a module the catalog offers
	std::string pack, series, id, type, name, sentence;
	std::vector<std::string> categories, controls, inputs, outputs;
	double units = 1;
	int rank = 100000;
	size_t packSize = 0;
};
struct Pack {
	std::string pack, series, file, sha256;
	size_t size = 0;
	std::vector<Remote> modules;
};

// The packs of a catalog built for this plugin; a pack with anything missing or odd is left out.
inline std::vector<Pack> readCatalog(const std::string &text, const std::string &abi, const std::string &screen)
{
	std::vector<Pack> out;
	try {
		const skin::J doc = skin::Parser(text).parse();
		for (const skin::J &p : doc.at("packs").a) {
			try {
				Pack k;
				k.pack = p.at("pack").s;
				k.series = p.at("series").s;
				k.file = p.at("file").s;
				k.sha256 = p.at("sha256").s;
				k.size = size_t(std::max(0, p.at("size").num()));
				if (p.at("abi").s != abi || p.at("screen").s != screen || k.sha256.size() != 64 || !k.size || k.size > kMaxPack || k.pack.empty() || k.pack.size() > 40 ||
				    k.series.empty() || k.series.size() > 24 || k.file.find('/') != std::string::npos || k.file.find("..") != std::string::npos) continue;
				for (const char c : k.pack)
					if (!(std::islower(static_cast<unsigned char>(c)) || std::isdigit(static_cast<unsigned char>(c)) || c == '-')) throw std::runtime_error("name");
				for (const skin::J &m : p.at("modules").a) {
					Remote r;
					r.pack = k.pack;
					r.packSize = k.size;
					r.series = m.at("family").s;
					r.id = m.at("id").s;
					r.type = m.at("type").s;
					r.name = m.at("name").s;
					r.sentence = m.at("sentence").s;
					r.categories = skin::strList(m.at("categories"));
					r.controls = skin::strList(m.at("controls"));
					r.inputs = skin::strList(m.at("inputs"));
					r.outputs = skin::strList(m.at("outputs"));
					r.units = m.at("units").t == skin::J::Real ? m.at("units").d : double(m.at("units").i);
					r.rank = m.at("rank").num();
					if (r.id.empty() || r.id.size() > 63 || r.type.empty() || r.type.size() > 23 || r.id.find_first_of("/\n\r ") != std::string::npos || r.series.size() > 24)
						throw std::runtime_error("module");
					k.modules.push_back(std::move(r));
				}
				if (!k.modules.empty() && out.size() < 200) out.push_back(std::move(k));
			} catch (const std::exception &) {
			}
		}
	} catch (const std::exception &) {
	}
	return out;
}

class Downloader {
public:
	enum State { kIdle, kLooking, kDownloading, kDone, kFailed };

	~Downloader()
	{
		stop_.store(true);
		if (thread_.joinable()) thread_.join();
	}
	void init(const std::string &folder)
	{
		folder_ = folder;
		try {
			screen_ = skin::readFile(folder + "/Store/screen.txt");
			read(skin::readFile(folder + "/Packs/catalog.json")); // the last one fetched: shown while offline
		} catch (const std::exception &) {
		}
	}
	std::string url() const // where this build's catalog is
	{
		std::string base = kBase;
		try {
			const std::string o = skin::readFile(folder_ + "/catalog.url");
			base = o.substr(0, o.find_first_of("\r\n"));
			if (!base.empty() && base.back() != '/') base += '/';
		} catch (const std::exception &) {
		}
		return base + CM_ABI_HASH "-" + screen_ + "/";
	}
	bool busy() const { return state_.load() == kLooking || state_.load() == kDownloading; }
	State state() const { return State(state_.load()); }
	std::string message() const { std::lock_guard<std::mutex> l(mu_); return message_; }
	std::string current() const { std::lock_guard<std::mutex> l(mu_); return current_; } // the pack being (or last) downloaded
	std::vector<Pack> packs() const { std::lock_guard<std::mutex> l(mu_); return packs_; }
	int generation() const { return generation_.load(); } // changes when the list or the state does
	void acknowledge() { if (state_.load() == kDone || state_.load() == kFailed) state_.store(kIdle); }

	void look() // fetch the catalog
	{
		if (screen_.empty() || busy()) return;
		start(kLooking, "", [this] {
			std::string text;
			const std::string err = fetch(url() + "catalog.json", protocols(), kMaxCatalog, stop_, text);
			if (!err.empty()) { finish(kFailed, err.find("HTTP") != std::string::npos ? "No downloads for this version" : "Could not reach the downloads"); return; }
			read(text);
			::mkdir((folder_ + "/Packs").c_str(), 0755);
			try { skin::writeAtomic(folder_ + "/Packs/catalog.json", text); } catch (const std::exception &) {}
			finish(kIdle, "");
		});
	}
	void download(const std::string &pack)
	{
		if (busy()) return;
		Pack want;
		for (const Pack &p : packs())
			if (p.pack == pack) want = p;
		if (want.pack.empty()) return;
		start(kDownloading, pack, [this, want] {
			std::string data;
			std::string err = fetch(url() + want.file, protocols(), want.size, stop_, data);
			if (!err.empty()) { finish(kFailed, "Download failed"); return; }
			if (data.size() != want.size || sha256(data) != want.sha256) { finish(kFailed, "Download was damaged"); return; }
			std::set<std::string> ids;
			for (const Remote &r : want.modules) ids.insert(r.id);
			err = unpack(data, folder_, want.pack, ids);
			if (!err.empty()) { finish(kFailed, err); return; }
			finish(kDone, "");
		});
	}

private:
	std::string folder_, screen_, message_, current_;
	std::vector<Pack> packs_;
	std::thread thread_;
	mutable std::mutex mu_;
	std::atomic<int> state_{kIdle}, generation_{0};
	std::atomic<bool> stop_{false};

	const char *protocols() const { return exists(folder_ + "/catalog.url") ? "https,http,file" : "https"; }
	void read(const std::string &text)
	{
		std::vector<Pack> p = readCatalog(text, CM_ABI_HASH, screen_);
		std::lock_guard<std::mutex> l(mu_);
		packs_ = std::move(p);
	}
	template <class F> void start(State s, const std::string &pack, F work)
	{
		if (thread_.joinable()) thread_.join();
		{
			std::lock_guard<std::mutex> l(mu_);
			current_ = pack;
			message_.clear();
		}
		state_.store(s);
		++generation_;
		thread_ = std::thread([this, work] {
			try { work(); } catch (const std::exception &) { finish(kFailed, "Download failed"); }
		});
	}
	void finish(State s, const std::string &message)
	{
		{
			std::lock_guard<std::mutex> l(mu_);
			message_ = message;
		}
		state_.store(s);
		++generation_;
	}
};

} // namespace dl
