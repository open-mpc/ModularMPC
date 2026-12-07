// The parts of Rack that the module code refers to and the benchmark never calls.
#include <rack.hpp>

rack::plugin::Plugin *pluginInstance;

namespace rack {
namespace settings {
std::string language;
bool cpuMeter = false;
}
namespace asset {
std::string system(std::string) { return ""; }
}
namespace system {
std::vector<std::string> getEntries(const std::string &, int) { return {}; }
std::string getExtension(const std::string &) { return ""; }
std::string getStem(const std::string &) { return ""; }
std::string join(const std::string &, const std::string &) { return ""; }
double getUnixTime() { return 0; }
double getTime() { return 0; }
bool createDirectories(const std::string &) { return false; }
}
Exception::Exception(const char *, ...) {}
Context *contextGet() { return nullptr; }
namespace logger {
void log(Level, const char *, int, const char *, const char *, ...) {}
}
namespace engine {
float Engine::getParamSmoothValue(Module *, int) { return 0.f; }
void Engine::setParamSmoothValue(Module *, int, float) {}
void Engine::setParamValue(Module *, int, float) {}
float Engine::getParamValue(Module *, int) { return 0.f; }
}
namespace plugin {
Model *modelFromJson(json_t *) { return nullptr; }
}
}

// Never destroyed: the zig builds run static destructors after the plugin has been unloaded, and crash (SYS-100M's own statics
// are made with `new` for the same reason; Rack's cannot be changed). This definition keeps them from being registered.
extern "C" __attribute__((visibility("hidden"))) int __cxa_atexit(void (*)(void *), void *, void *) { return 0; }
