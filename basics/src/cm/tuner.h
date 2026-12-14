// TUNER: the note a signal plays, and how far off it is, on lamps (a card has no text of its own to change). Our own.
// Pitch by the YIN difference function on the input, averaged down to about 24 kHz, then refined over many periods so that
// high notes read as finely as low ones. The work is spread over the samples, never done in one. Mono: the first voice.
#pragma once

#include <algorithm>
#include <cmath>

#include "module.h"

namespace cm {

class Tuner : public Module {
public:
	// Jack and control numbers are what saved patches hold: never reorder or remove, only append (sdk/docs/CONTRACT.md 2).
	enum { kIn, kThru };
	enum { cA4 };

	Tuner()
	{
		addIn("IN");
		addOut("THRU");
		addControl("A4", 10, 21); // 430 .. 450 Hz
		addLamps({"C", "D", "E", "F", "G", "A", "B", "SHARP", "FLAT 3", "FLAT 2", "FLAT 1", "IN TUNE", "SHARP 1", "SHARP 2", "SHARP 3"});
		through("IN", "THRU");
	}
	const char *type() const override { return "TUNER"; }
	int oversample() const override { return 0; }

	void prepare(double fs) override
	{
		every_ = std::max(1, (int)std::lround(fs / 24000.0));
		rate_ = fs / every_;
		budget_ = std::max(1, (int)(6.0e6 / fs)); // multiply-adds a sample: about 6 million a second
		acc_ = 0.0;
		count_ = fill_ = 0;
		stage_ = kCollect;
		lamps_ = 0;
		last_[0] = last_[1] = last_[2] = 0.0;
		hz_ = 0.0;
	}

	void tick(const Bus &) override
	{
		const Jack &in = jacks[kIn];
		Jack &thru = jacks[kThru];
		const int n = std::max(1, std::min(in.plugged ? in.netChannels() : 1, int(Jack::kVoices)));
		thru.channels = n;
		for (int k = 0; k < n; ++k) thru.setVoltage(k, in.readVoice(k));

		acc_ += in.readVoice(0);
		if (++count_ >= every_) {
			if (stage_ == kCollect) {
				x_[fill_] = acc_ / count_;
				if (++fill_ >= kLength) begin();
			}
			acc_ = 0.0;
			count_ = 0;
		}
		if (stage_ != kCollect) work(budget_);
	}

	unsigned lamps() const override { return lamps_; }
	double hertz() const { return hz_; } // the last reading; 0: nothing to read (for the tests)

private:
	static constexpr int kWindow = 1024, kMaxLag = 960, kLength = kWindow + kMaxLag + 8; // down to 25 Hz
	enum Stage { kCollect, kSearch, kRefine };

	void begin()
	{
		double mean = 0.0;
		for (int i = 0; i < kLength; ++i) mean += x_[i];
		mean /= kLength;
		double power = 0.0;
		for (int i = 0; i < kLength; ++i) {
			x_[i] -= mean;
			power += x_[i] * x_[i];
		}
		if (power / kLength < 0.02 * 0.02) { // silence, or a steady voltage
			publish(0.0);
			return;
		}
		stage_ = kSearch;
		lag_ = 1;
		at_ = 0;
		sum_ = 0.0;
		running_ = 0.0;
	}

	// The difference of the window with itself `lag` later, a piece at a time; true when it is complete (in sum_).
	bool difference(int &budget)
	{
		const int end = std::min(kWindow, at_ + budget);
		for (int i = at_; i < end; ++i) {
			const double d = x_[i] - x_[i + lag_];
			sum_ += d * d;
		}
		budget -= end - at_;
		at_ = end;
		return at_ >= kWindow;
	}

	void work(int budget)
	{
		while (budget > 0 && stage_ != kCollect) {
			if (!difference(budget)) return;
			const double d = sum_;
			sum_ = 0.0;
			at_ = 0;
			if (stage_ == kSearch) search(d);
			else refine(d);
		}
	}

