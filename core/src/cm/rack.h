// The case: modules in slots, cables between any two jacks, and the keyboard bus. Runs at twice the host rate and halves it
// at the output.
//
// Cables join jacks into nets (so stacked plugs and input-to-input cables work as mults). Modules are run in patch order:
// a module after those that feed it; where the patch loops back, the loop closes with one (oversampled) sample of delay.
// connect() / clear() / add() are for the setup side, not for the audio thread while it runs.
#pragma once

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <functional>
#include <memory>
#include <numeric>
#include <vector>

#include "midicv.h"
#include "midipoly.h"
#include "module.h"
#include "output.h"

namespace cm {

struct JackRef {
	int slot, jack;
	bool operator==(const JackRef &o) const { return slot == o.slot && jack == o.jack; }
};
struct Cable {
	JackRef a, b;
};

// 2:1 decimator: a windowed-sinc half-band FIR (47 taps).
class Decimator {
public:
	static constexpr int kTaps = 47;
	Decimator()
	{
		const int m = kTaps / 2;
		double sum = 0;
		for (int i = 0; i < kTaps; ++i) {
			const int n = i - m;
			const double sinc = n == 0 ? 0.5 : std::sin(M_PI * n / 2.0) / (M_PI * n);
			const double u = 2 * M_PI * i / (kTaps - 1);
			m_h[i] = sinc * (0.35875 - 0.48829 * std::cos(u) + 0.14128 * std::cos(2 * u) - 0.01168 * std::cos(3 * u));
			sum += m_h[i];
		}
		for (double &h : m_h)
			h /= sum;
	}
	double operator()(double a, double b)
	{
		push(a);
		push(b);
		const int m = kTaps / 2;
		double y = m_h[m] * at(m);
		for (int i = (m & 1) ^ 1; i < m; i += 2) // a half-band's even offsets from the centre are zero
			y += m_h[i] * (at(i) + at(kTaps - 1 - i));
		return y;
	}

private:
	void push(double x) { m_z[m_p = (m_p + 1) & 63] = x; }
	double at(int i) const { return m_z[(m_p - i) & 63]; }
	double m_h[kTaps], m_z[64] = {};
	int m_p = 0;
};

// Infinity or not a number (by its bits: no compiler setting can drop this test).
inline bool badValue(double v)
{
	uint64_t b;
	std::memcpy(&b, &v, sizeof b);
	return (b & 0x7ff0000000000000ull) == 0x7ff0000000000000ull;
}

class Rack {
public:
	static constexpr int kMaxSlots = 64;
	void prepare(double sampleRate)
	{
		m_base = sampleRate;
		m_factor = wanted();
		restart();
	}
	double rate() const { return m_fs; }

	// The host's time at the start of a block (the audio thread, before process()); the rack then counts the position on, a sample at a time.
	struct Time {
		double ppq = 0, bpm = 0, barBeats = 4;
		bool playing = false, synced = false;
	};
	void setTime(const Time &t) { m_time = t; }

	int add(std::unique_ptr<Module> m) // returns the slot
	{
		m->prepare(m_fs);
		m_modules.push_back(std::move(m));
		patch();
		return int(m_modules.size()) - 1;
	}

	// A rack of fixed slots (the plugin's cases): empty slots are null.
	void resize(int slots)
	{
		m_modules.resize(size_t(slots));
		patch();
	}
	// Put a module (already prepared at rate(), or null) into a slot; returns the old one so the caller can free it off the
	// audio thread. The old module's cables are dropped: they were patched to its jacks, not the new one's (setCables gives the new).
	std::unique_ptr<Module> setModule(int slot, std::unique_ptr<Module> m)
	{
		std::unique_ptr<Module> old = std::move(m_modules[size_t(slot)]);
		m_cables.erase(std::remove_if(m_cables.begin(), m_cables.end(), [&](const Cable &c) { return c.a.slot == slot || c.b.slot == slot; }), m_cables.end());
		m_modules[size_t(slot)] = std::move(m);
		if (slot < kMaxSlots)
			m_bypass &= ~(1ull << slot);
		patch();
		return old;
	}
	void setCables(const std::vector<Cable> &cables)
	{
		m_cables.clear();
		for (const Cable &c : cables)
			if (valid(c.a) && valid(c.b) && !(c.a == c.b))
				m_cables.push_back(c);
		patch();
	}
	Module &module(int slot) { return *m_modules[size_t(slot)]; }
	Module *get(int slot) { return slot >= 0 && slot < slots() ? m_modules[size_t(slot)].get() : nullptr; }
	int slots() const { return int(m_modules.size()); }

