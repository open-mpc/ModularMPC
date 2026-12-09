// What a downloaded file may not do: write outside a pack's own places, change another's files, or be taken when damaged.
#include <cstdio>
#include <string>
#include <sys/stat.h>

#include "pack_download.h"

static int fails = 0;
static void check(const char *what, bool ok, const std::string &more = "")
{
	std::printf("%s %-62s %s\n", ok ? "PASS" : "FAIL", what, more.c_str());
	fails += !ok;
}
static std::string mpk(const std::vector<std::pair<std::string, std::string>> &files)
{
	std::string head = "MPK1\n", data;
	for (const auto &f : files) { head += f.first + "\t" + std::to_string(f.second.size()) + "\n"; data += f.second; }
	return head + "\n" + data;
}
static std::string slurp(const std::string &p) { try { return skin::readFile(p); } catch (const std::exception &) { return "<none>"; } }

int main(int argc, char **argv)
{
	if (argc < 2) return 2;
	const std::string root = argv[1], folder = root + "/plugin";
	::mkdir(folder.c_str(), 0755);
	::mkdir((folder + "/Plugin Skins").c_str(), 0755);
	skin::writeAtomic(folder + "/Plugin Skins/base.png", "the plugin's own");
	const std::set<std::string> ids = {"x.one"};
	const auto good = mpk({{"Packs/x-native.so", "code"}, {"Packs/x.one.module.json", "{}"}, {"Plugin Skins/one.png", "picture"}, {"Plugin Skins/base.png", "the plugin's own"}});

	check("a good pack goes in", dl::unpack(good, folder, "x", ids).empty() && slurp(folder + "/Packs/x.one.module.json") == "{}");
	check("the same again changes nothing", dl::unpack(good, folder, "x", ids).empty());
	check("its own files may be replaced", dl::unpack(mpk({{"Plugin Skins/one.png", "newer"}}), folder, "x", ids).empty() && slurp(folder + "/Plugin Skins/one.png") == "newer");

	const char *bad[] = {"../escape.png", "Plugin Skins/../../escape.png", "Plugin Skins/a/b.png", "/etc/passwd", "VST/modularmpc-arm64.so", "Store/store.json",
	                     "rackset.txt", "catalog.url", "Packs/other-arm64.so", "Packs/other.module.json", "Packs/.hidden.png", "Plugin Skins/TUI.json",
	                     "Packs/x-arm64.so.new", "Store/cells/a.png", "Plugin Skins/..png"};
	for (const char *p : bad) {
		const std::string err = dl::unpack(mpk({{"Plugin Skins/ok.png", "x"}, {p, "evil"}}), folder, "x", ids);
		check((std::string("refused: ") + p).c_str(), !err.empty() && slurp(folder + "/Plugin Skins/ok.png") == "<none>", err);
	}
	check("another's picture is not changed", !dl::unpack(mpk({{"Plugin Skins/base.png", "mine now"}}), folder, "x", ids).empty() && slurp(folder + "/Plugin Skins/base.png") == "the plugin's own");
	check("not a pack file", !dl::unpack("PK\3\4 a zip", folder, "x", ids).empty());
	check("cut off", !dl::unpack(good.substr(0, good.size() - 3), folder, "x", ids).empty());
	check("a size that is not a number", !dl::unpack("MPK1\nPlugin Skins/a.png\t-1\n\n", folder, "x", ids).empty());
	check("a size out of all proportion", !dl::unpack("MPK1\nPlugin Skins/a.png\t999999999\n\n", folder, "x", ids).empty());
	check("no end of the list", !dl::unpack("MPK1\nPlugin Skins/a.png\t1\n", folder, "x", ids).empty());
	for (size_t n = 0; n < good.size(); ++n) dl::unpack(good.substr(0, n), folder, "x", ids);
	unsigned r = 1;
	for (int i = 0; i < 3000; ++i) {
		std::string d = good;
		for (int k = 0; k < 4; ++k) { r = r * 1664525u + 1013904223u; d[(r >> 8) % d.size()] = "\n\t./9x"[(r >> 4) % 7]; }
		dl::unpack(d, folder, "x", ids);
	}
	check("3000 scribbled files and every cut: nothing broke", slurp(folder + "/Plugin Skins/base.png") == "the plugin's own" && slurp(root + "/escape.png") == "<none>");

	check("SHA-256 of nothing", dl::sha256("") == "e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855");
	check("SHA-256 of abc", dl::sha256("abc") == "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad");
	check("SHA-256 across blocks", dl::sha256(std::string(1000000, 'a')) == "cdc76e5c9914fb9281a1c7e284d73e67f1809a48a497200e046d39ccc7112cd0");

	const std::string entry = "\"series\":\"X\",\"file\":\"x.mpk\",\"sha256\":\"" + std::string(64, 'a') + "\",\"size\":10,\"abi\":\"A\",\"screen\":\"S\",\"modules\":[{\"family\":\"X\",\"id\":\"x.one\",\"type\":\"ONE\",\"name\":\"One\",\"sentence\":\"\",\"categories\":[],\"controls\":[],\"inputs\":[],\"outputs\":[],\"units\":1,\"rank\":5}]}";
	const std::string cat = "{\"packs\":[{\"pack\":\"x\"," + entry + ",{\"pack\":\"../y\"," + entry + ",{\"pack\":\"z\"}]}";
	check("a catalog: the odd entries are left out", dl::readCatalog(cat, "A", "S").size() == 1);
	check("another build's packs are not offered", dl::readCatalog(cat, "B", "S").empty() && dl::readCatalog(cat, "A", "T").empty());
	check("not a catalog", dl::readCatalog("<html>404</html>", "A", "S").empty() && dl::readCatalog(std::string(100000, '['), "A", "S").empty());
	std::printf("%s\n", fails ? "FAILED" : "PASSED");
	return fails ? 1 : 0;
}
