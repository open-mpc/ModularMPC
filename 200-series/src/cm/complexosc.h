// 259 COMPLEX OSC: a modulation oscillator, a principal oscillator and its wave shaping, after Buchla's sheets of the 259 (B2590, rev.
// 11/78). The audio and control paths are the sheets' circuits with their own values, in circuit volts: the triangle core's comparator
// thresholds, the JFET sine shaper, the timbre wavefolder (as published by Esqueda, Pontynen, Valimaki, Parker and Bilbao, DAFx-17) and
// the JFET that drives it, the Symmetry switching stage, the vactrols behind Order, Timbre and the Mod Index, the balanced modulator, and
// the linear FM currents. docs/259-complex-osc.md says what is assumed. Polyphonic: up to 16 voices.
#pragma once

#include <algorithm>
#include <cmath>

#include "module.h"

namespace cm {

class ComplexOsc259 : public Module {
public:
	// Jack and control numbers are what saved patches hold: never reorder or remove, only append (sdk/docs/CONTRACT.md 2).
	enum { kModFm, kModCv, kModKey, kIndexCv, kFm, kCv, kKey, kLockIn, kSymCv, kOrderCv, kTimbreCv,
	       kModTri, kModCvOut, kModOut, kSine, kSquare, kFinal };
	enum { cRange, cWave, cModFreq, cModFine, cModFmAmt, cModCvAmt, cLock, cAm, cPm, cTm, cIndex, cIndexAmt,
	       cPitch, cFine, cFmAmt, cCvAmt, cLockGain, cSym, cOrder, cTimbre, cTimbreAmt };
	enum Wave { kTri = 0, kSqr, kSaw };          // the lever's positions, bottom to top
	static constexpr int kV = Jack::kVoices;
	static constexpr double kC4 = 0.40625;       // the pitch knob's place for C4: log2(261.6 / 27.5) / 8

