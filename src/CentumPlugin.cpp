// SYSM-100: a modular synthesizer after the System 100M (circuit models in src/cm, cards and skin from tools/make_skin.py).
//
// The rack is a row of 24 slots, each as wide as its module (half a unit to four units); a slot's real parameters are
// s<nn>_module and s<nn>_c01..c25. The RACK tab shows 8 half-unit columns from the slot `scroll` on, above the fixed bottom row
// (output and keyboard bus: engine slot 24). The skin's controls and jacks are bound to "view" parameters (v<k>_*) that the
// plugin keeps in step with what is on screen. Cables live in the extra state. Patching: a full-page XYPad under the controls is
// the touch pad (drag a plug, or tap two jacks; hold a plug at a side to scroll), as proven in Patch Lab (spike/).
// Q-Links: q01..q16 follow the module section last tapped; numbered badges (pucks placed from here) show which is which.
#include "mpc_plugin.h"
#include "mpc_resources.h"

#include "cm/all.h"
#include "cm/rack.h"
#include "layout.h"
#include "params.h"
#include "preset_ui.h"

#include <atomic>
#include <chrono>
#include <cmath>
#include <cstdarg>
#include <cstdio>
#include <cstring>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

namespace {

constexpr int NJ = lay::kJacks, NS = lay::kSlots, NV = lay::kCols, NC = lay::kControls;
constexpr int kStripSlot = NS, kAll = NS + 1; // the bottom row sits in the engine's rack after the 24 slots
constexpr float kEdge = 30.f;                 // a plug held this close to a side scrolls the rack
constexpr int kEdgeMs = 600;
constexpr float kDragStart = 12.f;

constexpr int kPaceHz = 2000, kPaceBurst = 32, kHeldMs = 66;

thread_local int t_pushing = -1;
long long nowMs()
{
	using namespace std::chrono;
	return duration_cast<milliseconds>(steady_clock::now().time_since_epoch()).count();
}

int slotModuleParam(int s) { return prm::k_s00_module + s * prm::kSlotStride; }
int slotControlParam(int s, int c) { return slotModuleParam(s) + 1 + c; }
int viewModuleParam(int k) { return prm::k_v0_module + k * prm::kViewStride; }
int viewControlParam(int k, int c) { return viewModuleParam(k) + 1 + c; }
int viewJackParam(int k, int j) { return viewModuleParam(k) + prm::kViewJackOffset + j; }

struct Cable { int a, b, colour; }; // global jacks: slot * NJ + jack
float clampf(float v, float lo, float hi) { return v < lo ? lo : v > hi ? hi : v; }

// per module type: jack directions and control steps / defaults, from the engine
struct TypeInfo {
	std::string name;
	std::vector<bool> isOut;
	std::vector<std::string> jackNames;
	std::vector<int> steps;
	std::vector<double> defaults;
};
const std::vector<TypeInfo> &typeInfo()
{
	static const std::vector<TypeInfo> &t = *new std::vector<TypeInfo>([] { // never destroyed (see cm/all.h)
		std::vector<TypeInfo> v;
		std::vector<std::string> names = cm::moduleTypes();
		names.push_back("STRIP"); // index kStrip: the bottom row
		for (const std::string &n : names) {
			auto m = cm::makeModule(n);
			TypeInfo ti;
			ti.name = n;
			for (auto &j : m->jacks) {
				ti.isOut.push_back(j.isOutput);
				ti.jackNames.push_back(j.name);
			}
			for (auto &c : m->controls) {
				ti.steps.push_back(c.steps);
				ti.defaults.push_back(c.value);
			}
			v.push_back(ti);
		}
		return v;
	}());
	return t;
}

class Centum : public mpc::Plugin {
public:
	Centum() : mpc::Plugin(makeInfo())
	{
		for (int i = 0; i < prm::kNum; ++i) {
			const prm::Def &d = prm::kDefs[i];
			mpc::Param p;
			switch (d.kind) {
			case prm::kInt: p = mpc::intParam(d.id, d.id, 0, d.count - 1, 0); break;
			case prm::kChoice: p = mpc::choiceParam(d.id, d.id, choices(i), 0); break;
			case prm::kBool: p = mpc::boolParam(d.id, d.id, false); break;
			case prm::kFrame: p = mpc::intParam(d.id, d.id, 0, d.count - 1, 0); break;
			default: p = mpc::floatParam(d.id, d.id, 0.f, 1.f, 0.f, "", 3); break;
			}
			if (i == prm::k_out_level) p = mpc::floatParam(d.id, "Output Level", 0.f, 1.f, 0.9f, "", 3);
			if (i >= prm::k_q01 && i < prm::k_q01 + lay::kQ)
				p = mpc::floatParam(d.id, ("Q-Link " + std::to_string(i - prm::k_q01 + 1)).c_str(), 0.f, 1.f, 0.f, "", 3);
			const bool slotControl = i > prm::k_s00_module && i < prm::k_v0_module && (i - prm::k_s00_module) % prm::kSlotStride != 0;
			p.automatable = slotControl || i == prm::k_out_level;
			addParam(p);
		}
		pushed_.assign(size_t(prm::kNum), -1.f);
		want_.assign(size_t(prm::kNum), 0.f);
		dirty_ = std::vector<std::atomic<uint8_t>>(size_t(prm::kNum));
		rack_.resize(kAll);
		types_.assign(kAll, 0);
		logPath_ = mpc::detail::computePluginFolder() + "/centum.log";
		log_ = std::fopen(logPath_.c_str(), "w");
		t0_ = nowMs();
		defaultPatch();
		initPresets();
		worker_ = std::thread(&Centum::workerMain, this);
	}

	~Centum() override
	{
		quit_.store(true);
		if (worker_.joinable())
			worker_.join();
		if (log_)
			std::fclose(log_);
	}

	// ---- host side --------------------------------------------------------------------------------------------------------
	void parameterChanged(int index, float) override
	{
		if (t_pushing == index || index < 0 || index >= prm::kNum)
			return;
		if (index == prm::k_status) { // nothing writes it but a state being loaded (it is the first parameter in one):
			if (std::fabs(values_[size_t(index)]->load() - pushed_[size_t(index)]) > 1e-6f) // (not a host echoing our own)
				loadingSince_.store(nowMs()); // hold off until the whole state is in (loadExtraState, its last part)
			return;
		}
		if (index == prm::k_prev || index == prm::k_next) { // counted here: a tap can be over before the worker looks
			if (getBool(index)) (index == prm::k_prev ? prevTaps_ : nextTaps_).fetch_add(1);
			return;
		}
		if (index >= prm::k_pr_prev && index < prm::k_pr_prev + kTaps) { // the preset buttons and keys: counted, like the arrows
			if (getBool(index)) taps_[index - prm::k_pr_prev].fetch_add(1);
			return;
		}
		if (index == prm::k_clear) { // counted too: the button lets go the moment it is touched
			if (getBool(index)) clearTaps_.fetch_add(1);
			return;
		}
		if (index == prm::k_tcx || index == prm::k_tcy) {
			touchSeq_.fetch_add(1);
			return;
		}
		dirty_[size_t(index)].store(1);
		anyDirty_.store(true);
	}

