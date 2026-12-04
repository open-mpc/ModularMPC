// A module in the case: jacks that carry volts, controls 0..1 (or switch positions), and one sample of its circuit per tick().
// Audio is about +-5 V, CV 1 V/oct, gates kGate. The rack runs every module at twice the host rate.
#pragma once

#include <algorithm>
#include <cmath>
#include <string>
#include <vector>

namespace cm {

constexpr double kGate = 13.6, kGateLow = -0.96, kTrig = 15.0; // the 180 keyboard's GATE OUT (-0.96 / +13.6 V) and TRIG (+15 V, 2 ms)

struct Jack {
	const char *name = "";
	bool isOutput = false;
	double out = 0;                 // an output jack's voltage
	bool plugged = false;           // any cable here (breaks the jack's normal)
	std::vector<const Jack *> net;  // the outputs on this jack's net (set by the rack)

	// What an input sees: its normal when nothing is plugged in; else the net, outputs sharing it through their equal
	// 1k output resistors (a net of inputs only is pulled to 0 by their pots).
	double read(double normal = 0) const
	{
		if (!plugged)
			return normal;
		if (net.size() == 1)
			return net[0]->out;
		double s = 0;
		for (const Jack *j : net)
			s += j->out;
		return net.empty() ? 0 : s / double(net.size());
	}
};

struct Control {
	const char *name = "";
	double value = 0;  // sliders / knobs 0..1; switches: position 0..steps-1
	int steps = 0;     // 0 = continuous
};

// The case's keyboard bus (the 190 / 191J DIN bus).
struct Bus {
	double cv = 0, gate = 0, trig = 0;
};

class Module {
public:
	virtual ~Module() = default;
	virtual const char *type() const = 0;
	virtual void prepare(double fs) = 0; // fs: the rack's (oversampled) rate
	virtual void tick(const Bus &bus) = 0;

	std::vector<Jack> jacks;
	std::vector<Control> controls;
	std::vector<std::vector<int>> links; // jacks wired together inside the module (multiples)

	int jack(const std::string &n) const
	{
		for (size_t i = 0; i < jacks.size(); ++i)
			if (n == jacks[i].name)
				return int(i);
		return -1;
	}
	int control(const std::string &n) const
	{
		for (size_t i = 0; i < controls.size(); ++i)
			if (n == controls[i].name)
				return int(i);
		return -1;
	}
	void set(const std::string &n, double v)
	{
		const int i = control(n);
		if (i >= 0)
			controls[size_t(i)].value = v;
	}

protected:
	void addIn(const char *n) { jacks.push_back({n, false, 0, false, {}}); }
	void addOut(const char *n) { jacks.push_back({n, true, 0, false, {}}); }
	void addControl(const char *n, double v, int steps = 0) { controls.push_back({n, v, steps}); }
	double c(int i) const { return controls[size_t(i)].value; }
};

// ---- panel parts -------------------------------------------------------------------------------------------------------------
// Audio ("A") taper: 15 % of the track at mid travel.
inline double audioTaper(double x)
{
	constexpr double k = 3.469;
	return std::expm1(k * std::clamp(x, 0.0, 1.0)) / std::expm1(k);
}
// The same pot wired the other way round (the 110's RESONANCE: the signal is on terminal 1).
inline double reverseAudioTaper(double x) { return 1.0 - audioTaper(1.0 - x); }

// The current a pot (resistance p, wiper at fraction a, driven by v) puts into a virtual ground through r.
inline double potCurrent(double v, double a, double p, double r) { return v * a / (r + a * (1 - a) * p); }

} // namespace cm