	// YIN: the first dip of the difference, normalised by its mean so far, that goes under the threshold. A period seldom falls on
	// a whole sample, so a dip is judged at the bottom of the parabola through it, not at the sample beside it.
	void search(double d)
	{
		d_[lag_] = d;
		const double before = running_; // the sum up to the lag before this one
		running_ += d;
		if (lag_ > 4 && d_[lag_ - 1] <= d_[lag_ - 2] && d_[lag_ - 1] < d) {
			const double a = d_[lag_ - 2], b = d_[lag_ - 1], bottom = b - 0.25 * (a - d) * vertex(a, b, d);
			if (bottom * (lag_ - 1) < 0.15 * before) {
				found(period(d_, lag_ - 1));
				return;
			}
		}
		if (++lag_ > kMaxLag) publish(0.0); // no period: noise, or out of range
	}

	static double vertex(double a, double b, double c) // of the parabola through three equally spaced points, from the middle one
	{
		const double bend = a - 2.0 * b + c;
		return bend > 0.0 ? std::clamp(0.5 * (a - c) / bend, -1.0, 1.0) : 0.0;
	}
	static double period(const double *d, int lag) { return lag + vertex(d[lag - 1], d[lag], d[lag + 1]); }

	// A short period is measured again over many periods: the same error, divided by their number. Four times as many each time,
	// so that the estimate is always good enough to find the next dip.
	void found(double p)
	{
		estimate_ = p;
		most_ = std::max(1, (int)std::floor((kMaxLag - 4) / p));
		periods_ = 1;
		again();
	}
	void again()
	{
		if (periods_ >= most_) {
			publish(rate_ / estimate_);
			return;
		}
		periods_ = std::min(most_, periods_ * 4);
		centre_ = (int)std::lround(estimate_ * periods_);
		lag_ = centre_ - 3;
		tried_ = 0;
		stage_ = kRefine;
	}

	void refine(double d)
	{
		near_[tried_++] = d;
		if (tried_ < 7) {
			++lag_;
			return;
		}
		int low = 1;
		for (int i = 2; i < 6; ++i)
			if (near_[i] < near_[low]) low = i;
		const double p = (centre_ - 3 + low + vertex(near_[low - 1], near_[low], near_[low + 1])) / periods_;
		if (std::fabs(p - estimate_) * periods_ < 2.5) estimate_ = p;
		else most_ = periods_; // no dip where one was due: keep what there is
		again();
	}

	// The middle one of the last three readings goes to the lamps; then the next window is collected.
	void publish(double hz)
	{
		stage_ = kCollect;
		fill_ = 0;
		last_[0] = last_[1];
		last_[1] = last_[2];
		last_[2] = hz;
		double m = std::max(std::min(last_[0], last_[1]), std::min(std::max(last_[0], last_[1]), last_[2]));
		if (hz <= 0.0) m = 0.0;
		else if (m <= 0.0) m = hz;
		hz_ = m;
		if (m <= 0.0) {
			lamps_ = 0;
			return;
		}
		const double a4 = 430.0 + c(cA4);
		const double note = 69.0 + 12.0 * std::log2(m / a4);
		const int nearest = (int)std::lround(note);
		const double cents = 100.0 * (note - nearest), off = std::fabs(cents);
		static const unsigned names[12] = {1u, 1u | 128u, 2u, 2u | 128u, 4u, 8u, 8u | 128u, 16u, 16u | 128u, 32u, 32u | 128u, 64u};
		const int step = off <= 3.0 ? 0 : off <= 10.0 ? 1 : off <= 25.0 ? 2 : 3;
		const int meter = 11 + (cents < 0.0 ? -step : step);
		lamps_ = names[((nearest % 12) + 12) % 12] | 1u << meter;
	}

	double rate_ = 24000.0, acc_ = 0.0, sum_ = 0.0, running_ = 0.0, estimate_ = 0.0, hz_ = 0.0;
	int every_ = 4, budget_ = 64, count_ = 0, fill_ = 0, lag_ = 1, at_ = 0, most_ = 1, periods_ = 1, centre_ = 0, tried_ = 0;
	Stage stage_ = kCollect;
	unsigned lamps_ = 0;
	double x_[kLength] = {}, d_[kMaxLag + 2] = {}, near_[7] = {}, last_[3] = {};
};

} // namespace cm