	ComplexOsc259()
	{
		for (const char *n : {"M FM IN", "M CV IN", "M KEY IN", "INDEX CV", "FM IN", "PITCH CV", "KEY IN", "LOCK IN", "SYM CV", "ORDER CV",
		                      "TIMBRE CV"}) addIn(n);
		for (const char *n : {"MOD TRI", "MOD CV OUT", "MOD OUT", "SINE", "SQUARE", "FINAL"}) addOut(n);
		addControl("M RANGE", 1, 2);             // 0 low, 1 high
		addControl("WAVE", kTri, 3);
		addControl("M FREQ", 0.3);
		addControl("M FINE", 0.5);
		addControl("M FM AMT", 0.0);
		addControl("M CV AMT", 0.5);             // the attenuators with a middle: 0.5 is nothing, left of it inverts
		for (const char *n : {"PHASE LOCK", "AMPL MOD", "PITCH MOD", "TIMBRE MOD"}) addControl(n, 0, 2);
		addControl("MOD INDEX", 0.0);
		addControl("INDEX CV AMT", 0.5);
		addControl("PITCH", kC4);
		addControl("FINE", 0.5);
		addControl("FM AMT", 0.0);
		addControl("PITCH CV AMT", 0.5);
		addControl("LOCK GAIN", 0.0);
		addControl("SYMMETRY", 0.5);
		addControl("ORDER", 0.0);
		addControl("TIMBRE", 0.25);
		addControl("TIMBRE CV AMT", 0.5);
		tuningControls({"M RANGE", "M FREQ", "M FINE", "PITCH", "FINE"});
		addLamps({"MOD", "SAW", "SQR", "TRI", "LOCK", "AM", "PM", "TM", "SYM", "ORDER"});
	}
	const char *type() const override { return "259 COMPLEX OSC"; }
	int oversample() const override { return 2; }
	void prepare(double fs) override
	{
		fs_ = fs;
		every_ = std::max(1, (int)std::lround(fs / 3000.0));
		count_ = 0;
		n_ = 1;
		for (Voice &s : v_) s = Voice();
		lp_ = 1.0 - std::exp(-2.0 * kPi * 1330.0 / fs);      // 1.2 M across 100 pF after the folder's summer
		drive_ = 1.0 - std::exp(-2.0 * kPi * 10300.0 / fs);  // 33 k across 470 pF in the stage that drives it
		hp_ = std::exp(-2.0 * kPi * 8.0 / fs);
		const double dt = every_ / fs;
		rise_ = 1.0 - std::exp(-dt / 0.012);                 // the vactrols
		fall_ = 1.0 - std::exp(-dt / 0.25);
		slow_ = 1.0 - std::exp(-dt / 0.005);                 // knobs, and the vactrol inside Symmetry's servo loop
		hm_ = std::exp(-1.0 / (fs * 47e3 * 50e-6));           // the FM jacks' coupling capacitors
		hf_ = std::exp(-1.0 / (fs * 47e3 * 56e-6));
		buildSine();
		buildOrder();
		for (int i = kModTri; i <= kFinal; ++i) jacks[i].channels = 1;
		mLamp_ = 0.0;
	}
	void tick(const Bus &bus) override
	{
		const bool control = count_ == 0;
		if (++count_ >= every_) count_ = 0;
		if (control) {
			int n = 1;
			for (int i = kModFm; i <= kTimbreCv; ++i) n = std::max(n, jacks[i].netChannels());
			for (int k = n_; k < n; ++k) v_[k] = Voice();
			n_ = n;
			for (int i = kModTri; i <= kFinal; ++i) jacks[i].channels = n;
		}
		const int wave = std::clamp((int)std::lround(c(cWave)), 0, 2);
		const bool lock = c(cLock) >= 0.5, am = c(cAm) >= 0.5, pm = c(cPm) >= 0.5, tm = c(cTm) >= 0.5, low = c(cRange) < 0.5;
		const double potM = c(cModFmAmt) * c(cModFmAmt), potP = c(cFmAmt) * c(cFmAmt), gain = c(cLockGain);
		for (int k = 0; k < n_; ++k) {
			Voice &s = v_[k];
			if (control) knobs(s, k, bus);

			// ---- the modulation oscillator: a triangle between 0 V and its comparator's high output. The PHASE LOCK switch lets the
			// principal oscillator's square move that upper threshold (R82 39 k from the gates, R83 82 k)
			const double fmm = fmHp(s.xm, s.ym, potM * jacks[kModFm].readVoice(k), hm_) / 2.07; // 47 k into 44 uA of reference current
			const double dm = std::clamp(s.fm * (1.0 + fmm), 0.0, 0.45 * fs_) / fs_;
			const double mtop = !lock ? 1.0 : s.up ? kLockHigh : kLockLow;
			const double mstep = 4.0 * dm;
			const Turn mt = sweep(s.mtri, s.mup, mtop, mstep);
			double m = modVolts(wave, s.mtri, s.mup, mtop);
			const auto modJump = [&](double level, bool wasUp, double r) {
				const double top = wasUp ? level : mtop;
				m += r * (modVolts(wave, level, !wasUp, top) - modVolts(wave, level, wasUp, top));
			};
			if (mt.turned) modJump(mt.level, !s.mup, -0.5 * (1.0 - mt.since) * (1.0 - mt.since));
			const double mbound = s.mup ? mtop : -1.0;
			const double mbefore = mstep > 0.0 ? (s.mup ? mbound - s.mtri : s.mtri - mbound) / mstep : 2.0;
			if (mbefore >= 0.0 && mbefore < 1.0) modJump(mbound, s.mup, 0.5 * (1.0 - mbefore) * (1.0 - mbefore));
			const double modv = m;                          // the "5 V mod c.v." of the sheets: the selected wave itself
			const double mac = fmHp(s.xo, s.yo, modv, hf_); // and through 56 uF, for the signal output

			// ---- linear FM of the principal oscillator, as currents into its 43 uA reference
			double fm = fmHp(s.xf, s.yf, potP * jacks[kFm].readVoice(k), hf_) / 2.035; // 56 uF, 47 k
			if (pm) {
				double v = 0.2 * modv;                                   // R126 10 k over R125 2.49 k
				if (!low) v = fmHp(s.xp, s.yp, v, s.hpMod);              // C16A, shorted in the low range
				fm += v * s.fmCond / 43.3e-6;
			}
			const double dp = std::clamp(s.f * (1.0 + fm), 0.0, 0.45 * fs_) / fs_;

			// ---- the principal oscillator: a triangle between the comparator's thresholds. PHASE LOCK IN moves the upper one.
			const double in = std::clamp(jacks[kLockIn].readVoice(k) * (20.0 / 30.0), -0.6, 0.6); // R160 and the diodes
			double top = 1.0 + 0.143 * 4.3 * gain * in / kTriV;
			const double step = 4.0 * dp;
			const Turn t = sweep(s.tri, s.up, top, step);
			const double volts = kTriV * s.tri;

			// the square and the high-order stage jump where the triangle turns: polyBLEP on both sides of the turn
			double sq = s.up ? 1.0 : -1.0;
			double high = highPath(volts, s.up, s.g);
			const auto jump = [&](double level, bool wasUp, double r) { // r: the residual's size and side
				sq += r * (wasUp ? -2.0 : 2.0);
				high += r * (highPath(level * kTriV, !wasUp, s.g) - highPath(level * kTriV, wasUp, s.g));
			};
			if (t.turned) jump(t.level, !s.up, -0.5 * (1.0 - t.since) * (1.0 - t.since));
			const double bound = s.up ? top : -1.0;
			const double before = step > 0.0 ? (s.up ? bound - s.tri : s.tri - bound) / step : 2.0;
			if (before >= 0.0 && before < 1.0) jump(bound, s.up, 0.5 * (1.0 - before) * (1.0 - before));

			const double sine = sineAt(volts);

			// ---- TIMBRE: the current in vactrol B's lamp; TIMBRE MOD takes some of it away through vactrol C
			const double node = tm ? (s.v28 / 39.0 + modv * s.tmCond * 1000.0) / (1.0 / 39.0 + 1.0 / 33.0 + s.tmCond * 1000.0)
			                       : s.v28 * (33.0 / 72.0);
			const double lamp = std::max(0.0, kLamp - 0.616 * 3.03 * node) / kLamp; // 0..1
			s.sum += lamp;

			// ---- the low-order path: the sine, driven by the JFET pair into the wavefolder; Symmetry's voltage offsets it
			const double x = sine * (3.3 / 71.3) * (1.0 + 33.0 / 15.0 + kDrive * lamp) + s.offset;
			s.xl += drive_ * (x - s.xl);
			const double folded = foldAA(s, s.xl);
			s.lp += lp_ * (folded - s.lp);

			// ---- the high-order path: the switched ramps, crossfaded in over the sine by vactrol B (two halves, 22 k || 2 nF between)
			s.vm += s.ta * (s.tb1 * high + s.tb2 * sine - s.vm);
			const double vp = (s.gB * s.vm + kG22 * sine) / (s.gB + kG22);
			const double saw = vp * (1.0 + 12.0 / 22.0) - sine * (12.0 / 22.0);

			// ---- ORDER: vactrols E and F into one node, then the gain stage
			const double v33 = 2.47 * (s.mixLo * s.lp + (1.0 - s.mixLo) * saw);

			// ---- AMPL MOD: a balanced modulator whose leg is vactrol G (servoed to the mod voltage), its level vactrol H
			double g = -33.0 / 82.0;
			if (am) {
				const double vmn = 4.0 - 0.4008 * modv;
				const double rg = vmn / ((15.0 - vmn) / 30.1 - vmn / 20.0); // k
				g += 6.256 * s.amAtt * (5.0 / 3.0 * rg / (rg + 12.5) - 2.0 / 3.0);
			}
			const double y = g * v33;
			const double out = hp_ * (s.hy + y - s.hx);
			s.hx = y;
			s.hy = std::fabs(out) < 1e-18 ? 0.0 : out;

			jacks[kModTri].setVoltage(k, 5.0 * s.mtri);
			jacks[kModCvOut].setVoltage(k, 2.24 * modv);             // IC3: 62 k over 49.9 k
			jacks[kModOut].setVoltage(k, mac * (10.0 / kModV));      // the sheet's +-2.1 V, brought to the rack's +-5
			jacks[kSine].setVoltage(k, sine * (5.0 / sineTop_));
			jacks[kSquare].setVoltage(k, 5.0 * sq);
			// the sheets' output is a few volts; times 1.5 for the rack's +-5 V, bending over above 8 V
			const double o = 1.5 * s.hy;
			jacks[kFinal].setVoltage(k, std::fabs(o) <= 8.0 ? o : std::copysign(8.0 + 2.0 * std::tanh((std::fabs(o) - 8.0) / 2.0), o));
			if (k == 0) mLamp_ = modv - 0.5 * kModV;
		}
	}
	unsigned lamps() const override
	{
		unsigned m = mLamp_ > 0.0 ? 1u : 0u;
		const int wave = std::clamp((int)std::lround(c(cWave)), 0, 2);
		m |= wave == kSaw ? 2u : wave == kSqr ? 4u : 8u;
		for (int i = 0; i < 4; ++i)
			if (c(cLock + i) >= 0.5) m |= 16u << i;
		if (v_[0].g < 0.0) m |= 256u;
		if (v_[0].mixLo < 0.5) m |= 512u;
		return m;
	}

private:
	static constexpr double kPi = 3.14159265358979323846;
	static constexpr double kTriV = 2.57;        // the core's triangle: 4.99 k / 28.7 k around a 4.3 V square
	static constexpr double kLamp = 8.33;        // mA, the most through vactrol B's lamp (1.8 k to -15 V)
	static constexpr double kDrive = 44.5;       // what the JFET adds to the drive stage's gain, wide open (the "max timbre" trim)
	static constexpr double kG22 = 1.0 / 22e3;
	static constexpr int kTable = 1024;
	static constexpr double kModV = 4.62;                             // the modulation triangle's top: the comparator's high output
	static constexpr double kLockHigh = 2.0 * 4.44 / kModV - 1.0;     // and with the switch on, while the principal square is high ...
	static constexpr double kLockLow = 2.0 * 4.81 / kModV - 1.0;      // ... and low
	struct Voice {
		double tri = -1, mtri = -1, f = 261.6, fm = 100.0;
		bool up = true, mup = true, set = false;
		double xo = 0.5 * kModV, yo = 0;               // (the output capacitor starts charged)
		double xm = 0, ym = 0, xf = 0, yf = 0, xp = 0, yp = 0, hpMod = 0.999;
		double knobT = 0.25, knobS = 0.5, v28 = 7.3, sum = 0, offset = 0, g = 0, mixLo = 1;
		double iB = 0, iE = 0, iF = 0, iX = 0;   // the vactrols' lamp currents as their cells follow them, A
		double gB = 0, ta = 0, tb1 = 0, tb2 = 0, vm = 0, fmCond = 0, tmCond = 0, amAtt = 0;
		double x1 = 0, F1 = 0, xl = 0, lp = 0, hx = 0, hy = 0;
	};