	bool formatValue(int index, float plain, std::string &out) override
	{
		if (index >= prm::k_q01 && index < prm::k_q01 + lay::kQ) {
			const int t = qType_[index - prm::k_q01].load(), c = qCtl_[index - prm::k_q01].load();
			if (t <= 0 || c < 0) { out = "-"; return true; }
			const lay::Ctl &ctl = lay::kType[t - 1].controls[c];
			const int steps = typeInfo()[size_t(t - 1)].steps[size_t(c)];
			if (steps > 1) {
				std::string all = ctl.steps;
				int v = int(engineValue(steps, plain));
				size_t at = 0;
				while (v-- > 0 && at != std::string::npos) { at = all.find('|', at); if (at != std::string::npos) ++at; }
				out = at == std::string::npos ? "?" : all.substr(at, all.find('|', at) - at);
			} else {
				char b[16];
				std::snprintf(b, sizeof b, "%.1f", double(plain) * 10);
				out = b;
			}
			return true;
		}
		if (index == prm::k_kb_name || index == prm::k_pr_info || (index >= prm::k_pr_row0 && index < prm::k_pr_row0 + cm::PresetUi::kRows)) {
			out = presets_.text(index == prm::k_kb_name ? cm::PresetUi::kName : index == prm::k_pr_info ? cm::PresetUi::kInfo : index - prm::k_pr_row0);
			return true;
		}
		if (index == prm::k_status) {
			std::lock_guard<std::mutex> l(statusMu_);
			out = status_;
			return true;
		}
		return false;
	}

	void saveExtraState(std::vector<uint8_t> &out) override
	{
		std::lock_guard<std::mutex> l(patchMu_);
		std::string s = "centum1;f" + std::to_string(focusSlot_) + "," + std::to_string(focusBank_) + ";";
		for (const Cable &c : havePending_ ? pending_ : cables_)
			s += std::to_string(c.a) + "," + std::to_string(c.b) + "," + std::to_string(c.colour) + ";";
		out.assign(s.begin(), s.end());
	}

	void loadExtraState(const uint8_t *data, size_t size) override
	{
		std::string s(reinterpret_cast<const char *>(data), size);
		if (s.compare(0, 8, "centum1;") != 0)
			return;
		std::vector<Cable> v;
		size_t at = 8;
		while (at < s.size()) {
			const size_t end = s.find(';', at);
			if (end == std::string::npos) break;
			Cable c{};
			int fs = 0, fb = 0;
			if (std::sscanf(s.c_str() + at, "f%d,%d", &fs, &fb) == 2) {
				if (fs >= -1 && fs < NS && fb >= 0 && fb < lay::kBanks) { loadFocus_.store(fs); loadBank_.store(fb); }
			} else if (std::sscanf(s.c_str() + at, "%d,%d,%d", &c.a, &c.b, &c.colour) == 3 && c.a >= 0 && c.a < kAll * NJ && c.b >= 0 &&
			    c.b < kAll * NJ && c.colour >= 0 && c.colour < lay::kColours)
				v.push_back(c);
			at = end + 1;
		}
		{
			std::lock_guard<std::mutex> l(patchMu_);
			pending_ = v; // put in once every slot has its module (a module change pulls the slot's cables)
			havePending_ = true;
		}
		// what the screen and the Q-Links held is rebuilt from the slots, never applied to them
		for (int i = prm::k_v0_module; i < prm::k_v0_module + NV * prm::kViewStride; ++i) dirty_[size_t(i)].store(0);
		for (int i = 0; i < lay::kQ; ++i) dirty_[size_t(prm::k_q01 + i)].store(0);
		for (int i : {int(prm::k_ui_open), int(prm::k_focus_req), int(prm::k_clear)}) dirty_[size_t(i)].store(0);
		for (int i = prm::k_kb_open; i < prm::k_kb_k00 + cm::PresetUi::kKeys; ++i) dirty_[size_t(i)].store(0);
		for (int i = 0; i < kTaps; ++i) taps_[i].store(0);
		closeKeyboard_.store(true);
		std::fill(pushed_.begin(), pushed_.end(), -1.f);
		resync_.store(true);
		anyDirty_.store(true);
		loadingSince_.store(0);
	}

	void prepare(double sampleRate, int) override
	{
		std::lock_guard<std::mutex> l(rackMu_);
		sr_ = sampleRate;
		rack_.prepare(sampleRate);
	}

	void process(mpc::ProcessContext &ctx) override
	{
		float *l = ctx.outputs[0], *r = ctx.numOutputs > 1 ? ctx.outputs[1] : ctx.outputs[0];
		std::unique_lock<std::mutex> lock(rackMu_, std::try_to_lock);
		if (!lock.owns_lock()) { // the patch is being changed: a moment of silence
			std::memset(l, 0, sizeof(float) * size_t(ctx.numFrames));
			if (r != l) std::memset(r, 0, sizeof(float) * size_t(ctx.numFrames));
			return;
		}
		int at = 0;
		for (int e = 0; e <= ctx.numMidiEvents; ++e) {
			const int until = e < ctx.numMidiEvents ? std::clamp(ctx.midi[e].sampleOffset, at, ctx.numFrames) : ctx.numFrames;
			if (until > at)
				rack_.process(l + at, r + at, until - at);
			at = until;
			if (e < ctx.numMidiEvents)
				midi(ctx.midi[e]);
		}
		if (auto *out = dynamic_cast<cm::OutputModule *>(rack_.get(kStripSlot)))
			if (out->limit > 0.5) limitSeen_.store(true);
		blocks_.fetch_add(1, std::memory_order_relaxed);
		for (int s = 0; s < NS; ++s) { // the panel lamps, for the worker
			const cm::Module *m = rack_.get(s);
			lamps_[s].store(m ? m->lamps() : 0u, std::memory_order_relaxed);
		}
		if (namesDirty_.exchange(false))
			requestDisplayUpdate(); // the Q-Links' names changed
	}

private:
	static mpc::PluginInfo makeInfo()
	{
		mpc::PluginInfo info;
		info.name = "SYSM-100";
		info.vendor = "sd88me";
		info.uniqueId = MPC_FOURCC('C', 'n', 'M', '1');
		info.version = 1;
		info.isInstrument = true;
		info.numInputs = 0;
		info.numOutputs = 2;
		return info;
	}
	static std::vector<std::string> choices(int i)
	{
		const std::string id = prm::kDefs[i].id;
		if (id == "patching") return {"Both", "Drag", "Tap"};
		if (id == "cables") return {"Tails", "Full"};
		if (id == "scroll") { std::vector<std::string> v; for (int c = 0; c < NS; ++c) v.push_back("Slot " + std::to_string(c + 1)); return v; }
		if (id == "drag_col") return {"Off", "Red", "Yellow", "Blue", "Green"};
		if (id == "quality") return {"Eco", "HQ"};
		std::vector<std::string> v = {"Empty"};
		for (const std::string &t : cm::moduleTypes()) v.push_back(t);
		if (id[0] == 'v') v.push_back("Covered");   // a view position under a wider card
		return v;
	}

	void midi(const mpc::MidiEvent &e)
	{
		const int st = e.data[0] & 0xF0;
		for (int s = 0; s < NS; ++s) {
			auto *k = dynamic_cast<cm::MidiCv *>(rack_.get(s));
			if (!k) continue;
			if (st == 0x90) k->noteOn(e.data[1], e.data[2]);
			else if (st == 0x80) k->noteOff(e.data[1]);
			else if (st == 0xE0) k->pitchBend(((e.data[2] << 7 | e.data[1]) - 8192) / 8192.0);
			else if (st == 0xB0 && e.data[1] == 1) k->modWheel(e.data[2] / 127.0);
			else if (st == 0xB0 && (e.data[1] == 123 || e.data[1] == 120)) k->allOff();
		}
	}

