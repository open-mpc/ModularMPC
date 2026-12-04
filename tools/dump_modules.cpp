// Prints every module's jacks and controls (for tools/panels.py's check).
#include <cstdio>
#include <memory>
#include "cm/all.h"
int main()
{
	for (auto &m : cm::allModules()) {
		std::printf("MODULE %s\n", m->type());
		for (auto &j : m->jacks)
			std::printf("J %s|%d\n", j.name, int(j.isOutput));
		for (auto &c : m->controls)
			std::printf("C %s|%d|%g\n", c.name, c.steps, c.value);
	}
}