	// A triangle core, one sample: up to `top`, down to -1. Says whether it turned, where, and how far into the sample.
	struct Turn {
		bool turned = false;
		double level = 0.0, since = 0.0;
	};
	static Turn sweep(double &tri, bool &up, double top, double step)
	{
		Turn t;
		if (up && tri + step >= top) t.level = std::max(tri, top);
		else if (!up && tri - step <= -1.0) t.level = -1.0;
		else {
			tri += up ? step : -step;
			return t;
		}
		const double over = up ? tri + step - t.level : t.level - (tri - step);
		t.turned = true;
		t.since = step > 0.0 ? std::clamp(over / step, 0.0, 1.0) : 0.0;
		tri = up ? t.level - over : t.level + over;
		up = !up;
		return t;
	}
	// What IC5 puts on the 5 V line. Triangle: the core. Square: the comparator. Saw: IC2 with the triangle switched into its +
	// input on the falling half (R50 15 k, R45 24 k; R51 20 k, R52 68 k to -15 V, R53 10 k), which makes a falling ramp.
	static double modVolts(int wave, double tri, bool up, double top)
	{
		const double v = 0.5 * kModV * (1.0 + tri);
		if (wave == kSqr) return up ? 0.5 * kModV * (1.0 + top) : 0.0;
		if (wave == kSaw) return 2.27 + (up ? -0.5 : 0.513) * v;
		return v;
	}