	// ---- logging, status, telling the host ----------------------------------------------------------------------------------
	void logf(const char *fmt, ...)
	{
		if (!log_) return;
		char buf[512];
		va_list ap;
		va_start(ap, fmt);
		std::vsnprintf(buf, sizeof buf, fmt, ap);
		va_end(ap);
		std::fprintf(log_, "%8lld %s\n", nowMs() - t0_, buf);
		if (++logLines_ > 100000) { std::fclose(log_); log_ = nullptr; }
	}
	void setStatus(const std::string &s)
	{
		std::lock_guard<std::mutex> l(statusMu_);
		if (s != status_) { status_ = s; statusDirty_ = true; }
	}
	void pushValue(int i, float plain)
	{
		const float n = param(i).toNormalised(plain);
		if (pushed_[size_t(i)] == n) return;
		pushed_[size_t(i)] = n;
		values_[size_t(i)]->store(n, std::memory_order_relaxed);
		t_pushing = i;
		notifyHostParameterChanged(i);
		t_pushing = -1;
		++pushes_;
	}
	void setQuiet(int i, float plain) // before the host is attached (the constructor)
	{
		values_[size_t(i)]->store(param(i).toNormalised(plain), std::memory_order_relaxed);
	}

	// ---- the patch ----------------------------------------------------------------------------------------------------------
	int typeOf(int slot) const { return types_[size_t(slot)]; } // 0 = empty, else index + 1
	const TypeInfo *info(int slot) const { const int t = typeOf(slot); return t ? &typeInfo()[size_t(t - 1)] : nullptr; }
	bool jackExists(int g) const { const TypeInfo *ti = info(g / NJ); return ti && g % NJ < int(ti->isOut.size()); }
	bool isOutput(int g) const { return jackExists(g) && info(g / NJ)->isOut[size_t(g % NJ)]; }
	int halves(int slot) const { const int t = typeOf(slot); return t ? lay::kType[t - 1].halves : 2; } // an empty slot: one unit
	int halfAt(int slot) const { int x = 0; for (int s = 0; s < slot; ++s) x += halves(s); return x; }
	float slotX(int slot) const { return float(halfAt(slot) - halfAt(first_)) * lay::kColW; } // on screen: may be off either side
	bool onScreen(int slot) const { const float x = slotX(slot); return x < lay::kPageW && x + float(halves(slot)) * lay::kColW > 0.f; }
	float jx(int g) const
	{
		const int s = g / NJ;
		return (s == kStripSlot ? 0.f : slotX(s)) + lay::kType[typeOf(s) - 1].jacks[g % NJ].x;
	}
	float jy(int g) const { return (g / NJ == kStripSlot ? lay::kStripY : 0.f) + lay::kType[typeOf(g / NJ) - 1].jacks[g % NJ].y; }
	bool shown(int g) const { return jackExists(g) && jx(g) >= 0.f && jx(g) <= lay::kPageW; }
	std::string jackName(int g) const
	{
		if (!jackExists(g)) return "-";
		const std::string where = shown(g) ? "" : jx(g) < 0.f ? " (to the left)" : " (to the right)";
		return (g / NJ == kStripSlot ? std::string("ROW") : info(g / NJ)->name) + " " + info(g / NJ)->jackNames[size_t(g % NJ)] + where;
	}

	// which slot starts in each column (-1: under a wider card; -2: past the rack's end)
	void layColumns()
	{
		int k = 0;
		for (int s = first_; s < NS && k < NV; ++s) {
			colSlot_[k++] = s;
			for (int w = halves(s) - 1; w > 0 && k < NV; --w) colSlot_[k++] = -1;
		}
		while (k < NV) { colSlot_[k++] = -2; if (k < NV) colSlot_[k++] = -1; }
	}
	int columnOf(int slot) const { for (int k = 0; k < NV; ++k) if (colSlot_[k] == slot) return k; return -1; }
	int lastUsed() const { for (int s = NS - 1; s >= 0; --s) if (typeOf(s)) return s; return -1; }

	void rebuildRack()
	{
		std::vector<cm::Cable> v;
		{
			std::lock_guard<std::mutex> l(patchMu_);
			for (const Cable &c : cables_)
				if (jackExists(c.a) && jackExists(c.b))
					v.push_back({{c.a / NJ, c.a % NJ}, {c.b / NJ, c.b % NJ}});
		}
		std::lock_guard<std::mutex> l(rackMu_);
		rack_.setCables(v);
	}

	// engine control from a 0..1 parameter value
	static double engineValue(int steps, float v) { return steps > 1 ? std::round(double(v) * (steps - 1)) : double(v); }
	static float paramValue(int steps, double e) { return steps > 1 ? float(e / (steps - 1)) : float(e); }

	bool isButton(int s, int c) const { const int t = typeOf(s); return t && lay::kType[t - 1].controls[c].kind == lay::kButton; }
	void applyControl(int s, int c, float v)
	{
		const TypeInfo *ti = info(s);
		if (!ti || c >= int(ti->steps.size())) return;
		cm::Module *m = rack_.get(s); // (a held button's strip gives any value above 0 while the finger is on it)
		if (m) m->controls[size_t(c)].value = isButton(s, c) ? (v > 0.001f ? 1.0 : 0.0) : engineValue(ti->steps[size_t(c)], v); // a double: read by the audio thread as it is
	}

	// put a module type (0 = empty) into slot s; fromUser: give it its default settings (else keep the slot's parameter values)
	void setSlotModule(int s, int type, bool fromUser)
	{
		if (type == typeOf(s)) return;
		std::unique_ptr<cm::Module> m;
		if (type > 0) {
			m = cm::makeModule(typeInfo()[size_t(type - 1)].name);
			m->prepare(rack_.rate());
			if (auto *n = dynamic_cast<cm::Module150 *>(m.get())) n->seed(0x9E3779B9u + uint32_t(s) * 7919u);
		}
		{
			std::lock_guard<std::mutex> l(patchMu_);
			int removed = 0;
			for (size_t i = cables_.size(); i-- > 0;)
				if (cables_[i].a / NJ == s || cables_[i].b / NJ == s) { cables_.erase(cables_.begin() + long(i)); ++removed; }
			if (removed) logf("slot %d: %d cables pulled", s, removed);
			sel_ = -1;
			far_.clear();
		}
		std::unique_ptr<cm::Module> old;
		{
			std::lock_guard<std::mutex> l(rackMu_);
			types_[size_t(s)] = type;
			old = rack_.setModule(s, std::move(m));
		}
		old.reset();
		pushValue(slotModuleParam(s), float(type));
		if (type > 0) {
			const TypeInfo &ti = typeInfo()[size_t(type - 1)];
			for (int c = 0; c < int(ti.steps.size()); ++c) {
				if (fromUser) pushValue(slotControlParam(s, c), paramValue(ti.steps[size_t(c)], ti.defaults[size_t(c)]));
				applyControl(s, c, get(slotControlParam(s, c)));
			}
		}
		rebuildRack();
		logf("slot %d: %s", s + 1, type ? typeInfo()[size_t(type - 1)].name.c_str() : "empty");
		if (fromUser && type) setFocus(s, 0);
		else if (s == focusSlot_) setFocus(s, 0);
		syncAll();
	}

