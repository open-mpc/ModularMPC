// Starred presets: they sort first, show "* ", survive a restart (favourites.txt), and go when the preset is deleted.
//   g++ -std=c++17 -I core/src core/tests/preset_fav_test.cpp -o /tmp/preset_fav_test && /tmp/preset_fav_test
#include <dirent.h>
#include <strings.h>
#include <sys/stat.h>

#include <cstdio>
#include <cstdlib>
#include <string>

#include "preset_ui.h"

static int fails = 0;
static void check(const char *what, bool ok) { std::printf("%s %s\n", ok ? "PASS" : "FAIL", what); fails += !ok; }
static void touch(const std::string &p) { if (FILE *f = std::fopen(p.c_str(), "w")) { std::fputs("x", f); std::fclose(f); } }

int main()
{
	char tpl[] = "/tmp/pfavXXXXXX";
	const std::string root = mkdtemp(tpl);
	const std::string folder = root + "/VST2 Plugins/Test";
	const std::string dir = root + "/MPC Documents/Plugin Presets/Instruments/Test";
	if (std::system(("mkdir -p '" + folder + "' '" + dir + "'").c_str())) return 2;
	for (const char *n : {"a", "b", "c"}) touch(dir + "/" + n + ".xpl");
	xplkit::Info info;
	info.folder = folder;
	info.name = "Test";
	auto make = [&](cm::PresetUi &p) { p.init(info); p.scan(0, true); p.takeChanged(); };

	cm::PresetUi p;
	make(p);
	check("alphabetical at first", p.text(0) == "a" && p.text(1) == "b" && p.text(2) == "c");
	p.pickRow(2);
	p.button(cm::PresetUi::kStar, 1000);
	p.takeChanged();
	check("a starred preset goes first with a star", p.text(0) == "* c" && p.text(1) == "a");
	check("and stays selected", p.selectedRow() == 0);
	check("saved beside the presets", xplkit::readAll(dir + "/favourites.txt") == "c\n");
	cm::PresetUi q;
	make(q);
	check("it survives a restart", q.text(0) == "* c" && q.text(2) == "b");
	q.pickRow(0);
	q.button(cm::PresetUi::kStar, 2000);
	q.takeChanged();
	check("starring again takes the star off", q.text(0) == "a" && q.text(2) == "c");
	q.pickRow(1);
	q.button(cm::PresetUi::kStar, 3000);
	q.pickRow(0);
	q.button(cm::PresetUi::kDel, 4000);
	q.button(cm::PresetUi::kDel, 4100);
	q.takeChanged();
	cm::PresetUi r;
	make(r);
	check("deleting a starred preset forgets it", r.text(0) == "a" && xplkit::readAll(dir + "/favourites.txt").find("b") == std::string::npos);
	(void)std::system(("rm -rf '" + root + "'").c_str());
	std::printf("%s\n", fails ? "FAILED" : "PASSED");
	return fails ? 1 : 0;
}
