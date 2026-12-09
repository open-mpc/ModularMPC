// The SETTINGS tab's presets: the user's preset files (.xpl, the folder the MPC's own save icon writes), a page of eight names with
// LOAD / DELETE / SAVE, and the naming keyboard. Owned by the plugin's worker thread; text() and keyboardOpen() are safe from any.
#pragma once

#include <algorithm>
#include <functional>
#include <mutex>
#include <set>
#include <string>
#include <vector>

#include "xpl_presets.h"

namespace cm {

class PresetUi {
public:
	static constexpr int kRows = 8, kNameMax = 24;
	static constexpr const char *kChars = "1234567890QWERTYUIOPASDFGHJKLZXCVBNM";
	static constexpr int kNumChars = 36, kSpace = kNumChars, kDelete = kSpace + 1, kShift = kDelete + 1, kCancel = kShift + 1,
	                     kSave = kCancel + 1, kKeys = kSave + 1;
	enum Button { kPrev, kNext, kLoad, kDel, kSaveAs, kFav, kButtons };
	enum Text { kRow0 = 0, kInfo = kRows, kName, kTexts };

	std::function<std::vector<uint8_t>()> snapshot;         // the plugin's state chunk as it is now
	std::function<bool(const std::string &path)> loadFile;  // apply a preset file to the plugin

	void init(const xplkit::Info &info)
	{
		m_info = info;
		m_dir = xplkit::userDir(info.folder, info.instrument);
		m_fdir = info.folder + "/Presets";   // the factory presets (what the MPC's own PRESET field lists)
		loadFav();
	}

	// Look at the folder (every few seconds: the MPC's save icon writes there too).
	void scan(long long now, bool force = false)
	{
		if (!force && now - m_scanned < 3000)
			return;
		m_scanned = now;
		std::vector<std::string> files; // the file names without ".xpl"; what the list shows is `names`
		std::string sig;
		const std::string &dir = m_factory ? m_fdir : m_dir;
		if (!dir.empty())
			if (DIR *d = ::opendir(dir.c_str())) {
				while (dirent *e = ::readdir(d)) {
					const std::string n = e->d_name;
					if (n.size() > 4 && ::strcasecmp(n.c_str() + n.size() - 4, ".xpl") == 0 && !(m_factory && n.compare(0, 9, "100-User-") == 0)) // (the user's own are mirrored there for the MPC)
						files.push_back(n.substr(0, n.size() - 4));
				}
				::closedir(d);
			}
		if (m_factory) { // in the order they were made (their names start with a number)
			std::sort(files.begin(), files.end());
		} else {
			std::sort(files.begin(), files.end(), [](const std::string &a, const std::string &b) { return ::strcasecmp(a.c_str(), b.c_str()) < 0; });
			std::stable_partition(files.begin(), files.end(), [&](const std::string &n) { return m_fav.count(n) > 0; }); // favourites first
		}
		for (const std::string &n : files) {
			struct stat st {};
			::stat((dir + "/" + n + ".xpl").c_str(), &st);
			sig += n + ":" + std::to_string(static_cast<long long>(st.st_mtime)) + "/";
		}
		if (sig == m_sig && !force)
			return;
		m_sig = sig;
		if (!m_factory)
			xplkit::mirrorUser(m_info.folder, m_info.instrument); // for the MPC's PRESET picker (it reads them at the next load)
		const std::string was = selected();
		std::vector<std::string> names;
		for (const std::string &f : files)
			names.push_back(m_factory ? factoryName(f) : f);
		m_files = files;
		m_names = names;
		select(was);
		m_changed = true;
	}

	void pickRow(int row)
	{
		const int i = m_page * kRows + row;
		if (row < 0 || i >= int(m_names.size()))
			m_sel = -1;
		else
			m_sel = i;
		m_confirm = 0;
		m_message.clear();
		m_changed = true;
	}