	void defaultPatch() // a playable voice: MIDI-CV, the 110 and the 140, out through the bottom row
	{
		const char *order[4] = {"MIDI-CV", "110", "140S", "STRIP"};
		const int at[4] = {0, 1, 2, kStripSlot};
		for (int n = 0; n < 4; ++n) {
			const int s = at[n];
			int t = 0;
			for (size_t i = 0; i < typeInfo().size(); ++i)
				if (typeInfo()[i].name == order[n]) t = int(i) + 1;
			auto m = cm::makeModule(order[n]);
			m->prepare(rack_.rate());
			const TypeInfo &ti = typeInfo()[size_t(t - 1)];
			if (s != kStripSlot) {
				setQuiet(slotModuleParam(s), float(t));
				for (int c = 0; c < int(ti.steps.size()); ++c)
					setQuiet(slotControlParam(s, c), paramValue(ti.steps[size_t(c)], ti.defaults[size_t(c)]));
			}
			types_[size_t(s)] = t;
			rack_.setModule(s, std::move(m));
		}
		auto set = [&](int s, const char *name, double v) {
			cm::Module *m = rack_.get(s);
			const int c = m->control(name);
			setQuiet(slotControlParam(s, c), paramValue(m->controls[size_t(c)].steps, v));
		};
		const int v110 = at[1], v140 = at[2];
		set(v110, "CUTOFF", 0.45); set(v110, "RES", 0.35); set(v110, "VCF MOD 2", 0.45); set(v110, "VCA MOD 1", 0.9);
		set(v140, "ENV-1 ATTACK", 0.0); set(v140, "ENV-1 DECAY", 0.45); set(v140, "ENV-1 SUSTAIN", 0.4); set(v140, "ENV-1 RELEASE", 0.35);
		for (int n = 0; n < 3; ++n)
			for (int c = 0; c < int(info(at[n])->steps.size()); ++c)
				applyControl(at[n], c, get(slotControlParam(at[n], c)));
		applyControl(kStripSlot, 0, get(prm::k_out_level));
		auto jack = [&](int s, const char *name) { return s * NJ + rack_.get(s)->jack(name); };
		cables_ = {{jack(v140, "ENV-1 OUT 1"), jack(v110, "VCF MOD IN 2"), 0}, {jack(v110, "VCA OUT HIGH"), jack(kStripSlot, "MONO"), 1}};
		nextColour_ = 2;
		focusSlot_ = v110;
		focusBank_ = 1; // the filter
		layColumns();
		rebuildRack();
	}

	// ---- what is on screen ------------------------------------------------------------------------------------------------
	void syncView(int k)
	{
		const int s = colSlot_[k];
		if (s == -1) {   // under a wider card: this column draws nothing
			pushValue(viewModuleParam(k), float(lay::kCovered));
			return;
		}
		pushValue(viewModuleParam(k), float(s < 0 ? 0 : typeOf(s)));
		for (int c = 0; c < NC; ++c)
			pushValue(viewControlParam(k, c), s < 0 ? 0.f : get(slotControlParam(s, c)));
	}
	void syncAll() // the columns, the rack bar, the badges, and (soon) jacks and cables
	{
		layColumns();
		for (int i = 0; i < lay::kColours * lay::kChunks; ++i) pushValue(prm::k_pv00 + i, 0.f);
		for (int k = 0; k < NV; ++k) syncView(k);
		for (int s = 0; s < NS; ++s) pushValue(prm::k_w00 + s, float(typeOf(s) * 2 + (onScreen(s) ? 1 : 0)));
		updateBadges();
		framesDirty_ = chainsDirty_ = heldDirty_ = true;
	}
	void scrollTo(int s)
	{
		first_ = std::clamp(s, 0, NS - 1);
		pushValue(prm::k_scroll, float(first_));
		syncAll();
		logf("scroll to slot %d", first_ + 1);
	}
	void step(int by)
	{
		if (by > 0 && first_ > lastUsed()) return; // nothing further along but empty case
		scrollTo(first_ + by);
	}

	// ---- Q-Links ------------------------------------------------------------------------------------------------------------
	const lay::Bank *bank() const
	{
		if (focusSlot_ < 0 || !typeOf(focusSlot_)) return nullptr;
		const lay::Type &t = lay::kType[typeOf(focusSlot_) - 1];
		return focusBank_ < t.numBanks ? &t.banks[focusBank_] : nullptr;
	}
	void setFocus(int s, int b)
	{
		focusSlot_ = s;
		focusBank_ = b;
		const lay::Bank *bk = bank();
		for (int i = 0; i < lay::kQ; ++i) {
			const bool used = bk && i < bk->n && bk->ctl[i] >= 0;
			const int t = used ? typeOf(s) : 0, c = used ? bk->ctl[i] : -1;
			qType_[i].store(t);
			qCtl_[i].store(c);
			const std::string name = used ? std::string(lay::kType[t - 1].controls[c].name) : "Q-Link " + std::to_string(i + 1);
			const_cast<mpc::Param &>(param(prm::k_q01 + i)).name = name; // (15 characters at most: no reallocation)
			pushed_[size_t(prm::k_q01 + i)] = -1.f;
			pushValue(prm::k_q01 + i, used ? get(slotControlParam(s, c)) : 0.f);
		}
		namesDirty_.store(true);
		if (bk) logf("q-links: slot %d %s", s + 1, bk->title);
		updateBadges();
	}
	void place(int puck, float px, float py)
	{
		float vx, vy;
		toValue(px, py, vx, vy);
		pushValue(puck, vx);
		pushValue(puck + 1, vy);
	}
	void updateBadges()
	{
		const lay::Bank *bk = bank();
		const float x = bk ? slotX(focusSlot_) : 0.f;
		const bool here = bk && x + bk->x1 > 20.f && x + bk->x0 < lay::kPageW - 20.f;
		for (int i = 0; i < lay::kQ; ++i) {
			bool on = here && i < bk->n && bk->ctl[i] >= 0;
			if (on) {
				const lay::Pt &p = lay::kType[typeOf(focusSlot_) - 1].controls[bk->ctl[i]].badge;
				on = x + p.x > 4.f && x + p.x < lay::kPageW - 4.f;
				if (on) place(prm::k_bg00x + 2 * i, x + p.x, p.y);
			}
			pushValue(prm::k_bv00 + i, on ? 1.f : 0.f);
		}
		if (here) {
			const float x0 = clampf(x + bk->x0 + 14.f, 14.f, lay::kPageW - 14.f), x1 = clampf(x + bk->x1 - 14.f, 14.f, lay::kPageW - 14.f);
			const float y0 = 62.f, y1 = lay::kCardH - 14.f;
			for (int n = 0; n < 4; ++n) place(prm::k_cn0x + 2 * n, n & 1 ? x1 : x0, n & 2 ? y1 : y0);
		}
		pushValue(prm::k_cnv, here ? 1.f : 0.f);
	}
	// a slot's control moved: its parameter, the engine, the screen and the Q-Link on it (but not the one it came from)
	void setControl(int s, int c, float v, int from)
	{
		const TypeInfo *ti = info(s);
		if (!ti || c >= int(ti->steps.size())) return;
		const int steps = ti->steps[size_t(c)];
		const bool held = isButton(s, c);
		const float snapped = held ? (v > 0.001f ? 1.f : 0.f) : steps > 1 ? paramValue(steps, engineValue(steps, v)) : v;
		applyControl(s, c, v);
		const int k = columnOf(s);
		if (from != slotControlParam(s, c)) pushValue(slotControlParam(s, c), snapped); // also tells the host (automation)
		if (k >= 0) {
			const int vp = viewControlParam(k, c);
			if (vp != from) pushValue(vp, snapped);
			else if (snapped != v && !held) { pushed_[size_t(vp)] = -1.f; pushValue(vp, snapped); } // stepped: snap to its detent
		}
		const lay::Bank *bk = s == focusSlot_ ? bank() : nullptr;
		for (int i = 0; bk && i < bk->n; ++i)
			if (bk->ctl[i] == c && prm::k_q01 + i != from) pushValue(prm::k_q01 + i, snapped); // (a Q-Link keeps its own travel)
	}

