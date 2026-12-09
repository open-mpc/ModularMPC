// The C++ skin composer against the Python reference: both write a skin for the same ids; tests/compose_check.sh compares them.
//   ./compose_test <store dir> <skin dir> [id ...]     (writes TUI.json and cells.png there and rackset.txt in its parent, as compose_skin.py)
#include <algorithm>
#include <cstdio>
#include <dirent.h>
#include <string>
#include <vector>

#include "pack_store.h"

int main(int argc, char **argv)
{
	if (argc < 3) { std::fprintf(stderr, "usage: compose_test <store dir> <skin dir> [id ...]\n"); return 2; }
	try {
		skin::Store st = skin::loadStore(argv[1]);
		const std::string packs = std::string(argv[1]) + "/../Packs"; // a plugin folder's packs, as the plugin merges them
		if (DIR *d = ::opendir(packs.c_str())) {
			while (const dirent *e = ::readdir(d)) {
				const std::string n = e->d_name;
				if (n.size() > 12 && n.compare(n.size() - 12, 12, ".module.json") == 0) cm::packModuleFiles().push_back(packs + "/" + n);
			}
			::closedir(d);
		}
		std::sort(cm::packModuleFiles().begin(), cm::packModuleFiles().end());
		skin::mergePacks(st);
		std::vector<std::string> ids;
		for (int i = 3; i < argc; ++i) ids.push_back(argv[i]);
		const std::string out = argv[2];
		const int n = skin::write(st, ids, out, out + "/../rackset.txt");
		std::printf("composed: %d modules\n", n);
	} catch (const std::exception &e) {
		std::fprintf(stderr, "compose_test: %s\n", e.what());
		return 1;
	}
	return 0;
}