	JackRef ref(int slot, const std::string &jack) const { return {slot, m_modules[size_t(slot)]->jack(jack)}; }
	bool connect(JackRef a, JackRef b)
	{
		if (!valid(a) || !valid(b) || a == b)
			return false;
		m_cables.push_back({a, b});
		patch();
		return true;
	}
	void disconnect(size_t cable)
	{
		if (cable < m_cables.size()) {
			m_cables.erase(m_cables.begin() + long(cable));
			patch();
		}
	}
	void clear()
	{
		m_cables.clear();
		patch();
	}
	const std::vector<Cable> &cables() const { return m_cables; }
	const std::vector<int> &order() const { return m_order; }
	const std::vector<MidiSink *> &midiSinks() const { return m_sinks; } // in slot order

	// A bypassed module is not run (Module::bypassRoutes).
	void setBypass(int slot, bool on)
	{
		if (slot < 0 || slot >= std::min(slots(), kMaxSlots))
			return;
		m_bypass = on ? m_bypass | 1ull << slot : m_bypass & ~(1ull << slot);
		patch();
	}
	bool bypassed(int slot) const { return slot >= 0 && slot < kMaxSlots && (m_bypass >> slot & 1); }

	// The slots whose module has sent infinity or not-a-number since the last call (the rack has already sent 0 on instead).
	// This and the meter may be used from another thread while process() runs.
	uint64_t takeFaults() { return m_faults.exchange(0, std::memory_order_relaxed); }

	// The cost of each module, measured on one sample in kMeterEvery while on.
	void meter(bool on)
	{
		if (on && !m_meter.load(std::memory_order_relaxed))
			resetMeter();
		m_meter.store(on, std::memory_order_relaxed);
	}
	// nanoseconds a tick of this slot's module has taken since the meter was last reset (0: nothing measured)
	double tickNs(int slot) const
	{
		const uint64_t n = m_metered.load(std::memory_order_relaxed);
		return slot >= 0 && slot < kMaxSlots && n && !m_meterReset.load() ? m_ns[slot].load(std::memory_order_relaxed) / double(n) : 0;
	}
	void resetMeter() { m_meterReset.store(true); } // (done by process, which owns the sums)

	// n host samples.
	void process(float *l, float *r, int n)
	{
		const bool metering = m_meter.load(std::memory_order_relaxed);
		if (metering && m_meterReset.load()) {
			for (auto &x : m_ns)
				x.store(0, std::memory_order_relaxed);
			m_metered.store(0, std::memory_order_relaxed);
			m_meterReset.store(false);
		}
		for (int i = 0; i < n; ++i) {
			double a[2], b[2];
			for (int k = 0; k < m_factor; ++k) {
				if (metering && ++m_meterAt >= kMeterEvery) {
					m_meterAt = 0;
					run<true>(a[k], b[k]);
					m_metered.fetch_add(1, std::memory_order_relaxed);
				} else {
					run<false>(a[k], b[k]);
				}
			}
			l[i] = float(m_factor == 2 ? m_decL(a[0], a[1]) : a[0]);
			r[i] = float(m_factor == 2 ? m_decR(b[0], b[1]) : b[0]);
		}
	}

private:
	static constexpr int kMeterEvery = 61; // (a prime: not in step with anything periodic)
	struct Step {
		Module *m;
		int slot;
		bool bypassed;
		std::vector<Jack *> outs; // the patched outputs: what leaves this module is checked
	};

