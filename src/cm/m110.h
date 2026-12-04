// Module 110: VCO - VCF - VCA (Service Notes p.2; docs/circuit.md). Jacks and controls carry the panel's names.
// Normals: VCO OUT -> VCF SIG IN 1; VCF -> VCA SIG IN 1; the keyboard CV bus -> VCO MOD IN 1 and VCF MOD IN 1;
// VCF MOD IN 2's jack -> VCA MOD IN 1; MANUAL -> EXT PW MOD.
#pragma once

#include <cmath>

#include "module.h"
#include "vcf110.h"
#include "vco110.h"

namespace cm {

class Module110 : public Module {
public:
	enum { kPwIn, kVcoOut, kVcfIn1, kVcfIn2, kVcaIn1, kVcaIn2, kVcaLow, kVcaHigh, kVcoMod1, kVcoMod2, kVcfMod1, kVcfMod2, kVcaMod1, kVcaMod2 };
	enum {
		cPw, cWave, cRange, cPitch, cVcfIn1, cVcfIn2, cCutoff, cRes, cVcaIn1, cVcaIn2, cGain,
		cVcoMod1, cVcoMod2, cVcfMod1, cVcfMod2, cVcaMod1, cVcaMod2
	};

	static constexpr double kC8 = 65.406;      // Hz at 8' with 0 V (1 V = 130.8 Hz, the adjustment's reference)
	static constexpr double kCutTop = 20000;   // Hz at CUTOFF's top (the adjustment's 20 kHz)
	static constexpr double kPwMax = 9.36;     // the MANUAL source: 10 % duty at the slider's top (VR11)

	Module110()
	{
		addIn("EXT PW MOD");
		addOut("VCO OUT");
		addIn("VCF SIG IN 1");
		addIn("VCF SIG IN 2");
		addIn("VCA SIG IN 1");
		addIn("VCA SIG IN 2");
		addOut("VCA OUT LOW");
		addOut("VCA OUT HIGH");
		addIn("VCO MOD IN 1");
		addIn("VCO MOD IN 2");
		addIn("VCF MOD IN 1");
		addIn("VCF MOD IN 2");
		addIn("VCA MOD IN 1");
		addIn("VCA MOD IN 2");
		addControl("PW", 0);
		addControl("WAVE", 1, 3); // 0 triangle, 1 saw, 2 pulse
		addControl("RANGE", 2, 5); // 32' 16' 8' 4' 2'
		addControl("PITCH", 0.5);
		addControl("VCF SIG 1", 0.85);
		addControl("VCF SIG 2", 0);
		addControl("CUTOFF", 0.7);
		addControl("RES", 0);
		addControl("VCA SIG 1", 0.9);
		addControl("VCA SIG 2", 0);
		addControl("INITIAL GAIN", 0);
		addControl("VCO MOD 1", 1);
		addControl("VCO MOD 2", 0);
		addControl("VCF MOD 1", 0.5);
		addControl("VCF MOD 2", 0);
		addControl("VCA MOD 1", 0);
		addControl("VCA MOD 2", 0);
	}
	const char *type() const override { return "110"; }

	void prepare(double fs) override
	{
		m_fs = fs;
		m_smooth = 1 - std::exp(-1 / (0.004 * fs));
		m_vco.reset();
		m_vcf.prepare(fs);
		m_c8 = std::exp(-2 * M_PI * 1.6 * (1.0 / fs));  // C8 10 uF into R61 / R62 and IC7A (about 1.6 Hz)
		m_c10 = std::exp(-2 * M_PI * 0.2 * (1.0 / fs)); // C10 into the VCA's input resistors
		m_c13 = 1 - std::exp(-1 / (68e3 * 10e-9 * fs)); // C13 across R119
		m_c12 = std::exp(-2 * M_PI * 0.37 * (1.0 / fs)); // C12 into R115 + R116
		m_oct = m_cutOct = 1e9;
		m_first = true;
	}

