// Module 140: two envelope generators and an LFO (Service Notes p.8; docs/circuit.md).
// ADSR: 3.3 uF charged through the ATTACK pot from about 11.5 V up to the comparator's 10.2 V, discharged through DECAY down to
// SUSTAIN's voltage, and through RELEASE to ground. LFO: the triangle core's frequency from the summing currents (1 V/oct), the
// sine by D17 / D18, the delayed fade-in and the key trigger.
#pragma once

#include <cmath>

#include "fastmath.h"
#include "module.h"

namespace cm {

class Adsr140 {
public:
	static constexpr double kC = 3.3e-6, kCharge = 11.5, kPeak = 10.2, kSat = 0.04;
	static constexpr double kAttackPot = 1e6, kDecayPot = 2e6, kAttackMin = 220, kDischargeMin = 330;

	// "D" taper: 10 % of the track at mid travel (assumed)
	static double taper(double x) { return std::expm1(4.394 * std::clamp(x, 0.0, 1.0)) / std::expm1(4.394); }

	void prepare(double fs) { m_dt = 1.0 / fs; m_v = 0; m_state = kIdle; m_gate = m_trig = false; m_a = m_d = m_r = -1; }

	double tick(bool gate, bool trig, double attack, double decay, double sustain, double release)
	{
		if (attack != m_a) { m_a = attack; m_ka = coef(taper(attack) * kAttackPot + kAttackMin); }
		if (decay != m_d) { m_d = decay; m_kd = coef(taper(decay) * kDecayPot + kDischargeMin); }
		if (release != m_r) { m_r = release; m_kr = coef(taper(release) * kDecayPot + kDischargeMin); }
		if (gate && (!m_gate || (trig && !m_trig)))
			m_state = kAttack;
		if (!gate && m_state != kIdle)
			m_state = kRelease;
		m_gate = gate;
		m_trig = trig;
		switch (m_state) {
		case kAttack:
			m_v += m_ka * (kCharge - m_v);
			if (m_v >= kPeak)
				m_state = kDecay;
			break;
		case kDecay: { // Q8 only sinks: nothing charges the capacitor back up if SUSTAIN is raised
			const double s = sustain * kPeak + kSat;
			if (m_v > s)
				m_v += m_kd * (s - m_v);
			break;
		}
		case kRelease:
			m_v -= m_kr * m_v;
			if (m_v < 1e-5) {
				m_v = 0;
				m_state = kIdle;
			}
			break;
		default:
			break;
		}
		return m_v;
	}

private:
	enum State { kIdle, kAttack, kDecay, kRelease };
	double coef(double r) const { return 1 - std::exp(-m_dt / (r * kC)); }
	double m_dt = 1.0 / 96000, m_v = 0, m_a = -1, m_d = -1, m_r = -1, m_ka = 0, m_kd = 0, m_kr = 0;
	State m_state = kIdle;
	bool m_gate = false, m_trig = false;
};

class Module140 : public Module {
public:
	enum { kGate1In, kEnv1A, kEnv1B, kEnv1Inv, kGate2In, kEnv2A, kEnv2B, kEnv2Inv, kFreqCv, kLfo1, kLfo2 };
	enum {
		cSel1, cManual1, cAttack1, cDecay1, cSustain1, cRelease1,
		cSel2, cManual2, cAttack2, cDecay2, cSustain2, cRelease2,
		cRange, cFreq, cDelay, cWave, cLevel, cKeyTrig
	};
	enum { kGateTrig, kGateOnly, kExt };                  // the envelopes' selector
	enum { kSine, kTriangle, kSquare, kRampUp, kSawDown }; // WAVEFORM

	static constexpr double kThreshold = 3.25; // Q1: R2 / R3 and D3 ("3 V min")
	static constexpr double kTopHz = 30.0;     // FREQ at 10 on H (the adjustment)

	Module140()
	{
		addIn("EXT GATE 1");
		addOut("ENV-1 OUT 1");
		addOut("ENV-1 OUT 2");
		addOut("ENV-1 OUT INV");
		addIn("EXT GATE 2");
		addOut("ENV-2 OUT 1");
		addOut("ENV-2 OUT 2");
		addOut("ENV-2 OUT INV");
		addIn("FREQ CV IN");
		addOut("LFO OUT 1");
		addOut("LFO OUT 2");
		for (const char *const *n : {kNames1, kNames2}) {
			addControl(n[0], kGateTrig, 3);
			addControl(n[1], 0, 2);
			addControl(n[2], 0.1);
			addControl(n[3], 0.5);
			addControl(n[4], 0.7);
			addControl(n[5], 0.3);
		}
		addControl("FREQ RANGE", 1, 3); // 0 L, 1 M, 2 H
		addControl("FREQ", 0.5);
		addControl("DELAY", 0);
		addControl("WAVEFORM", kTriangle, 5);
		addControl("OUTPUT LEVEL", 1, 2); // 0 x1/10, 1 x1
		addControl("KYBD TRIG", 0, 2);
	}
	const char *type() const override { return "140"; }

	void prepare(double fs) override
	{
		m_fs = fs;
		for (auto &e : m_env)
			e.prepare(fs);
		m_phase = 0.25; // the triangle at 0, rising
		m_fade = 1;
		m_gate = false;
		m_cur = 1e9;
		m_sine = 0;
		m_delay = -1;
		m_c5 = 1 - std::exp(-1 / (100e3 * 47e-9 * fs)); // C5 across R85
	}