	// ---- gestures (as Patch Lab) -------------------------------------------------------------------------------------------
	struct Gesture {
		bool active = false, lifted = false, pickedUp = false;
		float x = 0, y = 0, downX = 0, downY = 0;
		long long downMs = 0, edgeSince = 0;
		int startJack = -1, fixedJack = -1, colour = 0, hover = -1, moves = 0;
	};
	int nearestJack(float px, float py, float r) const
	{
		int best = -1;
		float bd = r * r;
		for (int s = 0; s < kAll; ++s) {
			const TypeInfo *ti = info(s);
			if (!ti || (s != kStripSlot && !onScreen(s))) continue;
			for (int j = 0; j < int(ti->isOut.size()); ++j) {
				const int g = s * NJ + j;
				if (!shown(g)) continue;
				const float dx = jx(g) - px, dy = jy(g) - py, d = dx * dx + dy * dy;
				if (d < bd) { bd = d; best = g; }
			}
		}
		return best;
	}
	static void toPixel(float x, float y, float &px, float &py) { px = x * lay::kPageW; py = (1.f - y) * lay::kPageH; }
	static void toValue(float px, float py, float &x, float &y)
	{
		x = std::clamp(px / lay::kPageW, 0.f, 1.f);
		y = 1.f - std::clamp(py / lay::kPageH, 0.f, 1.f);
	}
	bool allowed(int a, int b) const { return a != b && !(isOutput(a) && isOutput(b)); } // output to output is refused

	void begin(float px, float py)
	{
		g_ = Gesture{};
		g_.active = true;
		g_.x = g_.downX = px;
		g_.y = g_.downY = py;
		g_.downMs = nowMs();
		g_.startJack = nearestJack(px, py, lay::kHitR);
	}
	void lift()
	{
		const int j = g_.startJack;
		std::lock_guard<std::mutex> l(patchMu_);
		int last = -1;
		for (int c = int(cables_.size()) - 1; c >= 0; --c)
			if (cables_[size_t(c)].a == j || cables_[size_t(c)].b == j) { last = c; break; }
		if (last >= 0) {
			const Cable c = cables_[size_t(last)];
			cables_.erase(cables_.begin() + last);
			g_.fixedJack = c.a == j ? c.b : c.a;
			g_.colour = c.colour;
			g_.pickedUp = true;
			cablesDirty_.store(true);
		} else {
			g_.fixedJack = j;
			g_.colour = nextColour_;
			nextColour_ = (nextColour_ + 1) % lay::kColours;
		}
		g_.lifted = true;
		sel_ = -1;
		far_.clear();
	}
	void dragTo(float px, float py)
	{
		float qx = px, qy = py;
		g_.hover = nearestJack(qx, qy, lay::kHitR * 1.3f);
		if (g_.hover >= 0 && g_.lifted && !allowed(g_.fixedJack, g_.hover)) g_.hover = -1;
		if (g_.hover >= 0) { qx = jx(g_.hover); qy = jy(g_.hover); }
		if (g_.lifted) {
			float vx, vy;
			toValue(qx, qy, vx, vy);
			pushValue(prm::k_drag_x, vx);
			pushValue(prm::k_drag_y, vy);
			pushValue(prm::k_drag_col, float(g_.colour + 1));
			plugX_ = qx;
			plugY_ = qy;
			framesDirty_ = heldDirty_ = true;
		}
		edgeTick();
	}
	void edgeTick() // a plug held at a side: the rack scrolls, a module at a time
	{
		if (!g_.active || !(g_.lifted || sel_ >= 0)) return;
		const bool atEdge = g_.hover < 0 && g_.y < lay::kCardH && (g_.x < kEdge || g_.x > lay::kPageW - kEdge);
		if (!atEdge) { g_.edgeSince = 0; return; }
		const long long now = nowMs();
		if (!g_.edgeSince) g_.edgeSince = now;
		else if (now - g_.edgeSince >= kEdgeMs) {
			g_.edgeSince = now;
			step(g_.x < kEdge ? -1 : 1);
		}
	}
	void move(float px, float py)
	{
		g_.x = px;
		g_.y = py;
		++g_.moves;
		const float dx = px - g_.downX, dy = py - g_.downY;
		if (!g_.lifted && getInt(prm::k_patching) != 2 && g_.startJack >= 0 && dx * dx + dy * dy > kDragStart * kDragStart) lift();
		if (g_.lifted || sel_ >= 0) dragTo(px, py);
	}
	void connect(int a, int b, int colour) // patchMu_ held
	{
		cables_.push_back({a, b, colour});
		cablesDirty_.store(true);
		logf("cable %s -> %s", jackName(a).c_str(), jackName(b).c_str());
	}
	void tap(int j)
	{
		std::lock_guard<std::mutex> l(patchMu_);
		far_.clear();
		if (j < 0) { sel_ = -1; return; }
		if (sel_ < 0) {
			sel_ = j;
			for (const Cable &c : cables_)
				if (c.a == j || c.b == j) far_.push_back(c.a == j ? c.b : c.a);
			return;
		}
		if (sel_ == j) { sel_ = -1; return; }
		if (allowed(sel_, j)) {
			connect(sel_, j, nextColour_);
			nextColour_ = (nextColour_ + 1) % lay::kColours;
		}
		sel_ = -1;
	}
	void release()
	{
		if (g_.lifted) {
			std::lock_guard<std::mutex> l(patchMu_);
			if (g_.hover >= 0) connect(g_.fixedJack, g_.hover, g_.colour);
			pushValue(prm::k_drag_col, 0.f);
		} else {
			const float dx = g_.x - g_.downX, dy = g_.y - g_.downY;
			if (dx * dx + dy * dy <= kDragStart * kDragStart && getInt(prm::k_patching) != 1) tap(g_.startJack);
		}
		g_ = Gesture{};
		framesDirty_ = heldDirty_ = true;
	}
	void onTouch()
	{
		const float rx = get(prm::k_tcx), ry = get(prm::k_tcy);
		if (rx == 0.f && ry == 0.f) { if (g_.active) release(); return; }
		if (rx == 0.f || ry == 0.f) return;
		float px, py;
		toPixel(rx, ry, px, py);
		if (g_.active) {
			const float dx = px - g_.x, dy = py - g_.y;
			if (dx * dx + dy * dy > 220.f * 220.f) { release(); begin(px, py); }
			else move(px, py);
		} else begin(px, py);
	}

	// ---- jack frames and cables (as Patch Lab) -------------------------------------------------------------------------
	static int dirIndex(float dx, float dy)
	{
		if (dx == 0.f && dy == 0.f) return lay::kDirs / 4;
		const int k = int(std::lround(std::atan2(dy, dx) / (2.f * 3.14159265f / float(lay::kDirs))));
		return ((k % lay::kDirs) + lay::kDirs) % lay::kDirs;
	}
	int dirTo(int j, int o) const { return dirIndex(jx(o) - jx(j), jy(o) - jy(j)); }
	void updateFrames()
	{
		std::vector<int> frame(size_t(kAll * NJ), 0), count(size_t(kAll * NJ), 0);
		{
			std::lock_guard<std::mutex> l(patchMu_);
			for (size_t n = 0; n < cables_.size(); ++n) {
				const Cable &c = cables_[n];
				if (!jackExists(c.a) || !jackExists(c.b)) continue;
				const bool plain = n < chained_.size() && chained_[n];
				for (int e = 0; e < 2; ++e) {
					const int j = e ? c.b : c.a, o = e ? c.a : c.b;
					if (++count[size_t(j)] == 1) frame[size_t(j)] = plain ? lay::kFrPlain + c.colour : lay::kFrSingle + c.colour * lay::kDirs + dirTo(j, o);
					else frame[size_t(j)] = (plain ? lay::kFrStackPlain : lay::kFrStack) + c.colour;
				}
			}
			if (g_.lifted && g_.fixedJack >= 0) {
				const int j = g_.fixedJack;
				frame[size_t(j)] = (++count[size_t(j)] == 1 ? lay::kFrPlain : lay::kFrStackPlain) + g_.colour;
				if (g_.hover >= 0) frame[size_t(g_.hover)] = count[size_t(g_.hover)] ? lay::kFrStackPlain + g_.colour : lay::kFrHover;
			}
			for (int o : far_) frame[size_t(o)] = lay::kFrHover;
			if (sel_ >= 0) frame[size_t(sel_)] = lay::kFrSel;
		}
		for (int k = 0; k < NV; ++k) {
			if (colSlot_[k] == -1) continue;
			for (int j = 0; j < NJ; ++j)
				pushValue(viewJackParam(k, j), colSlot_[k] < 0 ? 0.f : float(frame[size_t(colSlot_[k] * NJ + j)]));
		}
		for (int j = 0; j < lay::kStripJacks; ++j)
			pushValue(prm::k_x_j01 + j, float(frame[size_t(kStripSlot * NJ + j)]));
	}

