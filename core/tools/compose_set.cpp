// Composes a plugin folder's skin with the packs in it, as the plugin does at start (skin::refresh), so that a freshly installed folder
// shows the right screen the first time: compose_set <plugin folder> [--merged <dir>].
// --merged writes the store with the packs' modules in it to <dir> instead (the tests of the composer and the module manager run on that). Needs no pack library of this computer: it reads the screen files.
#include <algorithm>
#include <cstdio>
#include <dirent.h>

#include "pack_store.h"

int main(int argc, char **argv)
{
	if (argc != 2 && !(argc == 4 && std::string(argv[2]) == "--merged")) return 2;
	const std::string folder = argv[1], dir = folder + "/Packs";
	if (DIR *d = ::opendir(dir.c_str())) {
		while (const dirent *e = ::readdir(d)) {
			const std::string n = e->d_name;
			if (n.size() > 12 && n.compare(n.size() - 12, 12, ".module.json") == 0) cm::packModuleFiles().push_back(dir + "/" + n);
		}
		::closedir(d);
	}
	std::sort(cm::packModuleFiles().begin(), cm::packModuleFiles().end());
	if (argc == 4) {
		skin::Store st = skin::loadStore(folder + "/Store");
		skin::mergePacks(st);
		skin::writeAtomic(std::string(argv[3]) + "/store.json", skin::dumps(st.s));
		return 0;
	}
	skin::refresh(folder);
	std::vector<std::string> ids;
	if (!skin::readIds(folder + "/skin.set", ids)) {
		std::fprintf(stderr, "compose_set: the skin was not composed\n");
		return 1;
	}
	std::remove((folder + "/skin.checked").c_str()); // (it holds this computer's paths and times)
	std::printf("skin composed: %zu modules, %zu pack files\n", ids.size(), cm::packModuleFiles().size());
	return 0;
}
