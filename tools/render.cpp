// Audition renders of the engine (MIDI-CV -> 110 -> OUTPUT) into build/*.wav.
//   g++ -std=c++17 -O2 -I src tools/render.cpp -o build/render && ./build/render
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <functional>
#include <memory>
#include <vector>

#include "cm/m110.h"
#include "cm/m140.h"
#include "cm/rack.h"

using namespace cm;

static constexpr int kSr = 48000;

static void wav(const char *path, const std::vector<float> &x)
{
	FILE *f = std::fopen(path, "wb");
	if (!f)
		return;
	const uint32_t data = uint32_t(x.size() * 2), riff = data + 36, sr = kSr, rate = kSr * 2, fmt = 16;
	const uint16_t pcm = 1, ch = 1, align = 2, bits = 16;
	std::fwrite("RIFF", 1, 4, f);
	std::fwrite(&riff, 4, 1, f);
	std::fwrite("WAVEfmt ", 1, 8, f);
	std::fwrite(&fmt, 4, 1, f);
	std::fwrite(&pcm, 2, 1, f);
	std::fwrite(&ch, 2, 1, f);
	std::fwrite(&sr, 4, 1, f);
	std::fwrite(&rate, 4, 1, f);
	std::fwrite(&align, 2, 1, f);
	std::fwrite(&bits, 2, 1, f);
	std::fwrite("data", 1, 4, f);
	std::fwrite(&data, 4, 1, f);
	for (float v : x) {
		const int16_t s = int16_t(std::lround(std::max(-1.f, std::min(1.f, v)) * 32767));
		std::fwrite(&s, 2, 1, f);
	}
	std::fclose(f);
}

struct Synth {
	Rack rack;
	MidiCv *midi;
	int k, v, o;
	Synth()
	{
		rack.prepare(kSr);
		midi = new MidiCv();
		k = rack.add(std::unique_ptr<Module>(midi));
		v = rack.add(std::make_unique<Module110>());
		o = rack.add(std::make_unique<OutputModule>());
		rack.connect(rack.ref(v, "VCA OUT HIGH"), rack.ref(o, "MONO"));
		rack.connect(rack.ref(k, "GATE 1"), rack.ref(v, "VCA MOD IN 1"));
		m().set("VCA MOD 1", 0.67);
		m().set("VCF SIG 1", 1);
		m().set("VCA SIG 1", 1);
		rack.module(o).set("LEVEL", 1);
	}
	Module &m() { return rack.module(v); }
	// 16 steps of an eighth-note line; `at` may move controls over t = 0 .. 1
	std::vector<float> line(double secs, const std::function<void(double)> &at)
	{
		static const int notes[] = {36, 36, 48, 36, 39, 36, 46, 43, 36, 36, 48, 51, 39, 41, 43, 46};
		std::vector<float> out, l(64), r(64);
		const int step = kSr / 8, total = int(secs * kSr);
		int held = -1;
		for (int i = 0; i < total; i += 64) {
			const int pos = i % step, n = notes[(i / step) % 16];
			if (pos < 64) {
				midi->noteOn(n, 100);
				held = n;
			} else if (pos >= step * 6 / 10 && held >= 0) {
				midi->noteOff(held);
				held = -1;
			}
			at(double(i) / total);
			rack.process(l.data(), r.data(), 64);
			out.insert(out.end(), l.begin(), l.end());
		}
		return out;
	}
};

int main()
{
	const char *names[] = {"triangle", "saw", "pulse"};
	for (int w = 0; w < 3; ++w) {
		Synth s;
		s.m().set("WAVE", w);
		s.m().set("CUTOFF", 0.55);
		s.m().set("RES", 0.55);
		const auto x = s.line(8, [&](double t) { s.m().set("CUTOFF", 0.4 + 0.45 * std::sin(M_PI * t)); });
		char path[64];
		std::snprintf(path, sizeof path, "build/110_%s.wav", names[w]);
		wav(path, x);
		float pk = 0;
		for (float v : x)
			pk = std::max(pk, std::fabs(v));
		std::printf("%s peak %.3f\n", path, pk);
	}
	{
		Synth s;
		s.m().set("CUTOFF", 0.5);
		s.m().set("VCF MOD 1", 1);
		const auto x = s.line(8, [&](double t) { s.m().set("RES", 0.3 + 0.7 * t); });
		wav("build/110_resonance.wav", x);
	}
	{ // the 140's envelope on filter and amplifier through one cable, its LFO on the pulse width
		Synth s;
		const int e = s.rack.add(std::make_unique<Module140>());
		s.rack.disconnect(1); // the bare gate into the VCA
		s.rack.connect(s.rack.ref(e, "ENV-1 OUT 1"), s.rack.ref(s.v, "VCF MOD IN 2"));
		s.rack.connect(s.rack.ref(e, "LFO OUT 1"), s.rack.ref(s.v, "EXT PW MOD"));
		Module &env = s.rack.module(e);
		env.set("ENV-1 ATTACK", 0);
		env.set("ENV-1 DECAY", 0.45);
		env.set("ENV-1 SUSTAIN", 0.25);
		env.set("ENV-1 RELEASE", 0.3);
		env.set("FREQ", 0.35);
		s.m().set("WAVE", 2);
		s.m().set("PW", 0.5);
		s.m().set("VCA MOD 1", 0.9);
		s.m().set("VCF MOD 2", 0.55);
		s.m().set("CUTOFF", 0.35);
		s.m().set("RES", 0.62);
		const auto x = s.line(16, [&](double t) { s.m().set("CUTOFF", 0.3 + 0.2 * std::sin(M_PI * t)); });
		wav("build/voice_110_140.wav", x);
		float pk = 0;
		for (float v : x)
			pk = std::max(pk, std::fabs(v));
		std::printf("build/voice_110_140.wav peak %.3f\n", pk);
	}
	return 0;
}