	struct Curve {
		static constexpr int kSeg = 32;
		float x0, y0, cx, cy, x1, y1, at[kSeg + 1];
		Curve(float ax, float ay, float bx, float by) : x0(ax), y0(ay), x1(bx), y1(by)
		{
			const float d = std::hypot(bx - ax, by - ay);
			cx = (ax + bx) * 0.5f;
			cy = (ay + by) * 0.5f + 0.28f * d + 24.f;
			const bool aRow = ay > lay::kStripY, bRow = by > lay::kStripY;
			if (aRow && bRow) { // from jack to jack along the row: a loop up over it
				cy = std::min(ay, by) - (0.3f * d + 40.f);
			} else if (aRow || bRow) { // into the row from above, clear of what is in it
				const float rx = aRow ? ax : bx, ox = aRow ? bx : ax, oy = aRow ? by : ay;
				cx = rx + (ox - rx) * 0.12f;
				cy = std::min(lay::kStripY - 20.f, std::max(oy + 40.f, lay::kStripY - 110.f));
			}
			at[0] = 0.f;
			float lx = ax, ly = ay;
			for (int i = 1; i <= kSeg; ++i) {
				float x, y;
				point(float(i) / kSeg, x, y);
				at[i] = at[i - 1] + std::hypot(x - lx, y - ly);
				lx = x; ly = y;
			}
		}
		void point(float t, float &x, float &y) const
		{
			const float u = 1.f - t;
			x = u * u * x0 + 2 * u * t * cx + t * t * x1;
			y = std::fmin(lay::kPageH - 5.f, u * u * y0 + 2 * u * t * cy + t * t * y1);
		}
		float length() const { return at[kSeg]; }
		void along(float s, float &x, float &y) const
		{
			int i = 1;
			while (i < kSeg && at[i] < s) ++i;
			const float seg = at[i] - at[i - 1];
			point((float(i - 1) + (seg > 0.f ? std::clamp((s - at[i - 1]) / seg, 0.f, 1.f) : 0.f)) / kSeg, x, y);
		}
	};
	bool curveFor(int a, int b, std::vector<Curve> &out) const
	{
		const bool sa = shown(a), sb = shown(b);
		if (!sa && !sb) return false;
		const int j = sa ? a : b, o = sa ? b : a;
		if (sa && sb) out.emplace_back(jx(j), jy(j), jx(o), jy(o));
		else out.emplace_back(jx(j), jy(j), jx(o) < 0.f ? 6.f : lay::kPageW - 6.f, std::fmin(lay::kCardH - 40.f, jy(j) + 90.f));
		return true;
	}
	void setPuck(int base, int colour, int count, int i, float px, float py, bool now)
	{
		float vx, vy;
		toValue(px, py, vx, vy);
		const int ix = base + 2 * (colour * count + i);
		if (now) { pushValue(ix, vx); pushValue(ix + 1, vy); }
		else { want_[size_t(ix)] = vx; want_[size_t(ix + 1)] = vy; }
	}
	void updatePatchView() // full cables on screen: the skin puts them over the controls
	{
		pushValue(prm::k_pview, getInt(prm::k_cables) == 1 || getBool(prm::k_map) || g_.lifted ? 1.f : 0.f);
	}
	void layoutChains()
	{
		updatePatchView();
		const bool on = getInt(prm::k_cables) == 1 || getBool(prm::k_map);
		std::lock_guard<std::mutex> l(patchMu_);
		chained_.assign(cables_.size(), false);
		for (int col = 0; col < lay::kColours; ++col) {
			std::vector<Curve> curves;
			float total = 0.f;
			for (int c = int(cables_.size()) - 1; on && c >= 0; --c) {
				const Cable &k = cables_[size_t(c)];
				if (k.colour != col || !jackExists(k.a) || !jackExists(k.b) || !curveFor(k.a, k.b, curves)) continue;
				const float len = curves.back().length();
				total += len;
				chained_[size_t(c)] = true;
			}
			// beads in proportion to length, no more than needed: what is not needed is neither shown nor moved (a screenful of
			// moves is heard as a glitch on the device)
			constexpr int per = lay::kPool / lay::kChunks;
			int want = 0;
			for (const Curve &cv : curves) want += std::max(2, int(cv.length() / 5.5f) + 2);
			const float scale = want > lay::kPool ? float(lay::kPool) / float(want) : 1.f;
			int used = 0;
			float lx = 0.f, ly = 0.f;
			for (const Curve &cv : curves) {
				const int cnt = std::min(lay::kPool - used, std::max(2, int(float(std::max(2, int(cv.length() / 5.5f) + 2)) * scale)));
				for (int i = 0; i < cnt; ++i) {
					cv.along(cv.length() * float(i) / float(std::max(1, cnt - 1)), lx, ly);
					setPuck(prm::k_p0_000x, col, lay::kPool, used + i, lx, ly, false);
				}
				used += std::max(0, cnt);
			}
			chunks_[col] = (used + per - 1) / per;
			for (int i = used; i < chunks_[col] * per; ++i) setPuck(prm::k_p0_000x, col, lay::kPool, i, lx, ly, false);
			for (int i = chunks_[col]; i < lay::kChunks; ++i) pushValue(prm::k_pv00 + col * lay::kChunks + i, 0.f);
		}
		pumping_ = true;
	}
	void pump(long long now)
	{
		budget_ = std::min(float(kPaceBurst), budget_ + float(now - lastPump_) * kPaceHz / 1000.f);
		lastPump_ = now;
		while (!tell_.empty() && budget_ >= 1.f) {
			const int i = tell_.back();
			tell_.pop_back();
			pushed_[size_t(i)] = -1.f;
			pushValue(i, get(i));
			budget_ -= 1.f;
		}
		if (!pumping_) return;
		for (int col = 0; col < lay::kColours; ++col) {
			if (!chunks_[col]) continue;
			const int from = prm::k_p0_000x + 2 * col * lay::kPool;
			for (int i = from; i < from + 2 * chunks_[col] * (lay::kPool / lay::kChunks); ++i) {
				if (pushed_[size_t(i)] == param(i).toNormalised(want_[size_t(i)])) continue;
				if (budget_ < 1.f) return;
				pushValue(i, want_[size_t(i)]);
				budget_ -= 1.f;
			}
			for (int i = 0; i < chunks_[col]; ++i) pushValue(prm::k_pv00 + col * lay::kChunks + i, 1.f);
		}
		pumping_ = false;
	}
	void updateHeld()
	{
		updatePatchView();
		int col = -1;
		if (g_.lifted && g_.fixedJack >= 0) {
			const int j = g_.fixedJack;
			const bool here = shown(j);
			const float x0 = here ? jx(j) : jx(j) < 0.f ? 6.f : lay::kPageW - 6.f;
			const float y0 = here ? jy(j) : std::fmin(lay::kCardH - 40.f, jy(j) + 90.f);
			const Curve cv(x0, y0, plugX_, plugY_);
			col = g_.colour;
			for (int i = 0; i < lay::kHeld; ++i) {
				float x, y;
				cv.along(cv.length() * float(i) / float(lay::kHeld - 1), x, y);
				setPuck(prm::k_h0_00x, col, lay::kHeld, i, x, y, true);
			}
		}
		for (int c = 0; c < lay::kColours; ++c) pushValue(prm::k_hv0 + c, c == col ? 1.f : 0.f);
	}

