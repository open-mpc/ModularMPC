// A module pack: modules in a library of their own, loaded by the plugin from <plugin folder>/Packs/*.so (trial, docs/PACKS.md).
// A plain C interface, so a pack and a plugin built at different times still agree. A pack is built with pack_export.h, which keeps the module
// source exactly as it is written for the rack (cm::Module); the plugin wraps what it loads with pack_host.h.
// Change anything here and MPK_ABI goes up: the plugin refuses a pack of another number.
#pragma once
#include <stdint.h>

#define MPK_ABI 2u
#define MPK_VOICES 16
#define MPK_CABLES 16          // cables on one input, each seen by the module as itself

#ifdef __cplusplus
extern "C" {
#endif

typedef struct { const char *name; int32_t output; } MpkJack;
typedef struct { const char *name; double value; int32_t steps; } MpkControl;
typedef struct {
	const char *id, *type;
	int32_t oversample;
	int32_t nJacks;    const MpkJack *jacks;
	int32_t nControls; const MpkControl *controls;
	int32_t nLamps;    const char *const *lamps;
	int32_t nLinks;    const int32_t *links;      // jacks wired together inside: nLinks groups, each a count and that many jacks
} MpkModule;
// Where one signal lives inside the pack: an output jack, or one of an input's cables. The plugin writes a cable's signal there and reads an
// output's. The pointers hold for the module's life, so nothing is looked up each sample. An input is not mixed by the plugin: the module
// sees its cables as the rack has them (a mono cable beside a polyphonic one reaches every voice).
typedef struct { double *first; double *more; int32_t *channels; } MpkWire;   // voice 0, voices 1 .. 15, how many

typedef struct {
	uint32_t abi, count;
	const MpkModule *modules;
	void *(*create)(uint32_t index);
	void (*destroy)(void *m);
	void (*prepare)(void *m, double fs);
	void (*seed)(void *m, uint32_t seed);
	void (*wire)(void *m, uint32_t jack, uint32_t cable, MpkWire *out);      // (an output: cable 0)
	void (*plug)(void *m, uint32_t jack, int32_t plugged, int32_t cables);   // when either changes
	double *(*control)(void *m, uint32_t index);
	void (*tick)(void *m, const double bus[3]);              // bus: cv, gate, trig
	uint32_t (*lamps)(const void *m);
} MpkPack;

typedef const MpkPack *(*MpkEntry)(void);          // the one symbol a pack exports: mpk_pack

#ifdef __cplusplus
}
#endif