	static double resistance(double i) { return 3.464 / std::pow(std::max(i, 2.0e-6), 1.4) + 1136.0; } // the 292's vactrol law
	void follow(double &state, double target) const { state += (target > state ? rise_ : fall_) * (target - state); }
	static double fmHp(double &x1, double &y1, double x, double a)
	{
		const double y = a * (y1 + x - x1);
		x1 = x;
		y1 = std::fabs(y) < 1e-18 ? 0.0 : y;
		return y1;
	}

	// The knobs, control voltages, vactrols and everything that moves as slowly as they do, about 3000 times a second.
	void knobs(Voice &s, int k, const Bus &bus)
	{
		const auto amt = [this](int ctl) { return 2.0 * c(ctl) - 1.0; };
		const double lo = c(cRange) >= 0.5 ? 27.5 : 0.25; // eight octaves from either
		const double mo = 8.0 * c(cModFreq) + (c(cModFine) - 0.5) * 7.0 / 12.0 + amt(cModCvAmt) * jacks[kModCv].readVoice(k) + jacks[kModKey].readVoice(k);
		s.fm = lo * std::exp2(std::clamp(mo, -12.0, 16.0));
		// KEY IN is 1 V an octave and follows the case's keyboard when nothing is patched in; the knob at C4 plays in tune
		const double po = 8.0 * c(cPitch) + (c(cFine) - 0.5) * 7.0 / 12.0 + amt(cCvAmt) * jacks[kCv].readVoice(k) + jacks[kKey].readVoice(k, bus.cv);
		s.f = 27.5 * std::exp2(std::clamp(po, -6.0, 12.0));

		const bool first = !s.set;
		s.set = true;
		const auto smooth = [&](double &state, double target) { state += (first ? 1.0 : slow_) * (target - state); };

		// Mod Index: one current through the lamps of vactrols C, FM and H in series (7 mA full up)
		const double index = std::clamp(c(cIndex) + amt(cIndexAmt) * jacks[kIndexCv].readVoice(k) / 10.0, 0.0, 1.0);
		follow(s.iX, 7.0e-3 * index);
		const double rx = resistance(s.iX);
		s.fmCond = 1.0 / (rx * (2.0 + rx / 220e3));                    // two cells in series, 220 k off their junction
		s.hpMod = std::exp(-1.0 / (fs_ * 2.2e-6 * (2.0 * rx + 2.0e3)));
		s.tmCond = 1.0 / rx;
		const double rk = rx / 1000.0;
		s.amAtt = (1.0 / rk) / (1.0 / rk + 1.0 / 22.0 + 1.0 / (rk + 22.0)) * (22.0 / (rk + 22.0));

		// Timbre: the knob starts where the lamp starts to glow; CV through its attenuverter
		smooth(s.knobT, std::clamp(c(cTimbre) + amt(cTimbreAmt) * jacks[kTimbreCv].readVoice(k) / 10.0, -0.6, 1.0));
		s.v28 = std::clamp(9.73 * (1.0 - s.knobT), -0.6, 15.0);
		const double lamp = first || every_ <= 1 ? std::max(0.0, kLamp - 0.856 * s.v28) / kLamp : s.sum / every_;
		s.sum = 0.0;
		follow(s.iB, kLamp * 1.0e-3 * lamp);
		const double rb = resistance(s.iB);
		s.gB = 1.0 / rb;
		// the node between B's two halves: 22 k and 2 nF to ground, the second half on to the sine through 22 k
		const double s2 = s.gB + kG22, a = 2.0 * s.gB + kG22 - s.gB * s.gB / s2;
		s.ta = 1.0 - std::exp(-a / (2.0e-9 * fs_));
		s.tb1 = s.gB / a;
		s.tb2 = s.gB * kG22 / (s2 * a);

		// Symmetry: vactrol D's cell is servoed to the knob's voltage; it sets the gain on every other half of the ramps
		const double vs = 15.0 * c(cSym), cv = jacks[kSymCv].readVoice(k);
		const double vd = std::max(0.2, 6.012 - 0.255 * vs - 0.382 * cv);
		const double den = (15.0 - vd) / 30.1 - vd / 20.0;
		const double gs = den > 1e-6 ? 3.0 * (vd / den) / (18.0 + vd / den) - 2.0 : 1.0;
		smooth(s.g, gs);
		const double vc = std::clamp(-(0.867 * vs + 1.3 * cv), -13.5, 13.5);
		smooth(s.knobS, -(33.0 / 370.0) * (0.536 * vc + 6.96));
		s.offset = s.knobS;

		// Order: a transistor pair shares 6.1 mA between the lamps of vactrols E (folder) and F (ramps)
		const double base = (5.0 - 0.667 * 15.0 * c(cOrder) - jacks[kOrderCv].readVoice(k)) / 5.7;
		const double pos = std::clamp((base + 1.2) / 2.4, 0.0, 1.0) * kTable;
		const int i = std::min((int)pos, kTable - 1);
		const double ie = order_[i] + (order_[i + 1] - order_[i]) * (pos - i);
		if (first) { s.iE = ie; s.iF = kTail - ie; s.iB = kLamp * 1.0e-3 * lamp; }
		follow(s.iE, ie);
		follow(s.iF, kTail - ie);
		const double ge = 1.0 / resistance(s.iE), gf = 1.0 / resistance(s.iF);
		s.mixLo = ge / (ge + gf);
	}

