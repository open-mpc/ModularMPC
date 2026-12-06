// The module manager (core/src/module_manager.h) on a copy of a plugin folder: counts, the allowance, the queue, apply writing the skin
// the composer would, and a failed apply changing nothing.
//   ./manager_test <store dir>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>

#include "module_manager.h"

static int fails = 0;
static void check(const char *what, bool ok)
{
	std::printf("%s %s\n", ok ? "PASS" : "FAIL", what);
	fails += !ok;
}

int main(int argc, char **argv)
{
	if (argc < 2) return 2;
	char tpl[] = "/tmp/mmtestXXXXXX";
	const std::string dir = mkdtemp(tpl);
	const std::string cmd = "mkdir -p '" + dir + "/Plugin Skins' && ln -s '" + argv[1] + "' '" + dir + "/Store'";
	if (std::system(cmd.c_str())) return 2;

	mm::Manager m(dir, 40);
	{
		mm::Manager none(dir + "/nowhere");
		const bool ok = none.load();
		check("no store: load fails with a reason", !ok && !none.error().empty() && !none.loaded());
	}
	check("loads the store", m.load());
	check("without rackset.txt every module is installed", m.installedCount() == int(m.modules().size()) && m.installedCount() == 43);
	check("the allowance is 40 here and 3 over", m.free() == -3);

	for (const mm::Module &x : m.modules())
		if (x.family != "SYS-M100" && x.installed) m.queueRemove(x.id);
	int sys = 0;
	for (const mm::Module &x : m.modules()) sys += x.family == "SYS-M100";
	check("removals queue", m.pending() == 43 - sys && m.afterCount() == sys);
	check("apply writes the set", m.apply());
	check("the installed count follows", m.installedCount() == sys && m.pending() == 0 && m.needsReadd());

	// the skin it wrote is the composer's for the same ids
	std::vector<std::string> ids;
	for (const mm::Module &x : m.modules()) if (x.installed) ids.push_back(x.id);
	const skin::Store st = skin::loadStore(std::string(argv[1]));
	const std::string want = skin::compose(st.s, skin::places(st.s, ids));
	check("TUI.json is the composed one", skin::readFile(dir + "/Plugin Skins/TUI.json") == want);
	std::string set = skin::readFile(dir + "/rackset.txt");
	check("rackset.txt lists the ids in order", set.rfind("sysm100.110\n", 0) == 0 && std::count(set.begin(), set.end(), '\n') == sys);

	// a new manager sees what was applied
	mm::Manager again(dir, 40);
	again.load();
	check("a fresh load reads rackset.txt", again.installedCount() == sys);

	// the allowance: fill to the limit, then one more is refused and nothing is queued
	int added = 0;
	for (const mm::Module &x : m.modules())
		if (!x.installed && m.free() > 0) added += m.queueInstall(x.id);
	check("installs queue up to the allowance", m.free() == 0 && m.afterCount() == 40);
	std::string refused;
	for (const mm::Module &x : m.modules())
		if (!x.installed && !x.queued) { refused = x.id; break; }
	const int before = m.pending();
	check("one more is refused", !refused.empty() && !m.queueInstall(refused) && m.pending() == before);
	{ // a queued install can be cancelled by queueing its removal
		std::string q;
		for (const mm::Module &x : m.modules()) if (x.queued && !x.installed) { q = x.id; break; }
		const int n = m.pending();
		check("a queued install can be cancelled", !q.empty() && m.queueRemove(q) && m.pending() == n - 1);
	}
	m.clearQueue();
	check("the queue clears", m.pending() == 0 && m.afterCount() == sys);
	check("unknown ids are refused", !m.queueInstall("nope.nothing") && !m.queueRemove("nope.nothing"));

	// installing keeps places: the old ones first, then the new
	m.clearQueue();
	check("install one back", m.queueInstall("basics.vco") && m.apply());
	std::string set2 = skin::readFile(dir + "/rackset.txt");
	check("the new module goes last; the others keep their order", set2.rfind(set, 0) == 0 && set2 == set + "basics.vco\n");

	// a failed apply (the skin folder is gone) changes nothing
	(void)!std::system(("rm -rf '" + dir + "/Plugin Skins'").c_str());
	const std::string keep = skin::readFile(dir + "/rackset.txt");
	check("queue a change", m.queueInstall("basics.vcf"));
	check("apply fails without the skin folder", !m.apply() && !m.error().empty());
	check("and the set, the queue and rackset.txt are as they were", m.installedCount() == sys + 1 && m.pending() == 1 && skin::readFile(dir + "/rackset.txt") == keep);

	(void)!std::system(("rm -rf '" + dir + "'").c_str());
	std::printf("%s\n", fails ? "FAILED" : "PASSED");
	return fails ? 1 : 0;
}
