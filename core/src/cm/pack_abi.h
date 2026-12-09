// A module pack is a library of ordinary cm::Modules, built against exactly these headers by the same compiler (VCV Rack's way): the rack
// calls a pack's module as it calls its own, at no extra cost. The stamp says what it was built against; the plugin refuses any other.
// So a change to the module headers, or a new compiler, means every pack is built again (the project's builds do that).
#pragma once
#include <cstdint>

#include "abi_stamp.h" // CM_ABI_HASH (core/tools/stamps.py)
#include "module.h"
#include "registry.h"

#define CM_STR_(x) #x
#define CM_STR(x) CM_STR_(x)
#ifdef _LIBCPP_VERSION
#define CM_STDLIB "libc++ " CM_STR(_LIBCPP_VERSION)
#else
#define CM_STDLIB "libstdc++ " CM_STR(__GLIBCXX__)
#endif

namespace cm {
constexpr uint32_t kPackMagic = 0x334b504du; // "MPK3"
inline const char *abiStamp() { return CM_ABI_HASH "; " __VERSION__ "; " CM_STDLIB; }
} // namespace cm

extern "C" {
// What mpk_pack() returns. magic and stamp are read first; the rest only when both are right.
struct MpkPack {
	uint32_t magic;
	const char *stamp;
	uint32_t count;
	const cm::Entry *entries;
};
typedef const MpkPack *(*MpkEntry)(void);
}
