// Modules by name or id, from the pack's registry().
#pragma once
#include <memory>
#include <string>
#include <vector>

#include "output.h"
#include "pack_host.h"
#include "registry.h"

namespace cm {

inline const std::vector<std::string> &moduleTypes()
{
	static const std::vector<std::string> &t = *new std::vector<std::string>([] {
		std::vector<std::string> v;
		for (const Entry &e : registry())
			v.push_back(e.type);
		return v;
	}());
	return t;
}

inline std::unique_ptr<Module> makeModule(const std::string &type)
{
	for (const Entry &e : registry())
		if (type == e.type)
			return e.make();
	if (type == "OUTPUT") return std::make_unique<OutputModule>();
	if (type == "STRIP") return std::make_unique<StripModule>();
	return nullptr;
}

inline std::unique_ptr<Module> makeById(const std::string &id)
{
	if (auto m = makeFromPack(id)) return m; // (module packs, pack_host.h: a pack's module takes a built-in one's place)
	for (const Entry &e : registry())
		if (id == e.id)
			return e.make();
	return id == "strip" ? std::make_unique<StripModule>() : nullptr;
}

inline std::vector<std::unique_ptr<Module>> allModules()
{
	std::vector<std::unique_ptr<Module>> v;
	for (const Entry &e : registry())
		v.push_back(e.make());
	return v;
}

} // namespace cm
