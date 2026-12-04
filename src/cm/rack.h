// The case: modules in slots, cables between any two jacks, and the keyboard bus. Runs at twice the host rate and halves it
// at the output.
//
// Cables join jacks into nets (so stacked plugs and input-to-input cables work as mults). Modules are run in patch order:
// a module after those that feed it; where the patch loops back, the loop closes with one (oversampled) sample of delay.
// connect() / clear() / add() are for the setup side, not for the audio thread while it runs.
#pragma once

#include <cmath>
#include <functional>
#include <memory>
#include <numeric>
#include <vector>

#include "midicv.h"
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

class Rack {
public:
	void prepare(double sampleRate)
	{
		m_fs = sampleRate * 2;
		for (auto &m : m_modules)
			if (m)
				m->prepare(m_fs);
		m_decL = Decimator();
		m_decR = Decimator();
	}

	int add(std::unique_ptr<Module> m) // returns the slot
	{
		m->prepare(m_fs);
		m_modules.push_back(std::move(m));
		patch();
		return int(m_modules.size()) - 1;
	}
	Module &module(int slot) { return *m_modules[size_t(slot)]; }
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

	// n host samples.
	void process(float *l, float *r, int n)
	{
		for (int i = 0; i < n; ++i) {
			double a[2], b[2];
			for (int k = 0; k < 2; ++k) {
				Bus bus = m_keys ? m_keys->bus() : Bus();
				a[k] = b[k] = 0;
				for (int s : m_order) {
					Module &m = *m_modules[size_t(s)];
					m.tick(bus);
					if (&m == m_keys)
						bus = m_keys->bus();
				}
				for (AudioSink *o : m_outputs) {
					a[k] += o->left;
					b[k] += o->right;
				}
			}
			l[i] = float(m_decL(a[0], a[1]));
			r[i] = float(m_decR(b[0], b[1]));
		}
	}

private:
	bool valid(JackRef j) const
	{
		return j.slot >= 0 && j.slot < slots() && j.jack >= 0 && j.jack < int(m_modules[size_t(j.slot)]->jacks.size());
	}
	Jack &jackAt(JackRef j) { return m_modules[size_t(j.slot)]->jacks[size_t(j.jack)]; }

	// Rebuild the nets and the run order.
	void patch()
	{
		std::vector<int> base;
		int total = 0;
		for (auto &m : m_modules) {
			base.push_back(total);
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
			for (const std::vector<int> &g : m_modules[size_t(s)]->links)
				for (size_t k = 1; k < g.size(); ++k)
					up[size_t(find(base[size_t(s)] + g[k]))] = find(base[size_t(s)] + g[0]);
		for (const Cable &c : m_cables) {
			jackAt(c.a).plugged = jackAt(c.b).plugged = true;
			up[size_t(find(base[size_t(c.a.slot)] + c.a.jack))] = find(base[size_t(c.b.slot)] + c.b.jack);
		}
		std::vector<std::vector<bool>> feeds(m_modules.size(), std::vector<bool>(m_modules.size(), false));
		for (int s = 0; s < slots(); ++s)
			for (size_t j = 0; j < m_modules[size_t(s)]->jacks.size(); ++j) {
				Jack &in = m_modules[size_t(s)]->jacks[j];
				if (in.isOutput || !in.plugged)
					continue;
				for (int t = 0; t < slots(); ++t)
					for (size_t k = 0; k < m_modules[size_t(t)]->jacks.size(); ++k) {
						const Jack &o = m_modules[size_t(t)]->jacks[k];
						if (o.isOutput && o.plugged && find(base[size_t(t)] + int(k)) == find(base[size_t(s)] + int(j))) {
							in.net.push_back(&o);
							feeds[size_t(t)][size_t(s)] = true;
						}
					}
			}
		// order: the keyboard first, then depth first along the feeds
		m_order.clear();
		std::vector<int> state(m_modules.size(), 0);
		std::function<void(int)> visit = [&](int s) {
			if (state[size_t(s)])
				return;
			state[size_t(s)] = 1;
			for (int t = 0; t < slots(); ++t)
				if (t != s && feeds[size_t(t)][size_t(s)])
					visit(t);
			m_order.push_back(s);
		};
		m_keys = nullptr;
		for (int s = 0; s < slots(); ++s)
			if (auto *k = dynamic_cast<MidiCv *>(m_modules[size_t(s)].get())) {
				if (!m_keys)
					m_keys = k; // the first keyboard feeds the case's bus
				visit(s);
			}
		for (int s = 0; s < slots(); ++s)
			visit(s);
		m_outputs.clear();
		for (auto &m : m_modules)
			if (auto *o = dynamic_cast<AudioSink *>(m.get()))
				m_outputs.push_back(o);
	}

	double m_fs = 96000;
	std::vector<std::unique_ptr<Module>> m_modules;
	std::vector<Cable> m_cables;
	std::vector<int> m_order;
	std::vector<AudioSink *> m_outputs;
	MidiCv *m_keys = nullptr;
	Decimator m_decL, m_decR;
};

} // namespace cm
