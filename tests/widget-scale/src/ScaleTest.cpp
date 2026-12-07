// Widget-scale test (tests/widget-scale): SYS-100M's parameters and a skin with many more module types, no sound. Q-Links 1-8
// choose the module in each screen column; every change and the rate of host calls go to scaletest.log in the plugin folder.
// Uses the Patch Lab slot (uid S1Lb) that the device already lists, so it needs no MPC restart.
#include <dirent.h>
#include <dlfcn.h>
#include <sys/stat.h>
#include <vector>
#include <atomic>
#include <cstdarg>
#include <chrono>
#include <cstdio>
#include <cstring>
#include <string>
#include <thread>
#include "mpc_plugin.h"
#include "../../../sys-100m/src/params.h"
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
			if (i >= prm::k_q01 && i < prm::k_q01 + 8)
				p = mpc::floatParam(d.id, ("Column " + std::to_string(i - prm::k_q01 + 1)).c_str(), 0.f, 1.f, 0.f, "", 3);
			else if (isView(i)) {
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
			long long last = nowMs();
			bool fetched = false, installed = false;
			while (!quit_.load()) {
				std::this_thread::sleep_for(std::chrono::milliseconds(20));
				for (int k = 0; k < 8; ++k) { // a Q-Link turned: that column's module, told to the host as SYS-100M does
					const int t = want_[k].exchange(-1);
					if (t < 0) continue;
					const int i = prm::k_v0_module + k * prm::kViewStride;
					values_[size_t(i)]->store(float(t) / float(kScaleTypes + 1), std::memory_order_relaxed);
					pushing_.store(i);
					notifyHostParameterChanged(i);
					pushing_.store(-1);
					logf("column %d -> type %d", k + 1, t);
				}
				if (!fetched && nowMs() - t0_ > 5000) { fetched = true; fetchTest(); }
				if (!installed && nowMs() - t0_ > 20000) { installed = true; installSkin(); }
				if (nowMs() - last < 1000) continue;
				last = nowMs();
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
		if (index < 0 || index >= prm::kNum || index == pushing_.load()) return;
		if (index >= prm::k_q01 && index < prm::k_q01 + 8) {
			const int t = int(plain * float(kScaleTypes + 1) + 0.5f);
			if (t != lastQ_[index - prm::k_q01]) { lastQ_[index - prm::k_q01] = t; want_[index - prm::k_q01].store(t); }
		} else if (isView(index)) logf("%s -> %d", prm::kDefs[index].id, int(plain + 0.5f));
		else if (seen_++ < 400) logf("parameter %d (%s) = %.3f", index, prm::kDefs[index].id, double(plain));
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
	// ---- test 2: a download from inside the plugin, through the system libcurl (as the Plugin Manager does)
	static size_t onData(char *p, size_t sz, size_t n, void *ud) { static_cast<std::string *>(ud)->append(p, sz * n); return sz * n; }
	void fetchTest()
	{
		void *h = dlopen("libcurl.so.4", RTLD_NOW | RTLD_LOCAL);
		if (!h) { logf("download: no libcurl.so.4 (%s)", dlerror()); return; }
		using Curl = void;
		auto init = (Curl * (*)()) dlsym(h, "curl_easy_init");
		auto setopt = (int (*)(Curl *, int, ...)) dlsym(h, "curl_easy_setopt");
		auto perform = (int (*)(Curl *)) dlsym(h, "curl_easy_perform");
		auto cleanup = (void (*)(Curl *)) dlsym(h, "curl_easy_cleanup");
		auto err = (const char *(*)(int)) dlsym(h, "curl_easy_strerror");
		if (!init || !setopt || !perform || !cleanup || !err) { logf("download: libcurl symbols missing"); return; }
		const char *url = "https://open-mpc.github.io/catalog.json";
		std::string body;
		Curl *c = init();
		setopt(c, 10002, url);                                  // URL
		setopt(c, 52, 1L);                                      // FOLLOWLOCATION
		setopt(c, 45, 1L);                                      // FAILONERROR
		setopt(c, 10018, "modularmpc-test/0.1");                  // USERAGENT
		struct stat st {};
		if (::stat("/etc/ssl/certs/ca-certificates.crt", &st) == 0) setopt(c, 10065, "/etc/ssl/certs/ca-certificates.crt"); // CAINFO
		setopt(c, 78, 15L);                                     // CONNECTTIMEOUT
		setopt(c, 20011, &ScaleTest::onData);                   // WRITEFUNCTION
		setopt(c, 10001, &body);                                // WRITEDATA
		const long long t = nowMs();
		const int rc = perform(c);
		cleanup(c);
		if (rc) logf("download %s: FAILED: %s", url, err(rc));
		else logf("download %s: OK, %zu bytes in %lld ms, starts: %.40s", url, body.size(), nowMs() - t, body.c_str());
	}
	// ---- test 1: the plugin rewrites its own skin (staged/ -> Plugin Skins/), each file by .new + rename, TUI.json last
	static bool copyFile(const std::string &from, const std::string &to)
	{
		FILE *a = std::fopen(from.c_str(), "rb");
		if (!a) return false;
		FILE *b = std::fopen((to + ".new").c_str(), "wb");
		if (!b) { std::fclose(a); return false; }
		char buf[65536];
		size_t n;
		bool ok = true;
		while ((n = std::fread(buf, 1, sizeof buf, a)) > 0) ok &= std::fwrite(buf, 1, n, b) == n;
		std::fclose(a);
		ok &= std::fclose(b) == 0;
		return ok && std::rename((to + ".new").c_str(), to.c_str()) == 0;
	}
	void installSkin()
	{
		const std::string dir = mpc::detail::computePluginFolder(), staged = dir + "/staged", skins = dir + "/Plugin Skins";
		struct stat st {};
		if (::stat((skins + "/installed.txt").c_str(), &st) == 0) { logf("skin: already the rebuilt one (installed.txt)"); return; }
		DIR *d = ::opendir(staged.c_str());
		if (!d) { logf("skin: no staged/ folder"); return; }
		std::vector<std::string> files;
		while (dirent *e = ::readdir(d)) if (e->d_name[0] != '.' && std::strcmp(e->d_name, "TUI.json")) files.push_back(e->d_name);
		::closedir(d);
		files.push_back("TUI.json");
		const long long t = nowMs();
		int ok = 0;
		for (const std::string &f : files) ok += copyFile(staged + "/" + f, skins + "/" + f);
		FILE *m = std::fopen((skins + "/installed.txt").c_str(), "w");
		if (m) { std::fputs("rebuilt by the plugin\n", m); std::fclose(m); }
		logf("skin: %d of %zu files written in %lld ms: remove and re-add the plugin to see it", ok, files.size(), nowMs() - t);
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
	std::atomic<int> calls_{0}, pushing_{-1}, seen_{0};
	std::atomic<int> want_[8] = {{-1}, {-1}, {-1}, {-1}, {-1}, {-1}, {-1}, {-1}};
	int lastQ_[8] = {-1, -1, -1, -1, -1, -1, -1, -1};
	std::atomic<bool> quit_{false};
	std::thread worker_;
};

MPC_PLUGIN_ENTRY(ScaleTest)
