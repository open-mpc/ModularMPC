// The parts of Rack that the module code refers to and the benchmark never calls.
#include <rack.hpp>

rack::plugin::Plugin *pluginInstance;

namespace rack {
Exception::Exception(const char *, ...) {}
Context *contextGet() { return nullptr; }
namespace logger {
void log(Level, const char *, int, const char *, const char *, ...) {}
}
namespace engine {
float Engine::getParamSmoothValue(Module *, int) { return 0.f; }
void Engine::setParamSmoothValue(Module *, int, float) {}
void Engine::setParamValue(Module *, int, float) {}
}
namespace plugin {
Model *modelFromJson(json_t *) { return nullptr; }
}
}