	// ---- parameters that changed (host, skin) -----------------------------------------------------------------------------
	void handleDirty()
	{
		const long long now = nowMs();
		for (int d = 0; d < 2; ++d) { // the arrows (MPC may deliver a touch twice, a moment apart)
			if (!(d ? nextTaps_ : prevTaps_).exchange(0) || now - lastStep_[d] < 200) continue;
			lastStep_[d] = now;
			step(d ? 1 : -1);
		}
		if (clearTaps_.exchange(0)) {
			std::lock_guard<std::mutex> l(patchMu_);
			cables_.clear();
			sel_ = -1;
			far_.clear();
			cablesDirty_.store(true);
			logf("clear");
		}
		if (releaseAt_ && blocks_.load() - releaseAt_ >= 40) { // a loaded patch's held buttons (a sequencer left running) have been seen
			releaseAt_ = 0;                                    // by the engine: let go
			for (int sl = 0; sl < NS; ++sl)
				if (const TypeInfo *ti = info(sl))
					for (int c = 0; c < int(ti->steps.size()); ++c)
						if (isButton(sl, c) && get(slotControlParam(sl, c)) > 0.f) {
							setControl(sl, c, 0.f, -1);
							pushValue(slotControlParam(sl, c), 0.f);
						}
		}
		const long long loading = loadingSince_.load();
		if (loading && now - loading < 2000) return; // a state is coming in
		if (!anyDirty_.exchange(false)) return;
		for (int i = 0; i < prm::kNum; ++i) {
			if (!dirty_[size_t(i)].exchange(0)) continue;
			pushed_[size_t(i)] = values_[size_t(i)]->load();
			if (i == prm::k_ui_open) {   // a covered column's plate opens the picker of the card over it
				int k = getInt(i) - 1;
				if (k >= 0 && k < NV && colSlot_[k] == -1) {
					while (k > 0 && colSlot_[k] == -1) --k;
					pushValue(i, float(k + 1));
				}
			} else if (i == prm::k_scroll) {
				if (getInt(i) != first_) scrollTo(getInt(i));
			} else if (i == prm::k_pr_sel) {
				presets_.pickRow(getInt(i) - 1);
			} else if (i == prm::k_focus_req) {
				const int v = getInt(i) - 1;
				if (v >= 0 && v / lay::kBanks < NV && colSlot_[v / lay::kBanks] >= 0) setFocus(colSlot_[v / lay::kBanks], v % lay::kBanks);
				if (v >= 0) pushValue(i, 0.f);
			} else if (i == prm::k_cables || i == prm::k_map) {
				chainsDirty_ = framesDirty_ = true;
			} else if (i == prm::k_out_level) {
				applyControl(kStripSlot, 0, get(i));
			} else if (i >= prm::k_q01 && i < prm::k_q01 + lay::kQ) {
				const lay::Bank *bk = bank();
				if (bk && i - prm::k_q01 < bk->n && bk->ctl[i - prm::k_q01] >= 0) setControl(focusSlot_, bk->ctl[i - prm::k_q01], get(i), i);
			} else if (i >= prm::k_s00_module && i < prm::k_v0_module) {
				const int s = (i - prm::k_s00_module) / prm::kSlotStride, c = (i - prm::k_s00_module) % prm::kSlotStride - 1;
				if (c < 0) setSlotModule(s, getInt(i), false);
				else setControl(s, c, get(i), i);
			} else if (i >= prm::k_v0_module && i < prm::k_v0_module + NV * prm::kViewStride) {
				const int k = (i - prm::k_v0_module) / prm::kViewStride, o = (i - prm::k_v0_module) % prm::kViewStride;
				const int s = colSlot_[k];
				if (o == 0) {
					if (s >= 0 && getInt(i) != lay::kCovered) setSlotModule(s, getInt(i), true);
					else syncView(k);
					pushValue(prm::k_ui_open, 0.f);   // the picker closes once a module is chosen
				}
				else if (o <= NC && s >= 0) setControl(s, o - 1, get(i), i);
			}
		}
		if (resync_.exchange(false)) { // after a load: the modules and their settings, then the cables, then the screen
			for (int s = 0; s < NS; ++s) {
				setSlotModule(s, getInt(slotModuleParam(s)), false);
				if (const TypeInfo *ti = info(s))
					for (int c = 0; c < int(ti->steps.size()); ++c) applyControl(s, c, get(slotControlParam(s, c)));
			}
			{
				std::lock_guard<std::mutex> l(patchMu_);
				if (havePending_) {
					cables_.clear();
					for (const Cable &c : pending_)
						if (jackExists(c.a) && jackExists(c.b)) cables_.push_back(c);
					havePending_ = false;
					nextColour_ = int(cables_.size()) % lay::kColours;
					sel_ = -1;
					far_.clear();
				}
			}
			rebuildRack();
			releaseAt_ = std::max(1u, blocks_.load());
			chainsDirty_ = framesDirty_ = true;
			if (tellHost_.exchange(false)) { // loaded from the plugin's own page: the host has not seen these values
				tell_.clear();
				for (int i = prm::k_s00_module; i < prm::k_v0_module; ++i) tell_.push_back(i);
				for (int i : {int(prm::k_scroll), int(prm::k_out_level)}) tell_.push_back(i);
			}
			applyControl(kStripSlot, 0, get(prm::k_out_level));
			first_ = std::clamp(getInt(prm::k_scroll), 0, NS - 1);
			syncAll();
			setFocus(loadFocus_.load(), loadBank_.load());
		}
	}

	void initPresets()
	{
		xplkit::Info in;
		const mpc::PluginInfo pi = makeInfo();
		in.name = pi.name;
		in.vendor = pi.vendor;
		in.uid = uint32_t(pi.uniqueId);
		in.version = pi.version;
		in.folder = mpc::detail::computePluginFolder();
		in.library = mpc::detail::libraryPath();
		xplkit::retargetPresets(in.folder, in.library); // a folder copied by hand still has the SDK's placeholder
		presets_.init(in);
		presets_.snapshot = [this] {
			std::vector<xplkit::Value> v;
			for (int i = 0; i < prm::kNum; ++i) {
				const bool ui = i >= prm::k_kb_open; // the preset page itself: saved closed
				v.push_back({prm::kDefs[i].id, ui ? 0.f : get(i), ui ? 0.f : values_[size_t(i)]->load()});
			}
			std::vector<uint8_t> extra;
			saveExtraState(extra);
			return xplkit::makeChunk(v, extra);
		};
		presets_.loadFile = [this](const std::string &path) {
			std::vector<std::pair<int, float>> got;
			std::string extra;
			const bool ok = xplkit::parseXpl(path, [&](const std::string &id, float plain) {
				for (int i = prm::k_s00_module; i < prm::k_v0_module; ++i) // the rack; the screen's own settings stay as they are
					if (id == prm::kDefs[i].id) { got.push_back({i, plain}); return; }
				for (int i : {int(prm::k_scroll), int(prm::k_out_level), int(prm::k_quality)})
					if (id == prm::kDefs[i].id) got.push_back({i, plain});
			}, &extra);
			if (!ok || got.empty() || extra.compare(0, 8, "centum1;") != 0) return false;
			for (const auto &g : got) values_[size_t(g.first)]->store(param(g.first).toNormalised(g.second), std::memory_order_relaxed);
			tellHost_.store(true);
			loadExtraState(reinterpret_cast<const uint8_t *>(extra.data()), extra.size());
			return true;
		};
	}