	void tick(const Bus &bus) override
	{
		if (m_first) {
			for (size_t i = 0; i < controls.size(); ++i) {
				m_s[i] = controls[i].value;
				m_a[i] = audioTaper(m_s[i]);
			}
			m_lastRes = -1;
			m_first = false;
		}
		for (size_t i = 0; i < controls.size(); ++i) {
			const double d = controls[i].value - m_s[i];
			if (controls[i].steps || d == 0)
				continue;
			m_s[i] = std::fabs(d) < 1e-5 ? controls[i].value : m_s[i] + m_smooth * d;
			m_a[i] = audioTaper(m_s[i]); // (only the A-taper sliders use it)
		}

		// ---- VCO
		const double mod = potCurrent(jacks[kVcoMod1].read(bus.cv), m_a[cVcoMod1], 100e3, 100e3) +
		                   potCurrent(jacks[kVcoMod2].read(), m_a[cVcoMod2], 100e3, 100e3);
		const double pitch = (2 * m_s[cPitch] - 1) * 15.0 / 2.2e6; // VR3 across the rails into R3
		const double oct = double(int(c(cRange)) - 2) + (mod + pitch) / 10e-6;
		if (std::fabs(oct - m_oct) > 1e-6) {
			m_oct = oct;
			m_hz = std::clamp(kC8 * std::exp2(std::clamp(oct, -20.0, 20.0)), 0.5, 30000.0);
		}
		const double hz = m_hz;
		const double pwV = jacks[kPwIn].read(kPwMax);
		const double duty = std::clamp(0.5 - potCurrent(pwV, m_s[cPw], 100e3, 220e3) * 47e3 / Vco110::kSawPk, 0.0, 1.0);
		const Vco110::Waves w = m_vco.tick(hz / m_fs, duty);
		const int wave = int(c(cWave));
		const double vco = wave == 0 ? w.tri : wave == 1 ? w.saw : w.pulse;
		jacks[kVcoOut].out = vco;

		// ---- VCF
		const double sig = potCurrent(jacks[kVcfIn1].read(vco), m_a[cVcfIn1], 100e3, 100e3) +
		                   potCurrent(jacks[kVcfIn2].read(), m_a[cVcfIn2], 100e3, 100e3);
		const double mix = coupled(sig, m_c8, m_dc8) * -27e3; // C8, IC7A
		const double iCut = potCurrent(jacks[kVcfMod1].read(bus.cv), m_s[cVcfMod1], 100e3, 100e3) +
		                    potCurrent(jacks[kVcfMod2].read(), m_s[cVcfMod2], 100e3, 100e3) + potCurrent(15.0, m_s[cCutoff], 100e3, 150e3);
		const double cutOct = iCut / 10e-6 - 10.0;
		if (std::fabs(cutOct - m_cutOct) > 1e-6) {
			m_cutOct = cutOct;
			m_cut = kCutTop * std::exp2(std::clamp(cutOct, -20.0, 4.0));
		}
		const double cut = m_cut;
		if (std::fabs(m_s[cRes] - m_lastRes) > 1e-4) {
			m_lastRes = m_s[cRes];
			m_vcf.setResonance(m_lastRes);
		}
		const double vcf = m_vcf.tick(mix, cut);

		// ---- VCA
		const double isig = potCurrent(jacks[kVcaIn1].read(vcf), m_a[cVcaIn1], 100e3, 180e3) +
		                    potCurrent(jacks[kVcaIn2].read(), m_a[cVcaIn2], 100e3, 180e3);
		const double node = coupled(isig, m_c10, m_dc10) * 560.0; // R111 on the signal side of the pair (R112 the other)
		const double norm1 = jacks[kVcfMod2].read();
		const double icv = potCurrent(jacks[kVcaMod1].read(norm1), m_s[cVcaMod1], 100e3, 100e3) +
		                   potCurrent(jacks[kVcaMod2].read(), m_s[cVcaMod2], 100e3, 100e3) + potCurrent(15.0, m_s[cGain], 100e3, 150e3);
		m_cv += m_c13 * (std::clamp(-68e3 * icv, -13.5, 13.5) - m_cv);
		// R120 / R121 and Q15 / Q16: a linear current out of R124, trimmed (VR27) to cut off at 0 V
		const double iabc = std::clamp((-0.6406 * m_cv - 0.002) / 6.8e3, 0.0, 1.6e-3);
		const double iout = iabc * fastTanh(node / (2 * Vcf110::kVt));
		const double high = 7.5 * softClip(iout * 33e3 / 7.5);
		const double ac = coupled(high, m_c12, m_dc12);
		jacks[kVcaHigh].out = ac;
		jacks[kVcaLow].out = ac * 3.9 / 42.9;
	}

	const Vcf110 &vcf() const { return m_vcf; }

private:
	static double coupled(double x, double a, double &dc) // a first-order high-pass (a coupling capacitor)
	{
		const double y = x - dc;
		dc = x - a * y;
		return y;
	}
	static double softClip(double x) // flat to 0.8, then rounds off to 1
	{
		const double a = std::fabs(x);
		if (a <= 0.8)
			return x;
		return std::copysign(0.8 + 0.2 * fastTanh((a - 0.8) / 0.2), x);
	}

	double m_fs = 96000, m_smooth = 1, m_c8 = 0, m_c10 = 0, m_c12 = 0, m_c13 = 1;
	double m_dc8 = 0, m_dc10 = 0, m_dc12 = 0, m_cv = 0, m_lastRes = -1;
	double m_s[17] = {}, m_a[17] = {};
	double m_oct = 1e9, m_hz = 0, m_cutOct = 1e9, m_cut = 0;
	bool m_first = true;
	Vco110 m_vco;
	Vcf110 m_vcf;
};

} // namespace cm
