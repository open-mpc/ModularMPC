// The C++ skin composer against the Python reference: both write a skin for the same ids; tests/compose_check.sh compares them.
//   ./compose_test <store dir> <skin dir> [id ...]     (writes TUI.json and cells.png there and rackset.txt in its parent, as compose_skin.py)
#include <cstdio>
#include <string>
#include <vector>

#include "skin_compose.h"

int main(int argc, char **argv)
{
	if (argc < 3) { std::fprintf(stderr, "usage: compose_test <store dir> <skin dir> [id ...]\n"); return 2; }
	try {
		const skin::Store st = skin::loadStore(argv[1]);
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
