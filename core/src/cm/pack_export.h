// A pack's one exported function. `fill(std::vector<cm::Entry> &)` adds the pack's modules (its add<Series>() in entries.h):
//   #include "pack_export.h"
//   #include "cm/entries.h"
//   MPK_PACK(cm::addMySeries)
// core/tools/make_pack.py writes this file and builds it.
#pragma once
#include <vector>

#include "pack_abi.h"

#define MPK_PACK(fill)                                                                                                  \
	extern "C" __attribute__((visibility("default"))) const MpkPack *mpk_pack()                                          \
	{                                                                                                                   \
		static const std::vector<cm::Entry> &v = *new std::vector<cm::Entry>([] {                                       \
			std::vector<cm::Entry> r;                                                                                   \
			fill(r);                                                                                                    \
			return r;                                                                                                   \
		}());                                                                                                           \
		static const MpkPack p = {cm::kPackMagic, cm::abiStamp(), uint32_t(v.size()), v.data()};                         \
		return &p;                                                                                                      \
	}
