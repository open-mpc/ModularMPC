// A pack's screen file (Packs/*.module.json) damaged in every way, and more pack modules than there is room for. Whatever the file holds, the
// plugin must start, the Modules page must load and apply, and the skin it writes must read. Run by pack_module_test.sh (address and
// undefined-behaviour checkers on).   pack_files_test <plugin folder holding the example pack>
#include <sys/stat.h>
#include <sys/wait.h>
#include <unistd.h>

#include <cstdio>
#include <string>
#include <vector>

#include "cm/pack_host.h"
#include "layout.h"
#include "module_manager.h"
#include "pack_modules.h"

static const int kBuiltIn = lay::kCatalogSize; // the modules the store holds without packs

static int fails = 0;
static void check(const char *what, bool ok, const std::string &more = "")
{
	std::printf("%s %-70s %s\n", ok ? "PASS" : "FAIL", what, more.c_str());
	std::fflush(stdout);
	fails += !ok;
}
static void writeFile(const std::string &p, const std::string &d)
{
	FILE *f = std::fopen(p.c_str(), "wb");
	if (!f || std::fwrite(d.data(), 1, d.size(), f) != d.size()) std::exit(9);
	std::fclose(f);
}
static bool reads(const std::string &json)
{
	try { return skin::Parser(json).parse().t == skin::J::Obj; } catch (const std::exception &) { return false; }
}

// In a process of its own: start as the plugin does, load the page, install the pack's module if it is there, else remove one, apply.
// 0: broke; 1: fine without the pack's module; 2: fine with it. (The exit codes avoid 1, which is what the checkers exit with.)
static int start(const std::string &folder)
{
	std::fflush(stdout);
	const pid_t pid = fork();
	if (pid == 0) {
		std::remove((folder + "/rackset.txt").c_str());
		cm::loadPacks(folder);
		cm::loadPackLayouts(folder);
		mm::Manager m(folder);
		if (!m.load()) _exit(10);
		const bool there = int(m.modules().size()) == kBuiltIn + 1;
		if (!there && int(m.modules().size()) != kBuiltIn) _exit(11);
		if (!(there ? m.queueInstall("example.lfo") : m.queueRemove("basics.vco"))) _exit(12);
		if (!m.apply()) { std::printf("apply: %s\n", m.error().c_str()); std::fflush(stdout); _exit(13); }
		if (!reads(skin::readFile(folder + "/Plugin Skins/TUI.json"))) _exit(14);
		_exit(there ? 42 : 41);
	}
	int st = 0;
	waitpid(pid, &st, 0);
	const int rc = WIFEXITED(st) ? WEXITSTATUS(st) : 99;
	if (rc == 41 || rc == 42) return rc - 40;
	std::printf("   broke with status %d\n", rc);
	return 0;
}

static unsigned rng = 7;
static unsigned rnd(unsigned n) { rng = rng * 1664525u + 1013904223u; return (rng >> 8) % n; }

