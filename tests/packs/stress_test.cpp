// Stress test of module packs (offline, and the timing part on a device).
//   stress_test <dir with case folders c0..cN>        broken packs and heavy use
//   stress_test <folder with Packs/> time             a full rack's cost, built in against from a pack
#include <atomic>
#include <sys/wait.h>
#include <unistd.h>

#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <thread>
#include <vector>

#include "pack_host.h"
#include "poly_module.h"
#include "../../sys-55/src/cm/g921.h"

static int failed = 0;
static void check(const char *what, bool ok, const std::string &more = "") { std::printf("%s %-70s %s\n", ok ? "PASS" : "FAIL", what, more.c_str()); std::fflush(stdout); failed += !ok; }

static std::unique_ptr<cm::Module> builtin(const std::string &id)
{
	if (id == "sys55.921") return std::make_unique<cm::G921>();
	return nullptr;
}

// load a case folder in a process of its own: returns the number of pack modules, or -1 if the process died
static int inChild(const std::string &folder, std::string *log = nullptr)
{
	int fd[2];
	if (pipe(fd)) return -2;
	std::fflush(stdout);
	const pid_t pid = fork();
	if (pid == 0) {
		close(fd[0]);
		if (!std::getenv("PACK_TEST_VERBOSE") && !std::freopen("/dev/null", "w", stderr)) _exit(98);
		cm::loadPacks(folder, builtin);
		std::string out = std::to_string(cm::packs().modules.size()) + "\n";
		for (const auto &l : cm::packs().log) out += l + "; ";
		if (write(fd[1], out.data(), out.size()) < 0) _exit(97);
		_exit(0);
	}
	close(fd[1]);
	std::string got;
	char b[512];
	for (ssize_t n; (n = read(fd[0], b, sizeof b)) > 0;) got.append(b, size_t(n));
	close(fd[0]);
	int status = 0;
	waitpid(pid, &status, 0);
	if (!WIFEXITED(status) || WEXITSTATUS(status)) return -1;
	if (log) *log = got.substr(got.find('\n') + 1);
	return std::atoi(got.c_str());
}

static unsigned rng = 12345;
static double rnd() { rng = rng * 1664525u + 1013904223u; return double(rng >> 8) / double(1u << 24); }

