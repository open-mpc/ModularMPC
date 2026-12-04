// Centum-M: a modular synthesizer after the System 100M (circuit models in src/cm, panels and skin from tools/make_skin.py).
//
// Six pages of four unit-wide positions; a module is a card one to four units wide that starts at a position (its slot) and covers
// the positions after it (each slot's real parameters: s<nn>_module and s<nn>_c01..c25). One RACK tab shows one page: the skin's
// controls and jacks are bound to "view" parameters (v<k>_*) that the plugin keeps in step with the page on screen. Cables live in the extra state. Patching: a full-page XYPad under the controls is the touch pad
// (drag a plug, or tap two jacks; hold a plug at a side to go to the next case), as proven in Patch Lab (spike/).
#include "mpc_plugin.h"
#include "mpc_resources.h"

#include "cm/all.h"
#include "cm/rack.h"
#include "layout.h"
#include "params.h"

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

constexpr int NJ = lay::kJacks, NS = lay::kSlots, NV = lay::kViews, NC = lay::kControls;
constexpr float kDragStart = 12.f;

constexpr int kPaceHz = 3000, kPaceBurst = 120, kHeldMs = 66;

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
		for (const std::string &n : cm::moduleTypes()) {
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
			const bool slotControl = i > prm::k_s00_module && i < prm::k_v0_module && (i - prm::k_s00_module) % prm::kSlotStride != 0;
			p.automatable = slotControl;
			addParam(p);
		}
		pushed_.assign(size_t(prm::kNum), -1.f);
		want_.assign(size_t(prm::kNum), 0.f);
		dirty_ = std::vector<std::atomic<uint8_t>>(size_t(prm::kNum));
		rack_.resize(NS);
		types_.assign(NS, 0);
		logPath_ = mpc::detail::computePluginFolder() + "/centum.log";
		log_ = std::fopen(logPath_.c_str(), "w");
		t0_ = nowMs();
		defaultPatch();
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
		if (index == prm::k_tcx || index == prm::k_tcy) {
			touchSeq_.fetch_add(1);
			return;
		}
		dirty_[size_t(index)].store(1);
		anyDirty_.store(true);
	}

	bool formatValue(int index, float, std::string &out) override
	{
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
		std::string s = "centum1;";
		for (const Cable &c : cables_)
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
			if (std::sscanf(s.c_str() + at, "%d,%d,%d", &c.a, &c.b, &c.colour) == 3 && c.a >= 0 && c.a < NS * NJ && c.b >= 0 &&
			    c.b < NS * NJ && c.colour >= 0 && c.colour < lay::kColours)
				v.push_back(c);
			at = end + 1;
		}
		{
			std::lock_guard<std::mutex> l(patchMu_);
			cables_ = v;
		}
		cablesDirty_.store(true);
		std::fill(pushed_.begin(), pushed_.end(), -1.f);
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
		if (id == "case_view") { std::vector<std::string> v; for (int c = 0; c < lay::kCases; ++c) v.push_back("Page " + std::to_string(c + 1)); return v; }
		if (id == "drag_col") return {"Off", "Red", "Yellow", "Blue", "Green"};
		if (id == "quality") return {"Eco", "HQ"};
		if (id == "cables") return {"Tails", "Full"};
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
	int caseOf(int g) const { return g / NJ / NV; }
	bool shown(int g) const { return jackExists(g) && caseOf(g) == caseShown_; }
	float jx(int g) const { const int s = g / NJ; return float(s % NV) * lay::kModW + lay::kType[typeOf(s) - 1].jacks[g % NJ].x; }
	float jy(int g) const { return lay::kRackY + lay::kType[typeOf(g / NJ) - 1].jacks[g % NJ].y; }
	std::string jackName(int g) const
	{
		if (!jackExists(g)) return "-";
		return info(g / NJ)->name + " " + info(g / NJ)->jackNames[size_t(g % NJ)] + (caseOf(g) != caseShown_ ? " (page " + std::to_string(caseOf(g) + 1) + ")" : "");
	}

	int units(int slot) const { const int t = typeOf(slot); return t ? lay::kType[t - 1].units : 1; }
	// the slot whose card covers slot s (an earlier slot on the same page), or -1
	int owner(int s) const
	{
		const int page0 = s / NV * NV;
		for (int j = s - 1; j >= page0; --j)
			if (typeOf(j) && j + units(j) > s) return j;
		return -1;
	}
	// can a card of this type start at slot s? (inside the page, not under another card, not over modules after it)
	bool fits(int s, int type, std::string &why) const
	{
		if (type <= 0) return true;
		const int u = lay::kType[type - 1].units, k = s % NV;
		if (owner(s) >= 0) { why = "that place is under another module"; return false; }
		if (k + u > NV) { why = typeInfo()[size_t(type - 1)].name + " is " + std::to_string(u) + " units wide: it does not fit from here"; return false; }
		for (int j = s + 1; j < s + u; ++j)
			if (typeOf(j)) { why = typeInfo()[size_t(type - 1)].name + " needs " + std::to_string(u) + " units: move or remove " + info(j)->name + " first"; return false; }
		return true;
	}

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

	void applyControl(int s, int c, float v)
	{
		const TypeInfo *ti = info(s);
		if (!ti || c >= int(ti->steps.size())) return;
		cm::Module *m = rack_.get(s);
		if (m) m->controls[size_t(c)].value = engineValue(ti->steps[size_t(c)], v); // a double: read by the audio thread as it is
	}

	// put a module type (0 = empty) into slot s; fromUser: give it its default settings (else keep the slot's parameter values)
	void setSlotModule(int s, int type, bool fromUser)
	{
		if (type == typeOf(s)) return;
		std::string why;
		if (fromUser && !fits(s, type, why)) {
			logf("slot %d: %s", s, why.c_str());
			notice_ = why;
			noticeUntil_ = nowMs() + 4000;
			if (s / NV == caseShown_) syncView(s % NV);   // the view goes back to what is there
			return;
		}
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
		logf("slot %d (page %d): %s", s, s / NV + 1, type ? typeInfo()[size_t(type - 1)].name.c_str() : "empty");
		if (s / NV == caseShown_)
			for (int k = 0; k < NV; ++k) syncView(k);   // covering may have changed
		framesDirty_ = chainsDirty_ = true;
	}

	void defaultPatch() // a playable voice: page 1 the 110 and OUTPUT, page 2 MIDI-CV and the 140
	{
		const char *order[4] = {"110", "OUTPUT", "MIDI-CV", "140"};
		const int at[4] = {0, 3, NV, NV + 1};
		for (int n = 0; n < 4; ++n) {
			const int s = at[n];
			int t = 0;
			for (size_t i = 0; i < cm::moduleTypes().size(); ++i)
				if (cm::moduleTypes()[i] == order[n]) t = int(i) + 1;
			auto m = cm::makeModule(order[n]);
			m->prepare(rack_.rate());
			const TypeInfo &ti = typeInfo()[size_t(t - 1)];
			setQuiet(slotModuleParam(s), float(t));
			for (int c = 0; c < int(ti.steps.size()); ++c)
				setQuiet(slotControlParam(s, c), paramValue(ti.steps[size_t(c)], ti.defaults[size_t(c)]));
			types_[size_t(s)] = t;
			rack_.setModule(s, std::move(m));
		}
		auto set = [&](int s, const char *name, double v) {
			cm::Module *m = rack_.get(s);
			const int c = m->control(name);
			setQuiet(slotControlParam(s, c), paramValue(m->controls[size_t(c)].steps, v));
		};
		const int v110 = at[0], vOut = at[1], v140 = at[3];
		set(v110, "CUTOFF", 0.45); set(v110, "RES", 0.35); set(v110, "VCF MOD 2", 0.45); set(v110, "VCA MOD 1", 0.9);
		set(v140, "ENV-1 ATTACK", 0.0); set(v140, "ENV-1 DECAY", 0.45); set(v140, "ENV-1 SUSTAIN", 0.4); set(v140, "ENV-1 RELEASE", 0.35);
		for (int n = 0; n < 4; ++n)
			for (int c = 0; c < int(info(at[n])->steps.size()); ++c)
				applyControl(at[n], c, get(slotControlParam(at[n], c)));
		auto jack = [&](int s, const char *name) { return s * NJ + rack_.get(s)->jack(name); };
		cables_ = {{jack(v140, "ENV-1 OUT 1"), jack(v110, "VCF MOD IN 2"), 0}, {jack(v110, "VCA OUT HIGH"), jack(vOut, "MONO"), 1}};
		nextColour_ = 2;
		rebuildRack();
	}

	// ---- the case on screen -----------------------------------------------------------------------------------------------
	void syncView(int k)
	{
		const int s = caseShown_ * NV + k;
		if (owner(s) >= 0) {   // under a wider card: this position draws nothing
			pushValue(viewModuleParam(k), float(lay::kCovered));
			return;
		}
		pushValue(viewModuleParam(k), float(typeOf(s)));
		for (int c = 0; c < NC; ++c)
			pushValue(viewControlParam(k, c), get(slotControlParam(s, c)));
	}
	void showCase(int c)
	{
		caseShown_ = c;
		for (int k = 0; k < NV; ++k) syncView(k);
		for (int col = 0; col < lay::kColours; ++col) pushValue(prm::k_pv0 + col, 0.f);
		framesDirty_ = chainsDirty_ = heldDirty_ = true;
	}
	void flipCase(int to)
	{
		pushValue(prm::k_case_view, float(to));
		showCase(to);
		logf("flip to case %d", to + 1);
	}

	// ---- gestures (as Patch Lab) -------------------------------------------------------------------------------------------
	struct Gesture {
		bool active = false, lifted = false, pickedUp = false, edgeArmed = true;
		float x = 0, y = 0, downX = 0, downY = 0;
		long long downMs = 0, edgeSince = 0;
		int startJack = -1, fixedJack = -1, colour = 0, hover = -1, moves = 0;
	};
	int nearestJack(float px, float py, float r) const
	{
		int best = -1;
		float bd = r * r;
		for (int k = 0; k < NV; ++k) {
			const int s = caseShown_ * NV + k;
			const TypeInfo *ti = info(s);
			if (!ti) continue;
			for (int j = 0; j < int(ti->isOut.size()); ++j) {
				const int g = s * NJ + j;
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
		g_.startJack = py > lay::kRackY ? nearestJack(px, py, lay::kHitR) : -1;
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
		const bool atEdge = px < 30.f || px > lay::kPageW - 30.f;
		if (!atEdge) { g_.edgeSince = 0; g_.edgeArmed = true; }
		else if (g_.edgeArmed) {
			const long long now = nowMs();
			if (!g_.edgeSince) g_.edgeSince = now;
			else if (now - g_.edgeSince >= 500) {
				g_.edgeArmed = false;
				g_.edgeSince = 0;
				const int to = px < 30.f ? (caseShown_ + lay::kCases - 1) % lay::kCases : (caseShown_ + 1) % lay::kCases;
				flipCase(to);
			}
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
	int dirTo(int j, int o) const
	{
		if (caseOf(o) != caseOf(j)) return caseOf(o) > caseOf(j) ? 0 : lay::kDirs / 2;
		return dirIndex(jx(o) - jx(j), jy(o) - jy(j));
	}
	void updateFrames()
	{
		std::vector<int> frame(size_t(NS * NJ), 0), count(size_t(NS * NJ), 0);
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
		for (int k = 0; k < NV; ++k)
			for (int j = 0; j < NJ; ++j)
				pushValue(viewJackParam(k, j), float(frame[size_t((caseShown_ * NV + k) * NJ + j)]));
	}

	struct Curve {
		static constexpr int kSeg = 32;
		float x0, y0, cx, cy, x1, y1, at[kSeg + 1];
		Curve(float ax, float ay, float bx, float by) : x0(ax), y0(ay), x1(bx), y1(by)
		{
			const float d = std::hypot(bx - ax, by - ay);
			cx = (ax + bx) * 0.5f;
			cy = (ay + by) * 0.5f + 0.28f * d + 24.f;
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
		else out.emplace_back(jx(j), jy(j), caseOf(o) > caseShown_ ? lay::kPageW - 6.f : 6.f, std::fmin(lay::kPageH - 40.f, jy(j) + 90.f));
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
			int used = 0;
			float before = 0.f;
			for (size_t n = 0; n < curves.size(); ++n) {
				const Curve &cv = curves[n];
				before += cv.length();
				const int end = n + 1 == curves.size() ? lay::kPool : int(std::lround(lay::kPool * before / total));
				const int cnt = end - used, dense = std::min(cnt, std::max(2, int(cv.length() / 5.f) + 1));
				for (int i = 0; i < cnt; ++i) {
					float x, y;
					cv.along(cv.length() * float(std::min(i, dense - 1)) / float(std::max(1, dense - 1)), x, y);
					setPuck(prm::k_p0_000x, col, lay::kPool, used + i, x, y, false);
				}
				used = end;
			}
			poolWanted_[col] = !curves.empty();
			if (!poolWanted_[col]) pushValue(prm::k_pv0 + col, 0.f);
		}
		pumping_ = true;
	}
	void pump(long long now)
	{
		budget_ = std::min(float(kPaceBurst), budget_ + float(now - lastPump_) * kPaceHz / 1000.f);
		lastPump_ = now;
		if (!pumping_) return;
		for (int col = 0; col < lay::kColours; ++col) {
			if (!poolWanted_[col]) continue;
			const int from = prm::k_p0_000x + 2 * col * lay::kPool;
			for (int i = from; i < from + 2 * lay::kPool; ++i) {
				if (pushed_[size_t(i)] == param(i).toNormalised(want_[size_t(i)])) continue;
				if (budget_ < 1.f) return;
				pushValue(i, want_[size_t(i)]);
				budget_ -= 1.f;
			}
			pushValue(prm::k_pv0 + col, 1.f);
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
			const float x0 = here ? jx(j) : (caseShown_ > caseOf(j) ? 6.f : lay::kPageW - 6.f);
			const float y0 = here ? jy(j) : std::fmin(lay::kPageH - 40.f, jy(j) + 90.f);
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
		if (!anyDirty_.exchange(false)) return;
		for (int i = 0; i < prm::kNum; ++i) {
			if (!dirty_[size_t(i)].exchange(0)) continue;
			pushed_[size_t(i)] = values_[size_t(i)]->load();
			if (i == prm::k_ui_open) {   // a covered position's plate opens the picker of the card over it
				const int k = getInt(i) - 1;
				if (k >= 0) {
					const int o = owner(caseShown_ * NV + k);
					if (o >= 0) pushValue(i, float(o % NV + 1));
				}
			} else if (i == prm::k_case_view) {
				const int c = getInt(i);
				if (c != caseShown_) showCase(c);
			} else if (i == prm::k_clear) {
				if (getBool(i)) {
					std::lock_guard<std::mutex> l(patchMu_);
					cables_.clear();
					sel_ = -1;
					far_.clear();
					cablesDirty_.store(true);
					logf("clear");
				}
			} else if (i == prm::k_cables || i == prm::k_map) {
				chainsDirty_ = framesDirty_ = true;
			} else if (i >= prm::k_s00_module && i < prm::k_v0_module) {
				const int s = (i - prm::k_s00_module) / prm::kSlotStride, c = (i - prm::k_s00_module) % prm::kSlotStride - 1;
				if (c < 0) setSlotModule(s, getInt(i), false);
				else {
					applyControl(s, c, get(i));
					if (s / NV == caseShown_) pushValue(viewControlParam(s % NV, c), get(i));
				}
			} else if (i >= prm::k_v0_module && i < prm::k_v0_module + NV * prm::kViewStride) {
				const int k = (i - prm::k_v0_module) / prm::kViewStride, o = (i - prm::k_v0_module) % prm::kViewStride;
				const int s = caseShown_ * NV + k;
				if (o == 0) {
					if (getInt(i) != lay::kCovered) setSlotModule(s, getInt(i), true);
					else syncView(k);
					pushValue(prm::k_ui_open, 0.f);   // the picker closes once a module is chosen
				}
				else if (o <= NC) {
					pushValue(slotControlParam(s, o - 1), get(i)); // also tells the host (automation)
					applyControl(s, o - 1, get(i));
					const TypeInfo *ti = info(s);
					if (ti && o - 1 < int(ti->steps.size()) && ti->steps[size_t(o - 1)] > 1) { // stepped: snap the view to its detent
						const float snapped = paramValue(ti->steps[size_t(o - 1)], engineValue(ti->steps[size_t(o - 1)], get(i)));
						pushed_[size_t(i)] = -1.f;
						pushValue(i, snapped);
						pushValue(slotControlParam(s, o - 1), snapped);
					}
				}
			}
		}
	}

	void workerMain()
	{
		long long lastStat = nowMs(), lastStatus = 0;
		lastPump_ = lastStat;
		bool first = true;
		while (!quit_.load()) {
			std::this_thread::sleep_for(std::chrono::milliseconds(4));
			const long long now = nowMs();
			if (first) { showCase(0); first = false; }
			const unsigned s = touchSeq_.load();
			if (s != lastSeq_) { lastSeq_ = s; onTouch(); }
			handleDirty();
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
					st = "page " + std::to_string(caseShown_ + 1) + "   " + std::to_string(cables_.size()) + " cables";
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
	int sel_ = -1, nextColour_ = 0, caseShown_ = 0, pushes_ = 0, statusCounter_ = 0, logLines_ = 0;
	std::vector<int> far_;
	float plugX_ = 0, plugY_ = 0, budget_ = 0;
	bool framesDirty_ = true, chainsDirty_ = true, heldDirty_ = true, pumping_ = false, statusDirty_ = true;
	bool poolWanted_[lay::kColours] = {};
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