	// The high-order stage (IC25, IC26 and the switches): the triangle less a diode's drop, turned over by the square, and on every
	// half where the triangle is positive scaled by Symmetry's gain.
	static double highPath(double tri, bool up, double g)
	{
		const double d = std::copysign(std::max(0.0, std::fabs(tri) - 0.5), tri);
		const double v = up ? 1.47 * d : -1.424 * d;
		return tri > 0.0 ? g * v : v;
	}

	// The sine shaper (IC20, Q9): R148 680, the JFET, R147 680; the gate at half the triangle, clamped by two diodes; less some of the
	// triangle from the trimmer network. Q9 is a "selected" 2N4339: pinch-off 1.2 V, Idss 0.8 mA assumed; trimmer at 20 k.
	void buildSine()
	{
		for (int n = 0; n <= kTable; ++n) {
			const double t = kSineSpan * n / kTable, vp = 1.2, beta = 0.8e-3 / (vp * vp), clamp = std::min(t / 2.0, 0.6);
			double lo = 0.0, hi = t / 1360.0;
			for (int j = 0; j < 50; ++j) {
				const double i = 0.5 * (lo + hi), vds = t - 1360.0 * i, vov = vp + clamp - 680.0 * i;
				const double f = vov <= 0.0 ? 0.0 : vds >= vov ? beta * vov * vov : beta * (2.0 * vov * vds - vds * vds);
				(f > i ? lo : hi) = i;
			}
			const double src = 680.0 * lo, rp = 20.0;
			const double va = (t / 22.0 + src / rp) / (1.0 / 22.0 + 1.0 / 3.3 + 1.0 / rp);
			sine_[n] = src * (1.0 + 15.0 / 6.8 + 15.0 / rp) - 15.0 * va / rp;
		}
		sineTop_ = sineAt(kTriV);
	}
	double sineAt(double v) const
	{
		const double pos = std::min(std::fabs(v), kSineSpan) * (kTable / kSineSpan);
		const int i = std::min((int)pos, kTable - 1);
		const double y = sine_[i] + (sine_[i + 1] - sine_[i]) * (pos - i);
		return v < 0.0 ? -y : y;
	}
	// Lamp E's share of the pair's tail (Q12, Q13, 220 ohm between their emitters) against Q12's base voltage.
	static constexpr double kTail = 6.1e-3;
	void buildOrder()
	{
		for (int n = 0; n <= kTable; ++n) {
			const double base = -1.2 + 2.4 * n / kTable, all = kTail * 1000.0;
			double lo = 1e-9, hi = all - 1e-9;
			for (int j = 0; j < 60; ++j) {
				const double i = 0.5 * (lo + hi);
				(0.025 * std::log(i / (all - i)) + 0.22 * (i - 0.5 * all) < base ? lo : hi) = i;
			}
			order_[n] = lo * 1e-3;
		}
	}

