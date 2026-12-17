// CLOCK: pulses in time with the MPC. The host gives the song position, the tempo and whether it is playing; this module turns them into a
// clock (RATE: a bar down to 1/32 and its triplets, or 24 to the beat, slowest first), a RESET when playing starts or the position jumps (a loop), a RUN
// gate and a pulse at the start of each bar (every pulse is a 5 ms trigger). SWING delays every second pulse. With SYNC on FREE it keeps time by itself, at the host's tempo
// (120 if it has none), whether or not the MPC is playing. Our own; pulses are placed from the position, so they land on the sample.
#pragma once

#include <algorithm>
#include <cmath>

#include "module.h"

namespace cm {

class Clock : public Module {
public:
	// Jack and control numbers are what saved patches hold: never reorder or remove, only append (sdk/docs/CONTRACT.md 2).
	enum { kClock, kReset, kRun, kBar };
	enum { cRate, cSwing, cSync };
	static constexpr int kRates = 11;

	// a pulse every this many quarter notes
	static double step(int rate)
	{
		static const double q[kRates] = {4.0, 2.0, 1.0, 2.0 / 3.0, 0.5, 1.0 / 3.0, 0.25, 1.0 / 6.0, 0.125, 1.0 / 12.0, 1.0 / 24.0};
		return q[std::clamp(rate, 0, kRates - 1)];
	}
	// how many pulses have come by song position ppq: pulse k is at k steps, an odd one delayed by `delay` quarter notes
	static long pulses(double ppq, double d, double delay)
	{
		const double u = ppq / d;
		const long even = std::max(0L, (long)std::floor(u * 0.5) + 1);
		const double q = (u - delay / d - 1.0) * 0.5;
		const long odd = q >= 0 ? (long)std::floor(q) + 1 : 0;
		return even + odd;
	}

	Clock()
	{
		addOut("CLOCK");
		addOut("RESET");
		addOut("RUN");
		addOut("BAR");
		addControl("RATE", 2, kRates);   // 1/4
		addControl("SWING", 0);
		addControl("SYNC", 0, 2);        // the host's transport, or free-running
		keepControls({"SYNC"});
		addLamps({"PLAY", "CLOCK", "BEAT 1", "BEAT 2", "BEAT 3", "BEAT 4"});
	}
	const char *type() const override { return "CLOCK"; }
	int oversample() const override { return 0; }

	void prepare(double fs) override
	{
		fs_ = fs;
		trig_ = std::max(1, (int)std::lround(0.005 * fs));
		wasRunning_ = false;
		free_ = 0;
		prev_ = 0;
		clockLeft_ = resetLeft_ = barLeft_ = 0;
		prevN_ = prevBar_ = 0;
		flash_ = Flash();
		lit_ = 0;
		jacks[kClock].channels = jacks[kReset].channels = jacks[kRun].channels = jacks[kBar].channels = 1;
	}

	void tick(const Bus &bus) override
	{
		const bool host = c(cSync) < 0.5;
		const double bpm = bus.bpm > 0 ? bus.bpm : 120.0;
		const double perSample = bpm / 60.0 / fs_;                 // quarter notes a sample
		const bool running = host ? bus.synced && bus.playing : true;
		double ppq = 0;
		if (host) ppq = bus.ppq;
		else { free_ += perSample; ppq = free_; }
		const double barBeats = bus.barBeats > 0 ? bus.barBeats : 4.0;
		const int rate = std::clamp((int)std::lround(c(cRate)), 0, kRates - 1);
		const double d = step(rate), delay = std::clamp(c(cSwing), 0.0, 1.0) * 0.5 * d;
		bool pulse = false, barPulse = false;
		if (running) {
			const bool jumped = !wasRunning_ || ppq < prev_ - 2 * perSample || ppq > prev_ + 4 * perSample + 0.01;
			if (jumped) {                                          // started, or the position moved (a loop, a locate): begin again from here
				prevN_ = pulses(ppq - 1e-9, d, delay);
				prevBar_ = (long)std::floor((ppq - 1e-9) / barBeats);
				if (host || wasRunning_) resetLeft_ = trig_;
			}
			const long n = pulses(ppq, d, delay), bar = (long)std::floor(ppq / barBeats);
			if (n > prevN_) pulse = true;
			if (bar > prevBar_) barPulse = true;
			prevN_ = n;
			prevBar_ = bar;
			if (pulse) clockLeft_ = trig_;
			if (barPulse) barLeft_ = trig_;
		}
		wasRunning_ = running;
		prev_ = ppq;
		jacks[kClock].setVoltage(0, clockLeft_ > 0 ? 10.0 : 0.0);
		jacks[kReset].setVoltage(0, resetLeft_ > 0 ? 10.0 : 0.0);
		jacks[kRun].setVoltage(0, running ? 10.0 : 0.0);
		jacks[kBar].setVoltage(0, barLeft_ > 0 ? 10.0 : 0.0);
		if (clockLeft_ > 0) --clockLeft_;
		if (resetLeft_ > 0) --resetLeft_;
		if (barLeft_ > 0) --barLeft_;
		flash_.tick(pulse, fs_);
		unsigned m = 0;
		if (running) {
			m |= 1u;
			const int beat = std::clamp((int)std::floor(std::fmod(std::max(0.0, ppq), barBeats)), 0, 3);
			m |= 4u << beat;
		}
		if (flash_.lit()) m |= 2u;
		lit_ = m;
	}
	unsigned lamps() const override { return lit_; }

private:
	double fs_ = 48000, free_ = 0, prev_ = 0;
	int trig_ = 240, clockLeft_ = 0, resetLeft_ = 0, barLeft_ = 0;
	long prevN_ = 0, prevBar_ = 0;
	bool wasRunning_ = false;
	Flash flash_;
	unsigned lit_ = 0;
};

} // namespace cm
