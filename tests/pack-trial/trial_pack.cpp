// The trial module pack: the SYS-55 921 oscillator, built as a library of its own under the built-in one's id, so it takes its place.
#include "pack_export.h"
#include "../../sys-55/src/cm/g921.h"

MPK_PACK({"sys55.921", "921", [] { return std::unique_ptr<cm::Module>(new cm::G921()); }})