	// Sheet 3's five clipping cells (CA3160 on +-6 V, 100 k feedback) and the two summers: direct 240 k, cells weighted by their
	// output resistors. A cell's inverting input stays at ground until its amplifier clips (|x| > 6 R1 / 100 k), then follows.
	static constexpr double kR1[5] = {10.0, 49.9, 91.0, 30.0, 68.0};                          // k
	static constexpr double kW[5] = {-12.0, -27.777, -21.428, 17.647, 36.363};                  // 1.2 M / output resistor
	static double fold(double x)
	{
		double y = 5.0 * x;
		for (int i = 0; i < 5; ++i) {
			const double over = std::fabs(x) - 0.06 * kR1[i];
			if (over > 0.0) y += kW[i] * (100.0 / (kR1[i] + 100.0)) * std::copysign(over, x);
		}
		return y;
	}
	static double integral(double x) // of fold()
	{
		double y = 2.5 * x * x;
		for (int i = 0; i < 5; ++i) {
			const double over = std::fabs(x) - 0.06 * kR1[i];
			if (over > 0.0) y += kW[i] * (50.0 / (kR1[i] + 100.0)) * over * over;
		}
		return y;
	}
	// First-order antiderivative anti-aliasing.
	static double foldAA(Voice &s, double x)
	{
		const double F = integral(x), d = x - s.x1;
		const double y = std::fabs(d) > 1e-6 ? (F - s.F1) / d : fold(0.5 * (x + s.x1));
		s.x1 = x;
		s.F1 = F;
		return y;
	}

	static constexpr double kSineSpan = 3.2;
	double fs_ = 96000.0, lp_ = 1.0, drive_ = 1.0, hp_ = 0.999, slow_ = 1.0, rise_ = 1.0, fall_ = 1.0, mLamp_ = 0.0;
	double hm_ = 1.0, hf_ = 1.0, sineTop_ = 2.0;
	double sine_[kTable + 1] = {}, order_[kTable + 1] = {};
	int every_ = 32, count_ = 0, n_ = 1;
	Voice v_[kV];
};

} // namespace cm
