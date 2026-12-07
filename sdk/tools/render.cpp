// Render one module to a WAV file, so you can hear it without an MPC.
//   render <module id> <out.wav> [--seconds 4] [--out-jack NAME] [--set CONTROL=VALUE]... [--in JACK=SOURCE]...
// SOURCE (what is patched to an input; an input left out is unplugged and reads its normal):
//   saw:HZ  sine:HZ  square:HZ   an audio wave of 5 V peak          noise                white noise, 5 V peak
//   gate:SECONDS                 a gate, high for the first half of each period      const:VOLTS    a steady voltage
//   note:MIDI                    a pitch voltage, 1 V per octave, 0 V at C4 (note 60)
// CONTROL=VALUE sets a knob or fader 0..1 (a switch: its position). The output is mono, 48 kHz, 16 bit, with 10 V as full scale (what the rack's OUTPUT does).
// Build: sdk/tools/render_module.py does it (g++ against a pack's registry, as modcheck does).
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <memory>
#include <string>
#include <vector>

#include "cm/module.h"
#include "cm/registry.h"
#include PACK_ENTRIES

namespace {
struct Src {
	cm::Jack jack;
	std::string kind;
	double arg = 0, phase = 0;
	unsigned s = 12345;
	void tick(double fs, long n)
	{
		const double TAU = 6.283185307179586;
		if (kind == "const") jack.out = arg;
		else if (kind == "note") jack.out = (arg - 60.0) / 12.0;
		else if (kind == "gate") jack.out = std::fmod(double(n) / fs, arg) < arg / 2 ? cm::kGate : cm::kGateLow;
		else if (kind == "noise") {
			s = s * 1664525u + 1013904223u;
			jack.out = 5 * ((double(s >> 8) / double(1 << 24)) * 2 - 1);
		} else {
			phase += arg / fs;
			phase -= std::floor(phase);
			jack.out = kind == "sine" ? 5 * std::sin(TAU * phase) : kind == "saw" ? 5 * (2 * phase - 1) : (phase < 0.5 ? 5 : -5);
		}
		jack.channels = 1;
	}
};

void le32(FILE *f, uint32_t v) { for (int i = 0; i < 4; ++i) std::fputc(int((v >> (8 * i)) & 255), f); }
void le16(FILE *f, uint16_t v) { std::fputc(int(v & 255), f); std::fputc(int(v >> 8), f); }
} // namespace

