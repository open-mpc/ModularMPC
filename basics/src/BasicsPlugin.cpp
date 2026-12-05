// BASICS: a polyphonic modular synthesizer of open-source modules, on the ModularMPC rack (../core).
#include "pack.h"
#include "../../core/src/rack_plugin.h"

extern "C" MPC_EXPORT AEffect *VSTPluginMain(audioMasterCallback host)
{
	if (host != nullptr && host(nullptr, audioMasterVersion, 0, 0, nullptr, 0.0f) == 0)
		return nullptr;
	return mpc::detail::createEffect(new RackPlugin(), host);
}
