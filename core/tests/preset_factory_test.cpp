// The preset list's two sources: your own presets, and the factory ones the plugin ships (<plugin folder>/Presets).
//   g++ -std=c++17 -I core/src core/tests/preset_factory_test.cpp -o /tmp/preset_factory_test && /tmp/preset_factory_test
#include <dirent.h>
#include <strings.h>
#include <sys/stat.h>

#include <cstdio>
#include <cstdlib>
#include <string>

#include "preset_ui.h"

static int fails = 0;
static void check(const char *what, bool ok, const std::string &got = "") { std::printf("%s %s %s\n", ok ? "PASS" : "FAIL", what, got.c_str()); fails += !ok; }
static void touch(const std::string &p) { if (FILE *f = std::fopen(p.c_str(), "w")) { std::fputs("x", f); std::fclose(f); } }
static bool exists(const std::string &p) { struct stat st {}; return ::stat(p.c_str(), &st) == 0; }

int main()
{
	char tpl[] = "/tmp/pfacXXXXXX";
	const std::string root = mkdtemp(tpl);
	const std::string folder = root + "/VST2 Plugins/Test";
	const std::string fdir = folder + "/Presets";
	const std::string udir = root + "/MPC Documents/Plugin Presets/Instruments/Test";
	if (std::system(("mkdir -p '" + fdir + "' '" + udir + "'").c_str())) return 2;
	for (const char *n : {"000-Basics-Init", "001-Keys-Pluck", "037-900 Series Bass-Ladder Bass", "100-User-mine"}) touch(fdir + "/" + n + ".xpl");
	touch(udir + "/mine.xpl");
	xplkit::Info info;
	info.folder = folder;
	info.name = "Test";
	cm::PresetUi p;
	std::string loaded;
	p.loadFile = [&](const std::string &path) { loaded = path; return true; };
	p.init(info);
	p.scan(0, true);
	p.takeChanged();
	check("your own presets first", p.source() == 0 && p.text(0) == "mine" && p.text(1) == " ");

	p.setSource(1);
	p.takeChanged();
	check("factory: named for people, in the order made", p.text(0) == "Basics - Init" && p.text(1) == "Keys - Pluck" && p.text(2) == "900 Series Bass - Ladder Bass", p.text(2));
	check("the user's mirrored copies are not listed", p.text(3) == " ");
	check("the count says factory", p.text(cm::PresetUi::kInfo).find("3 factory") == 0, p.text(cm::PresetUi::kInfo));

	p.pickRow(2);
	p.button(cm::PresetUi::kLoad, 1000);
	check("Load takes the factory file, not the shown name", loaded == fdir + "/037-900 Series Bass-Ladder Bass.xpl", loaded);
	p.button(cm::PresetUi::kDel, 2000);
	p.button(cm::PresetUi::kDel, 2100);
	p.takeChanged();
	check("Delete is refused, the file stays", exists(fdir + "/037-900 Series Bass-Ladder Bass.xpl") && p.text(cm::PresetUi::kInfo).find("no delete") != std::string::npos, p.text(cm::PresetUi::kInfo));
	p.button(cm::PresetUi::kFav, 3000);
	p.takeChanged();
	check("Fav is for your own presets", p.text(2) == "900 Series Bass - Ladder Bass" && p.text(cm::PresetUi::kInfo).find("your own presets") != std::string::npos, p.text(cm::PresetUi::kInfo));

	p.button(cm::PresetUi::kSaveAs, 4000);
	p.takeChanged();
	check("Save preset goes back to your own list", p.source() == 0 && p.keyboardOpen() && p.text(0) == "mine");
	p.close();
	p.setSource(1);
	p.setSource(0);
	p.takeChanged();
	check("and back", p.source() == 0 && p.text(0) == "mine");
	(void)std::system(("rm -rf '" + root + "'").c_str());
	std::printf("%s\n", fails ? "FAILED" : "PASSED");
	return fails ? 1 : 0;
}