int main(int argc, char **argv)
{
	if (argc < 3) { std::fprintf(stderr, "usage: render <module id> <out.wav> [--seconds N] [--out-jack NAME] [--set C=V]... [--in JACK=SOURCE]...\n"); return 2; }
	const std::string id = argv[1], path = argv[2];
	double seconds = 4;
	std::string outJack;
	std::vector<std::pair<std::string, double>> sets;
	std::vector<std::pair<std::string, std::string>> ins;
	for (int i = 3; i < argc; ++i) {
		const std::string a = argv[i];
		auto val = [&]() -> std::string { return i + 1 < argc ? argv[++i] : std::string(); };
		if (a == "--seconds") seconds = std::atof(val().c_str());
		else if (a == "--out-jack") outJack = val();
		else if (a == "--set" || a == "--in") {
			const std::string kv = val();
			const size_t eq = kv.find('=');
			if (eq == std::string::npos) { std::fprintf(stderr, "%s wants NAME=VALUE: %s\n", a.c_str(), kv.c_str()); return 2; }
			if (a == "--set") sets.push_back({kv.substr(0, eq), std::atof(kv.c_str() + eq + 1)});
			else ins.push_back({kv.substr(0, eq), kv.substr(eq + 1)});
		}
	}
	if (seconds <= 0 || seconds > 60) { std::fprintf(stderr, "--seconds must be between 0 and 60\n"); return 2; }
	std::vector<cm::Entry> reg;
	cm::PACK_ADD(reg);
	const cm::Entry *entry = nullptr;
	for (const cm::Entry &e : reg) if (id == e.id) entry = &e;
	if (!entry) { std::fprintf(stderr, "no module %s in this pack. It has:", id.c_str()); for (const cm::Entry &e : reg) std::fprintf(stderr, " %s", e.id); std::fprintf(stderr, "\n"); return 2; }
	std::unique_ptr<cm::Module> m = entry->make();
	const int os = m->oversample() > 0 ? m->oversample() : 2;
	const double fs = 48000.0 * os;
	m->seed(1);
	m->prepare(fs);
	for (const auto &s : sets) {
		if (m->control(s.first) < 0) { std::fprintf(stderr, "no control %s on %s. It has:", s.first.c_str(), id.c_str()); for (const auto &c : m->controls) std::fprintf(stderr, " '%s'", c.name); std::fprintf(stderr, "\n"); return 2; }
		m->set(s.first, s.second);
	}
	std::vector<std::unique_ptr<Src>> srcs;
	for (const auto &in : ins) {
		const int j = m->jack(in.first);
		if (j < 0 || m->jacks[size_t(j)].isOutput) { std::fprintf(stderr, "no input jack %s on %s. It has:", in.first.c_str(), id.c_str()); for (const cm::Jack &k : m->jacks) if (!k.isOutput) std::fprintf(stderr, " '%s'", k.name); std::fprintf(stderr, "\n"); return 2; }
		auto s = std::make_unique<Src>();
		const size_t colon = in.second.find(':');
		s->kind = in.second.substr(0, colon);
		s->arg = colon == std::string::npos ? 0 : std::atof(in.second.c_str() + colon + 1);
		if (s->kind != "saw" && s->kind != "sine" && s->kind != "square" && s->kind != "noise" && s->kind != "gate" && s->kind != "const" && s->kind != "note") { std::fprintf(stderr, "unknown source %s\n", in.second.c_str()); return 2; }
		if ((s->kind == "saw" || s->kind == "sine" || s->kind == "square" || s->kind == "gate") && s->arg <= 0) { std::fprintf(stderr, "%s needs a positive number: %s\n", s->kind.c_str(), in.second.c_str()); return 2; }
		s->jack.isOutput = true;
		m->jacks[size_t(j)].plugged = true;
		m->jacks[size_t(j)].net = {&s->jack};
		srcs.push_back(std::move(s));
	}
	int oj = -1;
	for (size_t k = 0; k < m->jacks.size(); ++k)
		if (m->jacks[k].isOutput && (outJack.empty() || outJack == m->jacks[k].name)) { oj = int(k); break; }
	if (oj < 0) { std::fprintf(stderr, "no output jack %s on %s. It has:", outJack.c_str(), id.c_str()); for (const cm::Jack &k : m->jacks) if (k.isOutput) std::fprintf(stderr, " '%s'", k.name); std::fprintf(stderr, "\n"); return 2; }
	const long frames = long(seconds * 48000);
	std::vector<int16_t> pcm;
	pcm.reserve(size_t(frames));
	cm::Bus bus;
	bus.cv = 0;
	bus.trig = 0;
	bus.gate = cm::kGateLow;
	double peak = 0;
	long n = 0;
	for (long f = 0; f < frames; ++f) {
		double acc = 0;
		for (int k = 0; k < os; ++k, ++n) {
			for (auto &s : srcs) s->tick(fs, n);
			m->tick(bus);
			acc += m->jacks[size_t(oj)].out;
		}
		const double v = acc / os;
		peak = std::max(peak, std::fabs(v));
		const double x = std::max(-1.0, std::min(1.0, v / 10.0));
		pcm.push_back(int16_t(std::lround(x * 32767)));
	}
	FILE *f = std::fopen(path.c_str(), "wb");
	if (!f) { std::fprintf(stderr, "cannot write %s\n", path.c_str()); return 1; }
	std::fwrite("RIFF", 1, 4, f); le32(f, uint32_t(36 + pcm.size() * 2)); std::fwrite("WAVEfmt ", 1, 8, f);
	le32(f, 16); le16(f, 1); le16(f, 1); le32(f, 48000); le32(f, 96000); le16(f, 2); le16(f, 16);
	std::fwrite("data", 1, 4, f); le32(f, uint32_t(pcm.size() * 2));
	for (int16_t s : pcm) le16(f, uint16_t(s));
	std::fclose(f);
	std::printf("%s: %s, %.1f s, jack '%s', peak %.2f V%s\n", path.c_str(), id.c_str(), seconds, m->jacks[size_t(oj)].name, peak, peak < 0.001 ? " (silent: patch an input with --in)" : "");
	return 0;
}