	// one sample of every module, in patch order
	template <bool Metered> void run(double &left, double &right)
	{
		Bus bus = timed(onBus(m_keys ? m_keys->bus() : Bus()));
		if (m_time.playing && m_time.synced && m_time.bpm > 0) m_time.ppq += m_time.bpm / 60.0 / m_fs;   // (the host's position is read again every block)
		for (const Step &st : m_steps) {
			if (st.bypassed) {
				pass(*st.m);
			} else if (Metered && st.slot < kMaxSlots) {
				const auto t0 = std::chrono::steady_clock::now();
				st.m->tick(bus);
				// (a tick that took over 20 us was not the module's: the scheduler took the core from it; one such sample in a window would read as hundreds of per cent)
				const double ns = std::min(20000.0, double(std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::steady_clock::now() - t0).count()));
				m_ns[st.slot].store(m_ns[st.slot].load(std::memory_order_relaxed) + ns, std::memory_order_relaxed);
			} else {
				st.m->tick(bus);
			}
			// Infinity or not-a-number on an output: x * 0 is 0 for every number and NaN for those two, so one running sum tells, with one
			// test for the module. (A test of each jack's bits cost about a quarter of a small module's time.)
			double bad = 0;
			for (const Jack *j : st.outs) {
				bad += j->out * 0.0;
				for (int c = 1; c < j->channels; ++c)
					bad += j->more[c - 1] * 0.0;
			}
			if (bad != bad)
				repair(st);
			if (st.m == m_keys)
				bus = timed(onBus(m_keys->bus()), bus);
		}
		left = right = 0;
		for (const auto &o : m_outputs) {
			double x = o.first->left, y = o.first->right;
			if (x * 0.0 + y * 0.0 != 0.0) {
				x = y = 0;
				fault(o.second);
			}
			left += x;
			right += y;
		}
	}
	void fault(int slot) { m_faults.fetch_or(1ull << std::min(slot, kMaxSlots - 1), std::memory_order_relaxed); }
	void repair(const Step &st) // a bad value was seen on this module's outputs: 0 goes on instead, and the slot is noted
	{
		for (Jack *j : st.outs) {
			if (badValue(j->out)) j->out = 0;
			for (int c = 1; c < j->channels && c < Jack::kVoices; ++c)
				if (badValue(j->more[c - 1])) j->more[c - 1] = 0;
		}
		fault(st.slot);
	}
	static void pass(Module &m)
	{
		for (Jack &j : m.jacks)
			if (j.isOutput) {
				j.channels = 1;
				j.out = 0;
			}
		for (const auto &r : m.bypassRoutes) {
			const Jack &in = m.jacks[size_t(r.first)];
			Jack &out = m.jacks[size_t(r.second)];
			if (!in.plugged)
				continue;
			const int n = std::min(std::max(in.netChannels(), 1), int(Jack::kVoices));
			out.channels = n;
			for (int c = 0; c < n; ++c)
				out.setVoltage(c, in.readVoice(c));
		}
		if (AudioSink *s = m.audioSink())
			s->left = s->right = 0;
	}

	Bus onBus(const Bus &b) const { return m_strip ? m_strip->feed(b) : b; }
	Bus timed(Bus b) const { return timed(b, b, true); }
	Bus timed(Bus b, const Bus &was, bool now = false) const   // the host's time on a bus (the keyboard's values may change mid-sample: its time does not)
	{
		if (now) { b.ppq = m_time.ppq; b.bpm = m_time.bpm; b.barBeats = m_time.barBeats; b.playing = m_time.playing; b.synced = m_time.synced; }
		else { b.ppq = was.ppq; b.bpm = was.bpm; b.barBeats = was.barBeats; b.playing = was.playing; b.synced = was.synced; }
		return b;
	}
	Time m_time;
	bool valid(JackRef j) const
	{
		return j.slot >= 0 && j.slot < slots() && m_modules[size_t(j.slot)] && j.jack >= 0 &&
		       j.jack < int(m_modules[size_t(j.slot)]->jacks.size());
	}
	Jack &jackAt(JackRef j) { return m_modules[size_t(j.slot)]->jacks[size_t(j.jack)]; }

	// 2x if any module is a circuit model (or none has a say), 1x if all that care anti-alias themselves.
	int wanted() const
	{
		int f = 0;
		for (auto &m : m_modules)
			if (m)
				f = std::max(f, m->oversample());
		return f == 1 ? 1 : 2;
	}
	void restart() // every module at the rack's rate
	{
		m_fs = m_base * m_factor;
		for (auto &m : m_modules)
			if (m)
				m->prepare(m_fs);
		m_decL = Decimator();
		m_decR = Decimator();
	}