	void presetTick(long long now)
	{
		if (closeKeyboard_.exchange(false)) presets_.close();
		for (int i = 0; i < kTaps; ++i) {
			if (!taps_[i].exchange(0) || now - lastTap_[i] < 120) continue; // (a touch can arrive twice)
			lastTap_[i] = now;
			if (i < cm::PresetUi::kButtons) presets_.button(i, now);
			else presets_.key(i - cm::PresetUi::kButtons, now);
		}
		presets_.scan(now);
		presets_.tick(now);
		if (presets_.takeChanged()) {
			presetCounter_ = (presetCounter_ + 1) % 1024;
			for (int r = 0; r < cm::PresetUi::kRows; ++r) pushValue(prm::k_pr_row0 + r, float(presetCounter_));
			pushValue(prm::k_pr_info, float(presetCounter_));
			pushValue(prm::k_kb_name, float(presetCounter_));
			pushValue(prm::k_pr_sel, float(presets_.selectedRow() + 1));
			pushValue(prm::k_kb_open, presets_.keyboardOpen() ? 1.f : 0.f);
			namesDirty_.store(true); // the labels' texts
		}
	}

	void updateLamps() // the columns' lamps follow the modules (only changes reach the host)
	{
		for (int k = 0; k < NV; ++k) {
			if (colSlot_[k] == -1) continue;
			const unsigned bits = colSlot_[k] < 0 ? 0u : lamps_[colSlot_[k]].load(std::memory_order_relaxed);
			for (int n = 0; n < prm::kViewLamps; ++n)
				pushValue(viewModuleParam(k) + prm::kViewLampOffset + n, float(bits >> n & 1u));
		}
	}

	void workerMain()
	{
		long long lastStat = nowMs(), lastStatus = 0, lastLed = 0;
		lastPump_ = lastStat;
		bool first = true;
		while (!quit_.load()) {
			std::this_thread::sleep_for(std::chrono::milliseconds(4));
			const long long now = nowMs();
			if (first) {
				first_ = std::clamp(getInt(prm::k_scroll), 0, NS - 1);
				layColumns();
				syncAll();
				setFocus(focusSlot_, focusBank_);
				first = false;
			}
			const unsigned s = touchSeq_.load();
			if (s != lastSeq_) { lastSeq_ = s; onTouch(); }
			handleDirty();
			presetTick(now);
			edgeTick();
			if (now - lastLed >= 100) {
				lastLed = now;
				pushValue(prm::k_limit, limitSeen_.exchange(false) ? 1.f : 0.f);
				updateLamps();
			}
			if (cablesDirty_.exchange(false)) { rebuildRack(); chainsDirty_ = framesDirty_ = true; }
			if (chainsDirty_) { chainsDirty_ = false; layoutChains(); framesDirty_ = true; }
			if (framesDirty_) { framesDirty_ = false; updateFrames(); }
			if (heldDirty_ && now - lastHeld_ >= kHeldMs) { heldDirty_ = false; lastHeld_ = now; updateHeld(); }
			pump(now);
			if (now - lastStat >= 250) {
				lastStat = now;
				std::string st;
				if (now < noticeUntil_) {
					st = notice_;
				} else if (sel_ >= 0) {
					st = "selected " + jackName(sel_);
					for (int o : far_) st += "  >  " + jackName(o);
				} else if (g_.lifted) {
					st = jackName(g_.fixedJack) + "  >  " + (g_.hover >= 0 ? jackName(g_.hover) : std::string("..."));
				} else {
					std::lock_guard<std::mutex> l(patchMu_);
					const lay::Bank *bk = bank();
					if (bk) {
						const std::string m = info(focusSlot_)->name;
						st = "Q-Links: " + m + (m == bk->title ? "" : std::string(" ") + bk->title) + "    ";
					}
					st += std::to_string(cables_.size()) + " cables";
				}
				setStatus(st);
			}
			if (statusDirty_ && now - lastStatus >= 200) {
				statusDirty_ = false;
				lastStatus = now;
				statusCounter_ = (statusCounter_ + 1) % 1024;
				pushValue(prm::k_status, float(statusCounter_));
			}
			if (log_) std::fflush(log_);
		}
	}

	cm::Rack rack_;
	std::vector<int> types_;
	std::mutex rackMu_, patchMu_, statusMu_;
	std::vector<Cable> cables_;
	std::vector<bool> chained_;
	std::vector<float> pushed_, want_;
	std::vector<std::atomic<uint8_t>> dirty_;
	std::atomic<bool> anyDirty_{false}, cablesDirty_{false}, quit_{false};
	std::atomic<unsigned> touchSeq_{0};
	unsigned lastSeq_ = 0;
	Gesture g_;
	int sel_ = -1, nextColour_ = 0, first_ = 0, pushes_ = 0, statusCounter_ = 0, logLines_ = 0;
	int colSlot_[NV] = {}, focusSlot_ = -1, focusBank_ = 0;
	std::atomic<int> qType_[lay::kQ] = {}, qCtl_[lay::kQ] = {}, prevTaps_{0}, nextTaps_{0};
	std::atomic<bool> limitSeen_{false}, namesDirty_{false}, resync_{false};
	std::atomic<unsigned> lamps_[NS] = {};
	std::atomic<int> clearTaps_{0};
	std::atomic<unsigned> blocks_{0};
	unsigned releaseAt_ = 0;
	static constexpr int kTaps = cm::PresetUi::kButtons + cm::PresetUi::kKeys;
	cm::PresetUi presets_;
	std::atomic<unsigned> taps_[kTaps] = {};
	long long lastTap_[kTaps] = {};
	std::atomic<bool> closeKeyboard_{false}, tellHost_{false};
	std::vector<Cable> pending_; // patchMu_: a loaded state's cables, until its modules are in
	bool havePending_ = false;
	std::vector<int> tell_;
	int presetCounter_ = 0;
	std::atomic<long long> loadingSince_{0};
	std::atomic<int> loadFocus_{-1}, loadBank_{0};
	long long lastStep_[2] = {};
	std::vector<int> far_;
	float plugX_ = 0, plugY_ = 0, budget_ = 0;
	bool framesDirty_ = true, chainsDirty_ = true, heldDirty_ = true, pumping_ = false, statusDirty_ = true;
	int chunks_[lay::kColours] = {};
	long long t0_ = 0, lastPump_ = 0, lastHeld_ = 0;
	std::string status_ = "SYSM-100", logPath_, notice_;
	long long noticeUntil_ = 0;
	FILE *log_ = nullptr;
	std::thread worker_;
	double sr_ = 48000;
};

} // namespace

extern "C" MPC_EXPORT AEffect *VSTPluginMain(audioMasterCallback host)
{
	if (host != nullptr && host(nullptr, audioMasterVersion, 0, 0, nullptr, 0.0f) == 0)
		return nullptr;
	return mpc::detail::createEffect(new Centum(), host);
}