int main(int argc, char **argv)
{
	const std::string root = argv[1];
	if (argc > 2) { // ---- a full rack's cost
		cm::loadPacks(root, builtin);
		auto run = [&](bool fromPack) {
			std::vector<std::unique_ptr<cm::Module>> rack;
			cm::Jack src;
			src.isOutput = true;
			for (int i = 0; i < 24; ++i) {
				rack.push_back(fromPack ? cm::makeFromPack("sys55.921") : builtin("sys55.921"));
				rack.back()->prepare(96000);
				for (auto &j : rack.back()->jacks)
					if (!j.isOutput) { j.plugged = true; j.net.assign(1, &src); }
			}
			const int N = 96000 * 2;
			const auto a = std::chrono::steady_clock::now();
			for (int n = 0; n < N; ++n) {
				src.out = (n & 255) / 256.0;
				for (auto &m : rack) m->tick(cm::Bus{});
			}
			return std::chrono::duration<double>(std::chrono::steady_clock::now() - a).count() / 2.0 * 100.0; // percent of one core
		};
		double own = 1e9, pk = 1e9;
		for (int r = 0; r < 5; ++r) { own = std::min(own, run(false)); pk = std::min(pk, run(true)); }
		std::printf("24 oscillators, percent of one core: built in %.1f, from a pack %.1f (+%.1f, %.2f each)\n", own, pk, pk - own, (pk - own) / 24);
		return 0;
	}

	// ---- broken and hostile packs, each loaded by a process of its own
	struct Case { int n, want; const char *what; };
	const Case cases[] = {{0, 2, "a good pack: both modules"}, {1, 0, "no entry point"}, {2, 0, "built against other headers or by another compiler"},
	                      {3, 1, "4000 jacks: that module left out"}, {4, 0, "not a pack of this format"}, {6, 1, "internal wiring to a jack that is not there"},
	                      {7, 0, "modules that cannot be made"}, {8, 0, "replaces the 921 with different jacks"}, {9, 0, "claims 100000 modules"},
	                      {10, 1, "a module with no id"}, {15, 0, "no list of modules"}, {11, 0, "random bytes"}, {12, 0, "a truncated library"},
	                      {13, 0, "an empty file"}, {14, 0, "a library for another processor"}};
	for (const Case &c : cases) {
		std::string log;
		const int got = inChild(root + "/c" + std::to_string(c.n), &log);
		check(c.what, got == c.want, got == -1 ? "the process died" : got != c.want ? log : "");
	}
	{
		const std::string d = root + "/c5";
		std::remove((d + "/Packs/p-native.so.failed").c_str());
		const int first = inChild(d);
		const bool marked = access((d + "/Packs/p-native.so.failed").c_str(), F_OK) == 0;
		std::string log;
		const int second = inChild(d, &log);
		check("a pack that crashes while loading: once, then skipped", first == -1 && marked && second == 0 && log.find("skipped") != std::string::npos, log);
	}
	{
		std::string log;
		const int got = inChild(root + "/mixed", &log);
		check("a broken pack beside a good one: the good one still loads", got == 2, log);
	}
	check("no Packs folder: nothing happens", inChild(root + "/nothing") == 0);

	// ---- heavy use of a good pack
	cm::loadPacks(root + "/c0", builtin);
	check("loaded for the heavy tests", cm::packs().modules.size() == 2);
	{
		for (int i = 0; i < 20000; ++i) {
			auto m = cm::makeFromPack(i & 1 ? "sys55.921" : "stress.poly");
			m->prepare(i & 2 ? 44100 : 192000);
			m->tick(cm::Bus{});
		}
		check("20000 modules made and thrown away (preset changing)", true);
	}
	{
		PolyTest own;
		auto pm = cm::makeFromPack("stress.poly");
		own.prepare(96000); pm->prepare(96000);
		cm::Jack src[3];
		for (auto &s : src) s.isOutput = true;
		bool same = true;
		long plugs = 0;
		std::vector<int> cables[4];
		for (int n = 0; n < 1000000 && same; ++n) {
			if (n % 97 == 0) { // re-patch: 0 to 3 cables a jack, sources of 1 to 16 voices
				for (auto &s : src) s.channels = 1 + int(rnd() * 16) % 16;
				for (auto &cab : cables) { cab.clear(); const int k = int(rnd() * 4) % 4; for (int i = 0; i < k; ++i) cab.push_back(i); }
				++plugs;
			}
			for (auto &s : src)
				for (int c = 0; c < s.channels; ++c) s.setVoltage(c, rnd() * 10 - 5);
			const double gain = rnd();
			cm::Bus bus;
			bus.cv = rnd();
			for (cm::Module *m : {static_cast<cm::Module *>(&own), pm.get()}) {
				for (size_t j = 0; j < 4; ++j) {
					m->jacks[j].plugged = !cables[j].empty();
					m->jacks[j].net.clear();
					if (!m->jacks[j].isOutput)
						for (int i : cables[j]) m->jacks[j].net.push_back(&src[i]);
				}
				m->controls[0].value = gain;
				m->tick(bus);
			}
			for (int j : {2, 3}) {
				same = same && own.jacks[size_t(j)].channels == pm->jacks[size_t(j)].channels;
				for (int c = 0; same && c < own.jacks[size_t(j)].channels; ++c) same = own.jacks[size_t(j)].voltage(c) == pm->jacks[size_t(j)].voltage(c);
			}
		}
		check("a million samples, re-patched all the time, up to 16 voices: identical", same, std::to_string(plugs) + " re-patchings");
	}
	{
		std::vector<std::thread> t;
		std::atomic<int> done{0};
		for (int k = 0; k < 4; ++k)
			t.emplace_back([&] {
				for (int i = 0; i < 500; ++i) {
					auto m = cm::makeFromPack("sys55.921");
					m->prepare(96000);
					for (int n = 0; n < 200; ++n) m->tick(cm::Bus{});
				}
				++done;
			});
		for (auto &x : t) x.join();
		check("four threads making and running modules at once", done == 4);
	}
	std::printf("%s\n", failed ? "FAILED" : "PASSED");
	return failed ? 1 : 0;
}