	void tick(const Bus &bus) override
	{
		static constexpr int in[2] = {kGate1In, kGate2In}, out[2] = {kEnv1A, kEnv2A}, base[2] = {cSel1, cSel2};
		for (int e = 0; e < 2; ++e) {
			const int b = base[e], sel = int(c(b));
			const bool ext = sel == kExt;
			const double g = ext ? jacks[size_t(in[e])].read(c(b + 1) > 0.5 ? kGate : 0) : bus.gate;
			const double v = m_env[e].tick(g > kThreshold, sel == kGateTrig && bus.trig > kThreshold, c(b + 2), c(b + 3), c(b + 4), c(b + 5));
			jacks[size_t(out[e])].out = jacks[size_t(out[e] + 1)].out = v;
			jacks[size_t(out[e] + 2)].out = -v;
		}

		// ---- LFO
		const bool gate = bus.gate > kThreshold;
		if (gate && !m_gate) {
			if (c(cKeyTrig) > 0.5)
				m_phase = 0.25;
			m_fade = 0;
		}
		m_gate = gate;
		const int range = int(c(cRange));
		const double iRange = range == 2 ? 15.0 / 270e3 : range == 1 ? 15.0 / 470e3 : 0.0;
		const double i = iRange + potCurrent(15.0, c(cFreq), 100e3, 390e3) + jacks[kFreqCv].read() / 100e3;
		if (std::fabs(i - m_cur) > 1e-11) {
			m_cur = i;
			const double oct = (i - 15.0 / 270e3 - 15.0 / 390e3) / 10e-6;
			m_hz = kTopHz * std::exp2(std::clamp(oct, -14.0, 8.0));
		}
		m_phase += m_hz / m_fs;
		m_phase -= std::floor(m_phase);
		const double p = m_phase;
		const double tri = p < 0.5 ? 4 * p - 1 : 3 - 4 * p; // -1 .. 1, at 0 and rising at p = 0.25
		double v = 0;
		switch (int(c(cWave))) {
		case kSine: { // IC6A: gain 11, falling to 1 above C5's corner
			const double x = shape(tri);
			m_sine += m_c5 * (x - m_sine);
			v = 5 * (x + 10 * m_sine) / 11;
			break;
		}
		case kTriangle: v = 5 * tri; break;
		case kSquare: v = (p >= 0.25 && p < 0.75) ? 10 : 0; break;
		case kRampUp: v = 10 * (p >= 0.25 ? p - 0.25 : p + 0.75); break;
		default: v = 10 - 10 * (p >= 0.25 ? p - 0.25 : p + 0.75); break;
		}
		// DELAY: C7 recharges through the pot after a key; the level follows it through Q30 (law assumed: half at "7 s" at 10)
		if (c(cDelay) != m_delay) {
			m_delay = c(cDelay);
			m_kf = m_delay <= 0.001 ? 1.0 : 1 - std::exp(-1 / (audioTaper(m_delay) * 2e6 * 4.7e-6 * m_fs));
		}
		m_fade += m_kf * (1 - m_fade);
		const double level = std::clamp((m_fade - 0.35) / 0.36, 0.0, 1.0) * (c(cLevel) > 0.5 ? 1.0 : 5.6 / 52.6);
		jacks[kLfo1].out = jacks[kLfo2].out = v * level;
	}

	double lfoHz() const { return m_hz; }

private:
	// D17 / D18 on the triangle through R82 47k / R83 3.3k, scaled to +-1 at the peaks
	static double diode(double th)
	{
		constexpr double r = 47e3 * 3.3e3 / 50.3e3, is = 2.52e-9, nvt = 1.752 * 0.025693;
		double v = std::clamp(th, -0.5, 0.5);
		for (int k = 0; k < 20; ++k) {
			const double e = fastExp(v / nvt);
			const double s = (v + r * is * (e - 1 / e) - th) / (1 + r * is * (e + 1 / e) / nvt);
			v -= std::clamp(s, -0.05, 0.05);
			if (std::fabs(s) < 1e-7)
				break;
		}
		return v;
	}
	static double shape(double tri)
	{
		constexpr double peak = 9.2 * 3.3 / 50.3; // the core's +-9.2 V (R89 / R90) at the divider
		static const double top = diode(peak);
		return diode(tri * peak) / top;
	}

	static constexpr const char *kNames1[6] = {"ENV-1 GATE", "ENV-1 MANUAL", "ENV-1 ATTACK", "ENV-1 DECAY", "ENV-1 SUSTAIN", "ENV-1 RELEASE"};
	static constexpr const char *kNames2[6] = {"ENV-2 GATE", "ENV-2 MANUAL", "ENV-2 ATTACK", "ENV-2 DECAY", "ENV-2 SUSTAIN", "ENV-2 RELEASE"};

	double m_fs = 96000, m_phase = 0.25, m_fade = 1, m_cur = 1e9, m_hz = 1, m_sine = 0, m_c5 = 1, m_delay = -1, m_kf = 1;
	bool m_gate = false;
	Adsr140 m_env[2];
};

} // namespace cm
