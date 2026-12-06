// CPU of VCV Fundamental modules built against the shim, beside SYS-M100's: % of one core at 48 kHz.
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <functional>
#include <memory>
#include <vector>

#include <rack.hpp>

#include "cm/m110.h"
#include "cm/m140.h"
#include "cm/rack.h"

rack::engine::Module *make_VCO();
rack::engine::Module *make_VCF();
rack::engine::Module *make_ADSR();
rack::engine::Module *make_VCA_1();

// Port and parameter numbers, from the modules' enums.
namespace vco { enum { SYNC = 1, FREQ = 2 }; enum { PITCH = 0 }; enum { SAW = 2 }; }
namespace vcf { enum { FREQ = 0, RES = 2, FREQ_CV = 3 }; enum { CV = 0, IN = 3 }; enum { LPF = 0 }; }
namespace adsr { enum { GATE = 4 }; enum { ENV = 0 }; }
namespace vca { enum { CV = 0, IN = 1 }; enum { OUT = 0 }; }

// A Rack module as a SYS-M100 rack module: its inputs as jacks, then its outputs. Mono.
class Hosted : public cm::Module {
public:
	explicit Hosted(rack::engine::Module *m) : m_m(m), m_in(int(m->inputs.size()))
	{
		static const char *n[] = {"0", "1", "2", "3", "4", "5", "6", "7", "8", "9"};
		for (int i = 0; i < m_in; ++i)
			addIn(n[i]);
		for (size_t i = 0; i < m->outputs.size(); ++i)
			addOut(n[i]);
	}
	const char *type() const override { return "rack"; }
	void prepare(double fs) override
	{
		m_args.sampleRate = float(fs);
		m_args.sampleTime = float(1 / fs);
		m_args.frame = 0;
		rack::engine::Module::SampleRateChangeEvent e;
		e.sampleRate = m_args.sampleRate;
		e.sampleTime = m_args.sampleTime;
		m_m->onSampleRateChange(e);
	}
	void tick(const cm::Bus &) override
	{
		for (int i = 0; i < m_in; ++i) {
			auto &p = m_m->inputs[i];
			p.channels = jacks[i].plugged;
			p.voltages[0] = float(jacks[i].read());
		}
		for (size_t i = 0; i < m_m->outputs.size(); ++i)
			m_m->outputs[i].channels = jacks[m_in + i].plugged;
		m_m->process(m_args);
		m_args.frame++;
		for (size_t i = 0; i < m_m->outputs.size(); ++i)
			jacks[m_in + i].out = m_m->outputs[i].voltages[0];
	}
	cm::JackRef in(int slot, int i) const { return {slot, i}; }
	cm::JackRef out(int slot, int i) const { return {slot, m_in + i}; }

private:
	std::unique_ptr<rack::engine::Module> m_m;
	int m_in;
	rack::engine::Module::ProcessArgs m_args;
};

static void measure(const char *name, const std::function<double(int block)> &render) // returns the block's sum of squares
{
	double total = 0, worst = 0, power = 0;
	const int blocks = 48000 * 4 / 128;
	for (int b = 0; b < blocks; ++b) {
		const auto t0 = std::chrono::steady_clock::now();
		power += render(b);
		const double s = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
		total += s;
		worst = std::max(worst, s);
	}
	const double block = 128.0 / 48000;
	std::printf("%-44s mean %6.2f %%   worst block %6.1f %%   rms %5.2f\n", name, 100 * total / (blocks * block), 100 * worst / block,
	            std::sqrt(power / (blocks * 128.0)));
}

static void notes(cm::MidiCv *midi, int b)
{
	if (b % 94 == 0)
		midi->noteOn(40 + (b / 94) % 24, 100);
	if (b % 94 == 70)
		midi->noteOff(40 + (b / 94) % 24);
}

