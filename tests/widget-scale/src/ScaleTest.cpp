// Widget-scale test (tests/widget-scale): SYSM-100's parameters and a skin with many more module types, no sound. Q-Links 1-8
// choose the module in each screen column; every change and the rate of host calls go to scaletest.log in the plugin folder.
// Uses the Patch Lab slot (uid S1Lb) that the device already lists, so it needs no MPC restart.
#include <atomic>
#include <cstdarg>
#include <chrono>
#include <cstdio>
#include <cstring>
#include <string>
#include <thread>
#include "mpc_plugin.h"
#include "../../../sysm-100/src/params.h"
#include "scale.h"

namespace {
long long nowMs() { return std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now().time_since_epoch()).count(); }
bool isView(int i) { const char *id = prm::kDefs[i].id; return id[0] == 'v' && id[1] >= '0' && id[1] <= '9' && !std::strcmp(id + 2, "_module"); }
}

class ScaleTest : public mpc::Plugin {
public:
	ScaleTest() : mpc::Plugin(info())
	{
		for (int i = 0; i < prm::kNum; ++i) {
			const prm::Def &d = prm::kDefs[i];
			mpc::Param p;
			if (isView(i)) {
				std::vector<std::string> v{"Empty"};
				for (int t = 1; t <= kScaleTypes; ++t) v.push_back("Type " + std::to_string(t));
				v.push_back("Covered");
				p = mpc::choiceParam(d.id, ("Column " + std::to_string(d.id[1] - '0' + 1)).c_str(), v, 0);
			} else if (d.kind == prm::kChoice) {
				std::vector<std::string> v;
				for (int c = 0; c < d.count; ++c) v.push_back(std::to_string(c));
				p = mpc::choiceParam(d.id, d.id, v, 0);
			} else if (d.kind == prm::kBool) p = mpc::boolParam(d.id, d.id, false);
			else if (d.kind == prm::kInt || d.kind == prm::kFrame) p = mpc::intParam(d.id, d.id, 0, d.count - 1, 0);
			else p = mpc::floatParam(d.id, d.id, 0.f, 1.f, 0.5f, "", 3);
			p.automatable = false;
			addParam(p);
		}
		t0_ = nowMs();
		log_ = std::fopen((mpc::detail::computePluginFolder() + "/scaletest.log").c_str(), "w");
		logf("constructed: %d parameters, %d module types", prm::kNum, kScaleTypes);
		worker_ = std::thread([this] {
			int quiet = 0;
			while (!quit_.load()) {
				std::this_thread::sleep_for(std::chrono::seconds(1));
				const int n = calls_.exchange(0);
				if (n || quiet < 3) logf("host parameter calls in the last second: %d", n);
				quiet = n ? 0 : quiet + 1;
			}
		});
	}
	~ScaleTest() override
	{
		quit_.store(true);
		if (worker_.joinable()) worker_.join();
		logf("closed");
		if (log_) std::fclose(log_);
	}
	void parameterChanged(int index, float plain) override
	{
		calls_.fetch_add(1);
		if (index >= 0 && index < prm::kNum && isView(index)) logf("%s -> %d", prm::kDefs[index].id, int(plain + 0.5f));
	}
	void process(mpc::ProcessContext &ctx) override
	{
		for (int c = 0; c < ctx.numOutputs; ++c) std::memset(ctx.outputs[c], 0, sizeof(float) * size_t(ctx.numFrames));
	}

private:
	static mpc::PluginInfo info()
	{
		mpc::PluginInfo i;
		i.name = "Patch Lab";
		i.vendor = "sd88me";
		i.uniqueId = MPC_FOURCC('S', '1', 'L', 'b');
		i.version = 2;
		i.isInstrument = true;
		i.numInputs = 0;
		i.numOutputs = 2;
		return i;
	}
	void logf(const char *fmt, ...)
	{
		if (!log_) return;
		char b[256];
		va_list ap;
		va_start(ap, fmt);
		std::vsnprintf(b, sizeof b, fmt, ap);
		va_end(ap);
		std::fprintf(log_, "%8lld %s\n", nowMs() - t0_, b);
		std::fflush(log_);
	}
	FILE *log_ = nullptr;
	long long t0_ = 0;
	std::atomic<int> calls_{0};
	std::atomic<bool> quit_{false};
	std::thread worker_;
};

MPC_PLUGIN_ENTRY(ScaleTest)