int main(int argc, char **argv)
{
	const std::string folder = argv[1], file = folder + "/Packs/example.lfo.module.json";
	const std::string good = skin::readFile(file);
	check("undamaged: the module is there and installs", start(folder) == 2);

	// ---- every field, gone or wrong
	const skin::J whole = skin::Parser(good).parse();
	std::vector<skin::J> wrong = {skin::J(5), skin::J("x"), skin::J(""), skin::J::arr(), skin::J::obj(), skin::J()};
	int tried = 0, broke = 0, kept = 0;
	auto attempt = [&](const skin::J &doc, const std::string &what) {
		writeFile(file, skin::dumps(doc));
		const int r = start(folder);
		++tried;
		kept += r == 2;
		if (!r) { ++broke; std::printf("   ... with %s\n", what.c_str()); }
	};
	for (size_t i = 0; i < whole.o.size(); ++i) {
		const std::string key = whole.o[i].first;
		skin::J gone = whole;
		gone.o.erase(gone.o.begin() + long(i));
		attempt(gone, "no " + key);
		for (size_t w = 0; w < wrong.size(); ++w) {
			skin::J d = whole;
			d.o[i].second = wrong[w];
			attempt(d, key + " replaced");
		}
		if (whole.o[i].second.t != skin::J::Obj) continue;
		for (size_t k = 0; k < whole.o[i].second.o.size(); ++k) {
			skin::J g = whole;
			g.o[i].second.o.erase(g.o[i].second.o.begin() + long(k));
			attempt(g, "no " + key + "." + whole.o[i].second.o[k].first);
			for (size_t w = 0; w < wrong.size(); ++w) {
				skin::J d = whole;
				d.o[i].second.o[k].second = wrong[w];
				attempt(d, key + "." + whole.o[i].second.o[k].first + " replaced");
			}
		}
	}
	check("each field removed or replaced by nonsense", !broke, std::to_string(tried) + " files, " + std::to_string(broke) + " broke, " + std::to_string(kept) + " still usable");

	// ---- cut off and scribbled on
	tried = broke = kept = 0;
	for (int n = 0; n < 150; ++n) {
		std::string d = good;
		if (n % 3 == 0) d.resize(rnd(unsigned(d.size())));
		else
			for (unsigned k = 0, m = 1 + rnd(6); k < m; ++k) d[rnd(unsigned(d.size()))] = "{}[]\",:\\x09-"[rnd(12)];
		writeFile(file, d);
		const int r = start(folder);
		++tried;
		kept += r == 2;
		broke += !r;
	}
	check("150 cut off or scribbled on", !broke, std::to_string(broke) + " broke, " + std::to_string(kept) + " still usable");
	writeFile(file, std::string(100000, '['));
	check("100,000 opening brackets", start(folder) == 1);
	writeFile(file, good);

	// ---- made for another build of the plugin's screen
	{
		skin::J old = skin::Parser(good).parse();
		*skin::member(old, "screen") = skin::J("0123456789ab");
		writeFile(file, skin::dumps(old));
		check("a pack made for another screen is left out", start(folder) == 1);
		writeFile(file, good);
	}

	// ---- more pack modules and series than there is room for
	for (const int series : {1, 4, 12}) {
		const int extra = 70;
		std::vector<std::string> made;
		for (int n = 0; n < extra; ++n) {
			std::string d = good;
			const std::string type = "X" + std::to_string(n), id = "many.x" + std::to_string(n), fam = "SERIES " + std::to_string(n % series);
			skin::J j = skin::Parser(d).parse();
			*skin::member(j, "type") = skin::J(type);
			*skin::member(j, "id") = skin::J(id);
			skin::J &info = *skin::member(j, "info");
			*skin::member(info, "shown") = skin::J(type);
			*skin::member(info, "id") = skin::J(id);
			*skin::member(info, "family") = skin::J(fam);
			skin::J &images = *skin::member(j, "images");
			skin::J tile = skin::J::obj(), chip = skin::J::obj();
			tile.add(type, images.at("tile").at("LFO"));
			chip.add(fam, images.at("chip").at("EXAMPLE"));
			*skin::member(images, "tile") = tile;
			*skin::member(images, "chip") = chip;
			made.push_back(folder + "/Packs/zz-many" + std::to_string(n) + ".module.json");
			writeFile(made.back(), skin::dumps(j));
		}
		std::fflush(stdout);
		const pid_t pid = fork();
		if (pid == 0) {
			std::remove((folder + "/rackset.txt").c_str());
			cm::packModuleFiles() = made;
			mm::Manager m(folder);
			if (!m.load() || int(m.modules().size()) != kBuiltIn + extra) _exit(10);
			int queued = 0;
			for (const auto &x : m.modules())
				if (!x.installed) queued += m.queueInstall(x.id);
			if (queued != 64 - kBuiltIn || m.afterCount() != 64) _exit(11);
			if (!m.apply()) { std::printf("   apply: %s\n", m.error().c_str()); std::fflush(stdout); _exit(12); }
			if (!reads(skin::readFile(folder + "/Plugin Skins/TUI.json"))) _exit(13);
			_exit(0);
		}
		int st = 0;
		waitpid(pid, &st, 0);
		check(("70 more modules in " + std::to_string(series) + " series: stops at 64, and the skin applies").c_str(), WIFEXITED(st) && !WEXITSTATUS(st),
		      WIFEXITED(st) ? "status " + std::to_string(WEXITSTATUS(st)) : "died");
		for (const std::string &p : made) std::remove(p.c_str());
	}

	// ---- an update puts the full skin back over a chosen set
	{
		std::remove((folder + "/rackset.txt").c_str());
		const std::string full = skin::readFile(folder + "/Plugin Skins/TUI.json");
		writeFile(folder + "/rackset.txt", "basics.vco\ngone.module\nbasics.vcf\n");
		const bool first = skin::refresh(folder);
		const std::string tui = skin::readFile(folder + "/Plugin Skins/TUI.json");
		check("a skin that does not match the chosen set is rewritten", first && tui != full && reads(tui));
		check("and left alone when it does", !skin::refresh(folder));
		writeFile(folder + "/rackset.txt", "basics.vcf\n");
		check("a changed set is noticed after a skipped check", skin::refresh(folder) && !skin::refresh(folder));
		std::remove((folder + "/rackset.txt").c_str());
		check("no chosen set: the default comes back, once", skin::refresh(folder) && !skin::refresh(folder));
	}
	std::printf("%s\n", fails ? "FAILED" : "PASSED");
	return fails ? 1 : 0;
}