static void patch(const char *name, int voices, bool vcv)
{
	cm::Rack r;
	r.prepare(48000);
	auto *midi = new cm::MidiCv();
	const int k = r.add(std::unique_ptr<cm::Module>(midi));
	const int o = r.add(std::make_unique<cm::OutputModule>());
	for (int i = 0; i < voices; ++i) {
		if (!vcv) {
			const int v = r.add(std::make_unique<cm::Module110>());
			const int e = r.add(std::make_unique<cm::Module140>());
			r.module(v).set("RES", 0.3);
			r.module(v).set("CUTOFF", 0.5);
			r.module(v).set("VCA MOD 1", 0.9);
			r.module(v).set("VCF MOD 2", 0.5);
			r.connect(r.ref(v, "VCA OUT HIGH"), r.ref(o, "MONO"));
			r.connect(r.ref(e, "ENV-1 OUT 1"), r.ref(v, "VCF MOD IN 2"));
			continue;
		}
		rack::engine::Module *mo = make_VCO(), *mf = make_VCF(), *me = make_ADSR(), *ma = make_VCA_1();
		mf->params[vcf::RES].setValue(0.3f);
		mf->params[vcf::FREQ].setValue(0.4f);
		mf->params[vcf::FREQ_CV].setValue(0.5f);
		auto *a = new Hosted(mo), *f = new Hosted(mf), *e = new Hosted(me), *g = new Hosted(ma);
		const int sa = r.add(std::unique_ptr<cm::Module>(a)), sf = r.add(std::unique_ptr<cm::Module>(f));
		const int se = r.add(std::unique_ptr<cm::Module>(e)), sg = r.add(std::unique_ptr<cm::Module>(g));
		r.connect(r.ref(k, "CV"), a->in(sa, vco::PITCH));
		r.connect(r.ref(k, "GATE"), e->in(se, adsr::GATE));
		r.connect(a->out(sa, vco::SAW), f->in(sf, vcf::IN));
		r.connect(e->out(se, adsr::ENV), f->in(sf, vcf::CV));
		r.connect(f->out(sf, vcf::LPF), g->in(sg, vca::IN));
		r.connect(e->out(se, adsr::ENV), g->in(sg, vca::CV));
		r.connect(g->out(sg, vca::OUT), r.ref(o, "MONO"));
	}
	float l[128], rr[128];
	measure(name, [&](int b) {
		notes(midi, b);
		r.process(l, rr, 128);
		double p = 0;
		for (float x : l)
			p += double(x) * x;
		return p;
	});
}

// One module alone at 48 kHz, as Rack itself runs it: `channels` of polyphony, every output patched.
static void alone(const char *name, rack::engine::Module *(*make)(), int in, bool gate, int channels)
{
	std::unique_ptr<rack::engine::Module> m(make());
	rack::engine::Module::SampleRateChangeEvent ev;
	ev.sampleRate = 48000;
	ev.sampleTime = 1.f / 48000;
	m->onSampleRateChange(ev);
	for (auto &p : m->outputs)
		p.channels = channels;
	rack::engine::Module::ProcessArgs args{48000.f, 1.f / 48000, 0};
	measure(name, [&](int) {
		double power = 0;
		for (int i = 0; i < 128; ++i, ++args.frame) {
			auto &p = m->inputs[in];
			p.channels = channels;
			for (int c = 0; c < channels; ++c)
				p.voltages[c] = gate ? (args.frame % 24000 < 12000 ? 10.f : 0.f)
				                     : 5.f * float((args.frame * (c + 1) * 220 % 48000) / 24000.0 - 1);
			m->process(args);
			const double x = m->outputs[0].voltages[0];
			power += x * x;
		}
		return power;
	});
}

int main()
{
	std::puts("single Fundamental modules, 48 kHz, no oversampling:");
	for (int ch : {1, 4, 16}) {
		char n[64];
		const auto label = [&](const char *t) { std::snprintf(n, sizeof n, "  %s, %d voice%s", t, ch, ch > 1 ? "s" : ""); return n; };
		alone(label("VCO"), make_VCO, vco::PITCH, false, ch);
		alone(label("VCF"), make_VCF, vcf::IN, false, ch);
		alone(label("ADSR"), make_ADSR, adsr::GATE, true, ch);
		alone(label("VCA-1"), make_VCA_1, vca::IN, false, ch);
	}
	std::puts("voices in SYS-M100's rack (96 kHz inside), MIDI-CV to OUTPUT:");
	patch("  1 x SYS-M100 (110 + 140)", 1, false);
	patch("  1 x Fundamental (VCO VCF ADSR VCA)", 1, true);
	patch("  4 x SYS-M100", 4, false);
	patch("  4 x Fundamental", 4, true);
	return 0;
}