	// Rebuild the nets and the run order.
	void patch()
	{
		if (wanted() != m_factor) {
			m_factor = wanted();
			restart();
		}
		std::vector<int> base;
		int total = 0;
		for (auto &m : m_modules) {
			base.push_back(total);
			if (!m)
				continue;
			total += int(m->jacks.size());
			for (Jack &j : m->jacks) {
				j.plugged = false;
				j.net.clear();
			}
		}
		std::vector<int> up(static_cast<size_t>(total));
		std::iota(up.begin(), up.end(), 0);
		std::function<int(int)> find = [&](int x) { return up[size_t(x)] == x ? x : up[size_t(x)] = find(up[size_t(x)]); };
		for (int s = 0; s < slots(); ++s)
			if (m_modules[size_t(s)])
				for (const std::vector<int> &g : m_modules[size_t(s)]->links)
					for (size_t k = 1; k < g.size(); ++k)
						up[size_t(find(base[size_t(s)] + g[k]))] = find(base[size_t(s)] + g[0]);
		for (const Cable &c : m_cables) {
			if (!valid(c.a) || !valid(c.b))
				continue;
			jackAt(c.a).plugged = jackAt(c.b).plugged = true;
			up[size_t(find(base[size_t(c.a.slot)] + c.a.jack))] = find(base[size_t(c.b.slot)] + c.b.jack);
		}
		// every output by its net's root
		std::vector<std::pair<int, std::pair<int, const Jack *>>> outs; // root, (slot, jack)
		for (int t = 0; t < slots(); ++t)
			if (m_modules[size_t(t)])
				for (size_t k = 0; k < m_modules[size_t(t)]->jacks.size(); ++k) {
					const Jack &o = m_modules[size_t(t)]->jacks[k];
					if (o.isOutput && o.plugged)
						outs.push_back({find(base[size_t(t)] + int(k)), {t, &o}});
				}
		std::vector<std::vector<bool>> feeds(m_modules.size(), std::vector<bool>(m_modules.size(), false));
		for (int s = 0; s < slots(); ++s) {
			if (!m_modules[size_t(s)])
				continue;
			for (size_t j = 0; j < m_modules[size_t(s)]->jacks.size(); ++j) {
				Jack &in = m_modules[size_t(s)]->jacks[j];
				if (in.isOutput || !in.plugged)
					continue;
				const int root = find(base[size_t(s)] + int(j));
				for (const auto &o : outs)
					if (o.first == root) {
						in.net.push_back(o.second.second);
						feeds[size_t(o.second.first)][size_t(s)] = true;
					}
			}
		}
		// order: the keyboard first, then depth first along the feeds
		m_order.clear();
		std::vector<int> state(m_modules.size(), 0);
		std::function<void(int)> visit = [&](int s) {
			if (state[size_t(s)] || !m_modules[size_t(s)])
				return;
			state[size_t(s)] = 1;
			for (int t = 0; t < slots(); ++t)
				if (t != s && feeds[size_t(t)][size_t(s)])
					visit(t);
			m_order.push_back(s);
		};
		m_keys = nullptr;
		m_strip = nullptr;
		for (int s = 0; s < slots(); ++s) {
			if (!m_modules[size_t(s)])
				continue;
			if (MidiCv *k = m_modules[size_t(s)]->midiCv()) {
				if (!m_keys && !bypassed(s))
					m_keys = k; // the first keyboard feeds the case's bus
				visit(s);
			}
			if (StripModule *b = m_modules[size_t(s)]->strip())
				m_strip = b;
		}
		bool expanded = false;
		for (int s = 0; s < slots(); ++s)
			if (m_modules[size_t(s)])
				if (MidiExp *x = m_modules[size_t(s)]->midiExp()) {
					x->keys = m_keys;
					expanded = true;
					visit(s);
				}
		if (m_keys && !expanded)
			m_keys->poly = false;
		for (int s = 0; s < slots(); ++s)
			visit(s);
		m_outputs.clear();
		m_sinks.clear();
		for (int s = 0; s < slots(); ++s) {
			Module *m = m_modules[size_t(s)].get();
			if (!m)
				continue;
			if (AudioSink *o = m->audioSink())
				m_outputs.push_back({o, s});
			if (MidiSink *k = m->midiSink())
				m_sinks.push_back(k);
		}
		m_steps.clear();
		for (const int s : m_order) {
			Step st{m_modules[size_t(s)].get(), s, bypassed(s), {}};
			for (Jack &j : st.m->jacks)
				if (j.isOutput && j.plugged)
					st.outs.push_back(&j);
			m_steps.push_back(std::move(st));
		}
	}

	double m_base = 48000, m_fs = 96000;
	int m_factor = 2;
	std::vector<std::unique_ptr<Module>> m_modules;
	std::vector<Cable> m_cables;
	std::vector<int> m_order;
	std::vector<std::pair<AudioSink *, int>> m_outputs; // and the slot
	std::vector<Step> m_steps;
	uint64_t m_bypass = 0;
	std::atomic<uint64_t> m_faults{0}, m_metered{0};
	std::atomic<bool> m_meter{false}, m_meterReset{false};
	int m_meterAt = 0;
	std::atomic<double> m_ns[kMaxSlots] = {};
	std::vector<MidiSink *> m_sinks;
	MidiCv *m_keys = nullptr;
	StripModule *m_strip = nullptr;
	Decimator m_decL, m_decR;
};

} // namespace cm