	void button(int b, long long now)
	{
		if (m_open)
			return;
		if (b == kPrev || b == kNext) {
			m_page = std::clamp(m_page + (b == kNext ? 1 : -1), 0, pages() - 1);
			m_sel = -1;
			m_confirm = 0;
			m_message.clear();
		} else if (b == kLoad) {
			if (m_sel < 0)
				say("Tap a preset first", now);
			else if (loadFile && loadFile(fileOf(m_sel)))
				say("Loaded " + m_names[size_t(m_sel)], now);
			else
				say("Could not load it", now);
			m_confirm = 0;
		} else if (b == kDel) {
			if (m_factory)
				say("Factory presets stay (no delete)", now);
			else if (m_sel < 0)
				say("Tap a preset first", now);
			else if (m_confirm != 1 || now > m_confirmUntil) { // two taps
				m_confirm = 1;
				m_confirmUntil = now + 4000;
				say("Tap DELETE again to remove " + m_names[size_t(m_sel)], now);
			} else {
				const std::string n = m_names[size_t(m_sel)];
				const bool ok = std::remove(fileOf(m_sel).c_str()) == 0;
				if (m_fav.erase(n)) saveFav();
				m_confirm = 0;
				m_sel = -1;
				scan(now, true);
				say((ok ? "Deleted " : "Could not delete ") + n, now);
			}
		} else if (b == kFav) {
			if (m_factory)
				say("Fav is for your own presets", now);
			else if (m_sel < 0)
				say("Tap a preset first", now);
			else {
				const std::string n = m_names[size_t(m_sel)];
				const bool on = m_fav.insert(n).second;
				if (!on) m_fav.erase(n);
				saveFav();
				scan(now, true);
				select(n);
				say((on ? "Added to favourites: " : "Removed from favourites: ") + n, now);
			}
			m_confirm = 0;
		} else if (b == kSaveAs) {
			if (m_dir.empty()) {
				say("No preset folder here", now);
				return;
			}
			if (m_factory) setSource(0); // (a save goes to your own presets)
			std::lock_guard<std::mutex> l(m_mu);
			m_name = selected();
			if (m_name.size() > kNameMax)
				m_name.resize(kNameMax);
			m_from = m_name;
			m_open = true;
			m_shift = false;
			m_confirm = 0;
			m_kbNote.clear();
		}
		m_changed = true;
	}

	void key(int k, long long now)
	{
		if (!m_open)
			return;
		if (k == kCancel) {
			close();
			say("Not saved", now);
			return;
		}
		if (k == kSave) {
			save(now);
			return;
		}
		std::lock_guard<std::mutex> l(m_mu);
		m_confirm = 0;
		m_kbNote.clear();
		if (k <= kSpace) {
			if (m_name.size() < kNameMax) {
				char c = k < kNumChars ? kChars[k] : ' ';
				if (c >= 'A' && c <= 'Z') { // a capital at the start and after a space; SHIFT flips the next letter
					const bool cap = m_name.empty() || m_name.back() == ' ';
					if (cap == m_shift)
						c = char(c - 'A' + 'a');
					m_shift = false;
				}
				m_name += c;
			}
		} else if (k == kDelete) {
			if (!m_name.empty())
				m_name.pop_back();
		} else if (k == kShift)
			m_shift = !m_shift;
		m_changed = true;
	}

	void close()
	{
		m_open = false;
		m_changed = true;
	}

	void tick(long long now)
	{
		if (!m_message.empty() && now > m_messageUntil) {
			m_message.clear();
			m_confirm = 0;
			m_changed = true;
		}
	}

