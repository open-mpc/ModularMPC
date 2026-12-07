// SYS-100M: a modular synthesizer after the System 100M. The circuit models are in src/cm, the identity and first patch in
// src/pack.h, the rack and the plugin itself in ../core.
#include "pack.h"
#include "../../core/src/rack_plugin.h"

extern "C" MPC_EXPORT AEffect *VSTPluginMain(audioMasterCallback host)
{
	if (host != nullptr && host(nullptr, audioMasterVersion, 0, 0, nullptr, 0.0f) == 0)
		return nullptr;
	return mpc::detail::createEffect(new RackPlugin(), host);
}
