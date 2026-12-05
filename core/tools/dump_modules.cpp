// Prints every module's jacks and controls (for tools/panels.py's check).
#include <cstdio>
#include <memory>
#include "cm/all.h"
int main()
{
	auto all = cm::allModules();
	const auto &types = cm::moduleTypes();
	all.push_back(cm::makeModule("STRIP")); // last: the fixed bottom row, not on the menu
	for (auto &m : all) {
		std::printf("MODULE %s\n", m->type());
		for (const cm::Entry &e : cm::registry())
			if (&m != &all.back() && std::string(e.type) == types[size_t(&m - all.data())])
				std::printf("I %s|%s|%s\n", e.id, e.categories, e.description);
		for (auto &j : m->jacks)
			std::printf("J %s|%d\n", j.name, int(j.isOutput));
		for (auto &c : m->controls)
			std::printf("C %s|%d|%g\n", c.name, c.steps, c.value);
		for (const char *l : m->lampNames)
			std::printf("L %s\n", l);
	}
}
