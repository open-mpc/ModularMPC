// Builds a module pack from ordinary rack modules. In one .cpp of the pack:
//     #include "pack_export.h"
//     #include "cm/lfo.h"
//     MPK_PACK({"example.lfo", "LFO", [] { return std::unique_ptr<cm::Module>(new cm::Lfo()); }})
#pragma once
#include <memory>
#include <vector>

#include "module.h"
#include "pack_abi.h"

namespace mpk {

struct Item { const char *id, *type; std::unique_ptr<cm::Module> (*make)(); };

// A module in the pack: each input has private sources, one for each cable the plugin may put on it.
struct Live {
	std::unique_ptr<cm::Module> m;
	std::vector<cm::Jack> src;                   // [cable * jacks + jack]: every input's first cable together, then the second
};

struct Pack {
	std::vector<Item> items;
	std::vector<MpkModule> mods;
	std::vector<std::unique_ptr<cm::Module>> proto;      // holds the names the descriptors point at
	std::vector<std::vector<MpkJack>> jacks;
	std::vector<std::vector<MpkControl>> controls;
	std::vector<std::vector<int32_t>> links;
	MpkPack out{};
};

inline Pack &pack()
{
	static Pack &p = *new Pack();      // never destroyed: static destructors at dlclose crash the zig builds
	return p;
}

static_assert(sizeof(int) == sizeof(int32_t), "MpkWire::channels");

inline void *create(uint32_t i)
{
	if (i >= pack().items.size()) return nullptr;
	Live *l = new Live();
	l->m = pack().items[i].make();
	l->src.resize(l->m->jacks.size() * MPK_CABLES);
	for (cm::Jack &j : l->m->jacks)
		if (!j.isOutput) j.net.reserve(MPK_CABLES);       // so that plugging a cable does not allocate on the audio thread
	return l;
}
inline void destroy(void *p) { delete static_cast<Live *>(p); }
inline void prepare(void *p, double fs) { static_cast<Live *>(p)->m->prepare(fs); }
inline void seed(void *p, uint32_t s) { static_cast<Live *>(p)->m->seed(s); }
inline uint32_t lamps(const void *p) { return static_cast<const Live *>(p)->m->lamps(); }
inline void wire(void *p, uint32_t i, uint32_t k, MpkWire *w)
{
	Live &l = *static_cast<Live *>(p);
	cm::Jack &j = l.m->jacks[i].isOutput ? l.m->jacks[i] : l.src[k * l.m->jacks.size() + i];
	w->first = &j.out;
	w->more = j.more;
	w->channels = reinterpret_cast<int32_t *>(&j.channels);
}
inline void plug(void *p, uint32_t i, int32_t on, int32_t cables)
{
	Live &l = *static_cast<Live *>(p);
	cm::Jack &j = l.m->jacks[i];
	j.plugged = on != 0;
	if (j.isOutput) return;
	j.net.clear();
	for (int32_t k = 0; k < cables && k < MPK_CABLES; ++k) j.net.push_back(&l.src[size_t(k) * l.m->jacks.size() + i]);
}
inline double *control(void *p, uint32_t i) { return &static_cast<Live *>(p)->m->controls[i].value; }
inline void tick(void *p, const double bus[3])
{
	cm::Bus b;
	b.cv = bus[0]; b.gate = bus[1]; b.trig = bus[2];
	static_cast<Live *>(p)->m->tick(b);
}

inline const MpkPack *make(std::initializer_list<Item> items)
{
	Pack &p = pack();
	if (p.out.abi) return &p.out;
	p.items.assign(items);
	const size_t n = p.items.size();
	p.jacks.resize(n);
	p.controls.resize(n);
	p.links.resize(n);
	for (size_t i = 0; i < n; ++i) {
		p.proto.push_back(p.items[i].make());
		cm::Module &m = *p.proto.back();
		for (const cm::Jack &j : m.jacks) p.jacks[i].push_back({j.name, j.isOutput ? 1 : 0});
		for (const cm::Control &c : m.controls) p.controls[i].push_back({c.name, c.value, c.steps});
		for (const auto &g : m.links) {
			p.links[i].push_back(int32_t(g.size()));
			p.links[i].insert(p.links[i].end(), g.begin(), g.end());
		}
		p.mods.push_back({p.items[i].id, p.items[i].type, m.oversample(), int32_t(p.jacks[i].size()), p.jacks[i].data(), int32_t(p.controls[i].size()),
		                  p.controls[i].data(), int32_t(m.lampNames.size()), m.lampNames.data(), int32_t(m.links.size()), p.links[i].data()});
	}
	p.out = {MPK_ABI, uint32_t(n), p.mods.data(), create, destroy, prepare, seed, wire, plug, control, tick, lamps};
	return &p.out;
}

} // namespace mpk

#define MPK_PACK(...) extern "C" __attribute__((visibility("default"))) const MpkPack *mpk_pack(void) { return mpk::make({__VA_ARGS__}); }