	bool takeChanged()
	{
		const bool c = m_changed;
		m_changed = false;
		if (c)
			compose();
		return c;
	}
	bool keyboardOpen() const { return m_open; }
	// The list: 0 your own presets, 1 the factory ones (<plugin folder>/Presets).
	int source() const { return m_factory ? 1 : 0; }
	void setSource(int s)
	{
		const bool f = s == 1 && !m_fdir.empty();
		if (f == m_factory) return;
		m_factory = f;
		m_page = 0;
		m_sel = -1;
		m_confirm = 0;
		m_message.clear();
		scan(0, true);
		m_changed = true;
	}
	int selectedRow() const { return m_sel >= 0 && m_sel / kRows == m_page ? m_sel % kRows : -1; }
	int count() const { return int(m_names.size()); }
	std::string text(int t) const
	{
		std::lock_guard<std::mutex> l(m_mu);
		return t >= 0 && t < kTexts ? m_text[t] : std::string();
	}

private:
	// favourite presets: their names, one a line, in favourites.txt beside the presets (the MPC's own menu ignores it)
	std::string favPath() const { return m_dir + "/favourites.txt"; }
	void loadFav()
	{
		m_fav.clear();
		if (m_dir.empty()) return;
		const std::string all = xplkit::readAll(favPath());
		size_t at = 0;
		while (at < all.size()) {
			size_t end = all.find('\n', at);
			if (end == std::string::npos) end = all.size();
			std::string line = all.substr(at, end - at);
			while (!line.empty() && (line.back() == '\r' || line.back() == ' ')) line.pop_back();
			if (!line.empty()) m_fav.insert(line);
			at = end + 1;
		}
	}
	void saveFav() const
	{
		if (m_dir.empty()) return;
		std::string all;
		for (const std::string &n : m_fav) all += n + "\n";
		const std::string tmp = favPath() + ".new";
		if (FILE *f = std::fopen(tmp.c_str(), "wb")) { // (a full disk: the old list is kept, not replaced by a cut-off one)
			const bool ok = std::fwrite(all.data(), 1, all.size(), f) == all.size();
			if (std::fclose(f) == 0 && ok) std::rename(tmp.c_str(), favPath().c_str());
			else std::remove(tmp.c_str());
		}
	}
	std::string path(const std::string &name) const { return m_dir + "/" + name + ".xpl"; }
	// the file of row `i` of the list now (a factory file's name is not what the list shows)
	std::string fileOf(int i) const { return (m_factory ? m_fdir : m_dir) + "/" + m_files[size_t(i)] + ".xpl"; }
	// "037-900 Series Bass-Ladder Bass" -> "900 Series Bass - Ladder Bass": the number off, the last hyphen (the folder from the name) spaced
	static std::string factoryName(std::string f)
	{
		size_t d = 0;
		while (d < f.size() && f[d] >= '0' && f[d] <= '9') ++d;
		if (d > 0 && d < f.size() && f[d] == '-') f.erase(0, d + 1);
		const size_t h = f.rfind('-');
		if (h != std::string::npos && h > 0 && h + 1 < f.size()) f = f.substr(0, h) + " - " + f.substr(h + 1);
		return f.substr(0, 31);
	}
	int pages() const { return std::max(1, (int(m_names.size()) + kRows - 1) / kRows); }
	std::string selected() const { return m_sel >= 0 && m_sel < int(m_names.size()) ? m_names[size_t(m_sel)] : std::string(); }
	void select(const std::string &name)
	{
		m_sel = -1;
		for (size_t i = 0; i < m_names.size(); ++i)
			if (m_names[i] == name)
				m_sel = int(i);
		if (m_sel >= 0)
			m_page = m_sel / kRows;
		m_page = std::clamp(m_page, 0, pages() - 1);
	}
	void say(const std::string &s, long long now)
	{
		m_message = s;
		m_messageUntil = now + 4000;
		m_changed = true;
	}
	void save(long long now)
	{
		std::string n;
		{
			std::lock_guard<std::mutex> l(m_mu);
			n = m_name;
		}
		while (!n.empty() && n.back() == ' ')
			n.pop_back();
		if (n.empty()) {
			note("Type a name first");
			return;
		}
		n = xplkit::safeName(n);
		struct stat st {};
		if (::stat(path(n).c_str(), &st) == 0 && (m_confirm != 2 || now > m_confirmUntil)) {
			m_confirm = 2;
			m_confirmUntil = now + 6000;
			note("That name exists: SAVE again to replace it");
			return;
		}
		const bool ok = snapshot && !xplkit::writeUser(m_info, n, snapshot()).empty();
		m_confirm = 0;
		close();
		scan(now, true);
		if (ok) {
			select(n);
			say("Saved " + n, now);
		} else
			say("Could not save", now);
	}
	void note(const std::string &s)
	{
		std::lock_guard<std::mutex> l(m_mu);
		m_kbNote = s;
		m_changed = true;
	}
	void compose()
	{
		std::lock_guard<std::mutex> l(m_mu);
		for (int r = 0; r < kRows; ++r) {
			const int i = m_page * kRows + r;
			m_text[r] = i < int(m_names.size()) ? (!m_factory && m_fav.count(m_names[size_t(i)]) ? "* " : "") + m_names[size_t(i)] : std::string(" ");
		}
		if (!m_message.empty())
			m_text[kInfo] = m_message;
		else if (m_names.empty())
			m_text[kInfo] = m_factory ? "No factory presets here" : "No saved presets yet";
		else
			m_text[kInfo] = std::to_string(m_names.size()) + (m_factory ? " factory" : " saved") + "    page " + std::to_string(m_page + 1) + " of " + std::to_string(pages());
		m_text[kName] = m_open ? (m_kbNote.empty() ? m_name + "_" : m_name + "_      " + m_kbNote) : std::string(" ");
	}

	xplkit::Info m_info;
	std::string m_dir, m_fdir, m_sig, m_message, m_name, m_from, m_kbNote, m_text[kTexts];
	std::vector<std::string> m_names, m_files;
	bool m_factory = false;
	std::set<std::string> m_fav;
	mutable std::mutex m_mu;
	int m_page = 0, m_sel = -1, m_confirm = 0;
	long long m_scanned = -10000, m_messageUntil = 0, m_confirmUntil = 0;
	bool m_open = false, m_changed = true, m_shift = false;
};

} // namespace cm
