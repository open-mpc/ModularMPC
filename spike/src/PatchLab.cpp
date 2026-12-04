// Patch Lab: a throwaway device test for the modular plugin's patching (local only, never released).
//
// What it tests on the MPC (results go to <plugin folder>/patchlab.log and the status line):
//   1. A full-page XYPad under the controls as the patching touch pad: does a touch jump to the finger, do values stream while
//      dragging, does ResetOnGestureEnd/ mark the release (pages A and B; page ZOOM uses a timeout instead)?
//   2. Drag to patch: touch a jack, the plug follows the finger (a plugin-driven XYPad puck), let go over a jack. Tap mode too.
//   3. A cable drawn as a chain of 48 plugin-driven XYPad pucks.
//   4. 1000 parameters; 300 film strips animated by the plugin (STRESS); renaming parameters with requestDisplayUpdate().
#include "mpc_plugin.h"
#include "mpc_resources.h"
#include "geometry.h"

#include <atomic>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <cstdarg>
#include <algorithm>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

namespace {

enum : int {
	kStatus, kMode, kBeadsOn, kClear, kCalYinv, kCalInset, kAnim, kAnimRate, kRename,
	kTAx, kTAy, kTBx, kTBy, kTZx, kTZy, kDragX, kDragY, kDragVis, kBeadsVis,
	kSl1, kSl2, kSl3, kKn1, kKn2,
	kBead0,
	kJack0 = kBead0 + 2 * geo::kNumBeads,
	kStress0 = kJack0 + geo::kJacksPerCase,
	kLift = kStress0 + geo::kNumStress, kCaseView, kTCx, kTCy,
	kVJack0,
	kFill0 = kVJack0 + geo::kJacksPerCase,
};
static_assert(kFill0 <= geo::kNumParams, "parameter table");

constexpr float kW = 1280.f, kH = 628.f;
constexpr int kInsets[4] = {0, 8, 16, 24};
constexpr int kRates[4] = {1, 2, 5, 10};   // 50 Hz x 300 strips (15000 pushes/s) + a rename deadlocked MPC 3.11 on 2026-12-04
constexpr float kPlugLift[geo::kNumPages] = {34.f, 40.f, 56.f, 40.f, 40.f};   // LIFT: the dragged plug is drawn this far above the finger
constexpr float kDragStart = 12.f;   // px a touch must move before it is a drag, not a tap
constexpr int kRenamed = 40;

thread_local int t_pushing = -1;

long long nowMs()
{
	using namespace std::chrono;
	return duration_cast<milliseconds>(steady_clock::now().time_since_epoch()).count();
}

struct Cable { int a, b, colour; };

class PatchLab : public mpc::Plugin {
public:
	PatchLab() : mpc::Plugin(makeInfo())
	{
		for (int i = 0; i < geo::kNumParams; ++i) {
			const char *id = geo::kParamIds[i];
			mpc::Param p;
			if (i == kStatus) p = mpc::intParam(id, "Status", 0, 1023, 0);
			else if (i == kMode) p = mpc::choiceParam(id, "Mode", {"Both", "Drag", "Tap"}, 0);
			else if (i == kCaseView) p = mpc::choiceParam(id, "Case", {"Case 1", "Case 2"}, 0);
			else if (i == kLift) p = mpc::boolParam(id, "Lift", false);
			else if (i == kCalInset) p = mpc::choiceParam(id, "Inset", {"0", "8", "16", "24"}, 0);
			else if (i == kAnimRate) p = mpc::choiceParam(id, "Rate", {"1 Hz", "2 Hz", "5 Hz", "10 Hz"}, 0);
			else if (i == kBeadsOn) p = mpc::boolParam(id, "Beads", true);
			else if (i == kCalYinv) p = mpc::boolParam(id, "Y Inv", true);   // the XYPad's y is 0 at the bottom (Live III, 2026-12-04)
			else if (i <= kRename || i == kDragVis || i == kBeadsVis) p = mpc::boolParam(id, id, false);
			else if (i >= kSl1 && i <= kKn2) p = mpc::floatParam(id, id, 0.f, 1.f, 0.5f);
			else if ((i >= kJack0 && i < kLift) || (i >= kVJack0 && i < kFill0)) p = mpc::intParam(id, id, 0, geo::kNumFrames - 1, 0);
			else p = mpc::floatParam(id, id, 0.f, 1.f, 0.f, "", 3);
			if (i < kSl1 || (i >= kBead0 && i < kFill0))
				p.automatable = false;
			addParam(p);
			names_.push_back(p.name);
		}
		for (int i = 0; i < kRenamed; ++i)
			names_[size_t(kFill0 + i)] = "Filler " + std::to_string(i + 1);
		pushed_.assign(size_t(geo::kNumParams), -1.f);
		logPath_ = mpc::detail::computePluginFolder() + "/patchlab.log";
		log_ = std::fopen(logPath_.c_str(), "w");
		t0_ = nowMs();
		logf("start: %d params, %d jacks", geo::kNumParams, geo::kNumJacks);
		worker_ = std::thread(&PatchLab::workerMain, this);
	}

	~PatchLab() override
	{
		quit_.store(true);
		if (worker_.joinable())
			worker_.join();
		if (log_)
			std::fclose(log_);
	}

	std::string nameOf(int i)
	{
		std::lock_guard<std::mutex> l(nameMu_);
		return (i >= 0 && i < int(names_.size())) ? names_[size_t(i)] : std::string();
	}

	void parameterChanged(int index, float plain) override
	{
		if (t_pushing == index)
			return;
		if ((index >= kTAx && index <= kTZy) || index == kTCx || index == kTCy) {
			const int tab = index >= kTCx ? 3 : (index - kTAx) / 2;
			touchSeq_[tab].fetch_add(1);
			touchEvents_.fetch_add(1);
			return;
		}
		if (index == kClear && plain >= 0.5f) clearReq_.store(true);
		if (index == kRename) renameReq_.store(true);
		if (index == kCaseView) caseReq_.store(true);
		if (index == kMode || index == kCalInset || index == kCalYinv || index == kBeadsOn) framesDirty_.store(true);
		if (index >= kSl1 && index <= kKn2) controlEvents_.fetch_add(1);
	}

	bool formatValue(int index, float plain, std::string &out) override
	{
		(void)plain;
		if (index == kStatus) {
			std::lock_guard<std::mutex> l(statusMu_);
			out = status_;
			return true;
		}
		return false;
	}

	void saveExtraState(std::vector<uint8_t> &out) override
	{
		std::lock_guard<std::mutex> l(mu_);
		std::string s = "patchlab1;";
		for (const Cable &c : cables_)
			s += std::to_string(c.a) + "," + std::to_string(c.b) + "," + std::to_string(c.colour) + ";";
		out.assign(s.begin(), s.end());
	}

	void loadExtraState(const uint8_t *data, size_t size) override
	{
		std::string s(reinterpret_cast<const char *>(data), size);
		if (s.compare(0, 10, "patchlab1;") != 0)
			return;
		std::vector<Cable> v;
		size_t at = 10;
		while (at < s.size()) {
			const size_t end = s.find(';', at);
			if (end == std::string::npos) break;
			Cable c{};
			if (std::sscanf(s.c_str() + at, "%d,%d,%d", &c.a, &c.b, &c.colour) == 3 && c.a >= 0 && c.a < geo::kNumJacks && c.b >= 0 &&
			    c.b < geo::kNumJacks)
				v.push_back(c);
			at = end + 1;
		}
		std::lock_guard<std::mutex> l(mu_);
		cables_ = v;
		framesDirty_.store(true);
		std::fill(pushed_.begin(), pushed_.end(), -1.f);   // the host restored stale frames: tell it every value again
	}

	void prepare(double sampleRate, int) override { sr_ = sampleRate; }

	void process(mpc::ProcessContext &ctx) override
	{
		float *l = ctx.outputs[0], *r = ctx.numOutputs > 1 ? ctx.outputs[1] : nullptr;
		const int req = clickReq_.exchange(0);
		if (req) { blipHz_ = req == 1 ? 1800.0 : req == 2 ? 500.0 : 1100.0; blipLeft_ = int(sr_ * 0.03); blipPhase_ = 0; }
		for (int i = 0; i < ctx.numFrames; ++i) {
			float v = 0.f;
			if (blipLeft_ > 0) {
				const float env = float(blipLeft_) / float(sr_ * 0.03);
				v = 0.2f * env * env * float(std::sin(blipPhase_));
				blipPhase_ += 6.283185307 * blipHz_ / sr_;
				--blipLeft_;
			}
			l[i] = v;
			if (r) r[i] = v;
		}
	}

private:
	static mpc::PluginInfo makeInfo()
	{
		mpc::PluginInfo info;
		info.name = "Patch Lab";
		info.vendor = "sd88me";
		info.uniqueId = MPC_FOURCC('S', '1', 'L', 'b');
		info.version = 1;
		info.isInstrument = true;
		info.numInputs = 0;
		info.numOutputs = 2;
		return info;
	}

	// ---- logging ------------------------------------------------------------------------------------------------------------
	void logf(const char *fmt, ...)
	{
		if (!log_) return;
		char buf[512];
		va_list ap;
		va_start(ap, fmt);
		std::vsnprintf(buf, sizeof buf, fmt, ap);
		va_end(ap);
		std::fprintf(log_, "%8lld %s\n", nowMs() - t0_, buf);
		if (++logLines_ > 200000) { std::fclose(log_); log_ = nullptr; }
	}

	void setStatus(const std::string &s)
	{
		{
			std::lock_guard<std::mutex> l(statusMu_);
			status_ = s;
		}
		statusDirty_ = true;
	}

	// ---- telling the host -----------------------------------------------------------------------------------------------------
	void pushValue(int i, float plain)
	{
		const float n = param(i).toNormalised(plain);
		if (pushed_[size_t(i)] == n)
			return;
		pushed_[size_t(i)] = n;
		values_[size_t(i)]->store(n, std::memory_order_relaxed);
		t_pushing = i;
		notifyHostParameterChanged(i);
		t_pushing = -1;
		++pushes_;
	}

	// ---- geometry -----------------------------------------------------------------------------------------------------------
	// Plugin pages: 0 RACK A, 1 RACK B, 2 ZOOM (all case 1), 3 CASES showing case 1, 4 CASES showing case 2.
	// Touch tabs: 0 A, 1 B, 2 ZOOM, 3 CASES (its page depends on case_view).
	float inset() { return float(kInsets[getInt(kCalInset) & 3]); }
	void toPixel(float x, float y, float &px, float &py)
	{
		const float in = inset();
		px = in + x * (kW - 2 * in);
		py = in + (getBool(kCalYinv) ? 1.f - y : y) * (kH - 2 * in);
	}
	void toValue(float px, float py, float &x, float &y)
	{
		const float in = inset();
		x = mpc::clamp((px - in) / (kW - 2 * in), 0.f, 1.f);
		y = mpc::clamp((py - in) / (kH - 2 * in), 0.f, 1.f);
		if (getBool(kCalYinv)) y = 1.f - y;
	}
	static bool onPage(int j, int p) { return j >= 0 && geo::kJacks[j].x[p] >= 0.f; }
	static int caseOfPage(int p) { return p == 4 ? 1 : 0; }
	static int caseOf(int j) { return geo::kJacks[j].caseNo; }
	int nearestJack(int p, float px, float py, float r)
	{
		int best = -1;
		float bd = r * r;
		for (int j = 0; j < geo::kNumJacks; ++j) {
			if (!onPage(j, p)) continue;
			const float dx = geo::kJacks[j].x[p] - px, dy = geo::kJacks[j].y[p] - py;
			const float d = dx * dx + dy * dy;
			if (d < bd) { bd = d; best = j; }
		}
		return best;
	}
	int commonPage(int a, int b)
	{
		if (onPage(a, lastPage_) && onPage(b, lastPage_)) return lastPage_;
		for (int p = 0; p < geo::kNumPages; ++p)
			if (onPage(a, p) && onPage(b, p)) return p;
		return -1;
	}
	static int dirIndex(float dx, float dy)
	{
		if (dx == 0.f && dy == 0.f) return 2;   // straight down
		int k = int(std::lround(std::atan2(dy, dx) / (3.14159265f / 4.f)));
		return ((k % 8) + 8) % 8;
	}
	// the direction a plug's cable leaves jack j towards jack o: along the line on a page both are on, else towards the case edge
	int dirTo(int j, int o)
	{
		const int pg = commonPage(j, o);
		if (pg < 0) return caseOf(o) > caseOf(j) ? 0 : 4;
		return dirIndex(geo::kJacks[o].x[pg] - geo::kJacks[j].x[pg], geo::kJacks[o].y[pg] - geo::kJacks[j].y[pg]);
	}
	std::string jackName(int j)
	{
		if (j < 0) return "-";
		return "case " + std::to_string(caseOf(j) + 1) + " " + geo::kJacks[j].module + " #" + std::to_string(j % geo::kJacksPerCase);
	}

	// ---- the patch ----------------------------------------------------------------------------------------------------------
	// One gesture does both: touch a jack and move more than kDragStart px = drag a cable (picks up the top plug of a plugged jack);
	// touch and let go without moving = a tap (select; a second tap on another jack plugs a cable between them, stacking if plugged).
	struct Gesture {
		bool active = false;
		int tab = 0, page = 0;
		float x = 0, y = 0, downX = 0, downY = 0;
		long long downMs = 0;
		int startJack = -1;
		bool lifted = false, pickedUp = false;
		int fixedJack = -1, colour = 0, hover = -1;
		int moves = 0;
		long long edgeSince = 0;
		bool edgeArmed = true;
	};

	void begin(int tab, int p, float px, float py, float rx, float ry)
	{
		g_ = Gesture{};
		g_.active = true;
		g_.tab = tab;
		g_.page = p;
		g_.x = g_.downX = px;
		g_.y = g_.downY = py;
		g_.downMs = nowMs();
		lastPage_ = p;
		g_.startJack = nearestJack(p, px, py, geo::kHitR[p]);
		logf("down page %d raw %.3f %.3f px %.0f %.0f jack %s", p, rx, ry, px, py, jackName(g_.startJack).c_str());
	}

	void lift()
	{
		const int j = g_.startJack;
		std::lock_guard<std::mutex> l(mu_);
		int last = -1;
		for (int c = int(cables_.size()) - 1; c >= 0; --c)
			if (cables_[size_t(c)].a == j || cables_[size_t(c)].b == j) { last = c; break; }
		if (last >= 0) {    // pull this end of the jack's top cable out
			const Cable c = cables_[size_t(last)];
			cables_.erase(cables_.begin() + last);
			g_.fixedJack = c.a == j ? c.b : c.a;
			g_.colour = c.colour;
			g_.pickedUp = true;
		} else {
			g_.fixedJack = j;
			g_.colour = nextColour_;
			nextColour_ = (nextColour_ + 1) % geo::kNumColours;
		}
		g_.lifted = true;
		sel_ = -1;
		far_.clear();
		lastCable_ = -1;
	}

	void flipCase(int to)
	{
		const long long t = nowMs();
		pushValue(kCaseView, float(to));
		caseShown_ = to;
		const int newPage = 3 + to;
		if (g_.active && g_.tab == 3) g_.page = newPage;
		lastPage_ = newPage;
		updateFrames();
		logf("flip to case %d (%lld ms)", to + 1, nowMs() - t);
		clickReq_.store(3);
	}

	void dragTo(float px, float py)
	{
		const float lift = getBool(kLift) ? std::fmin(kPlugLift[g_.page], py - 6.f) : 0.f;
		float qx = px, qy = py - lift;
		g_.hover = nearestJack(g_.page, qx, qy, geo::kHitR[g_.page] * 1.4f);
		if (g_.hover == g_.fixedJack) g_.hover = -1;
		if (g_.hover >= 0) {   // snap into the jack under the finger
			qx = geo::kJacks[g_.hover].x[g_.page];
			qy = geo::kJacks[g_.hover].y[g_.page];
		}
		float vx, vy;
		toValue(qx, qy, vx, vy);
		pushValue(kDragX, vx);
		pushValue(kDragY, vy);
		pushValue(kDragVis, 1.f);
		plugX_ = qx;
		plugY_ = qy;
		framesDirty_.store(true);
		beadsDirty_ = true;
		if (g_.tab == 3) {     // hold the plug at a side of the CASES page to go to the other case
			const bool atEdge = px < 34.f || px > kW - 34.f;
			if (!atEdge) { g_.edgeSince = 0; g_.edgeArmed = true; }
			else if (g_.edgeArmed) {
				const long long now = nowMs();
				if (!g_.edgeSince) g_.edgeSince = now;
				else if (now - g_.edgeSince >= 500) {
					g_.edgeArmed = false;
					g_.edgeSince = 0;
					flipCase(1 - caseShown_);
				}
			}
		}
	}

	void move(float px, float py)
	{
		g_.x = px;
		g_.y = py;
		++g_.moves;
		const float dx = px - g_.downX, dy = py - g_.downY;
		if (!g_.lifted && getInt(kMode) != 2 && g_.startJack >= 0 && dx * dx + dy * dy > kDragStart * kDragStart)
			lift();
		if (g_.lifted)
			dragTo(px, py);
		else if (g_.tab == 3 && sel_ >= 0)
			dragTo(px, py), pushValue(kDragVis, 0.f);   // a selection can also flip cases at the edge (no plug drawn)
	}

	void connect(int a, int b, int colour)
	{
		cables_.push_back({a, b, colour});
		lastCable_ = int(cables_.size()) - 1;
		clickReq_.store(1);
	}

	void tap(int j)
	{
		std::lock_guard<std::mutex> l(mu_);
		far_.clear();
		if (j < 0) { sel_ = -1; return; }
		if (sel_ < 0) {
			sel_ = j;
			std::string where;
			for (const Cable &c : cables_)
				if (c.a == j || c.b == j) {
					const int o = c.a == j ? c.b : c.a;
					far_.push_back(o);
					where += (where.empty() ? "" : ", ") + jackName(o);
				}
			if (!where.empty()) setStatus("goes to: " + where);
			logf("select %s%s%s", jackName(j).c_str(), where.empty() ? "" : " -> ", where.c_str());
			return;
		}
		if (sel_ == j) { sel_ = -1; return; }
		connect(sel_, j, nextColour_);
		logf("tap-patch %s -> %s colour %d", jackName(sel_).c_str(), jackName(j).c_str(), nextColour_);
		nextColour_ = (nextColour_ + 1) % geo::kNumColours;
		sel_ = -1;
	}

	void release(const char *why)
	{
		const long long held = nowMs() - g_.downMs;
		if (g_.lifted) {
			std::lock_guard<std::mutex> l(mu_);
			if (g_.hover >= 0) {
				connect(g_.fixedJack, g_.hover, g_.colour);
				logf("release (%s) after %lld ms, %d moves: cable %s -> %s colour %d", why, held, g_.moves, jackName(g_.fixedJack).c_str(),
				     jackName(g_.hover).c_str(), g_.colour);
			} else {
				clickReq_.store(2);
				logf("release (%s) after %lld ms, %d moves: %s", why, held, g_.moves, g_.pickedUp ? "unplugged" : "dropped");
			}
			pushValue(kDragVis, 0.f);
		} else {
			const float dx = g_.x - g_.downX, dy = g_.y - g_.downY;
			const bool still = dx * dx + dy * dy <= kDragStart * kDragStart;
			logf("release (%s) after %lld ms, moved %.0f px, jack %s%s", why, held, std::sqrt(dx * dx + dy * dy), jackName(g_.startJack).c_str(),
			     still && getInt(kMode) != 1 ? ": tap" : "");
			if (still && getInt(kMode) != 1)
				tap(g_.startJack);
		}
		lastRelease_ = why;
		g_ = Gesture{};
		framesDirty_.store(true);
		beadsDirty_ = true;
	}

	void onTouch(int tab)
	{
		const int ix = tab < 3 ? kTAx + 2 * tab : kTCx;
		const float rx = get(ix), ry = get(ix + 1);
		const bool resetX = rx == 0.f, resetY = ry == 0.f;
		if (resetX && resetY) {           // ResetOnGestureEnd puts both at the minimum when the finger lifts
			if (g_.active && g_.tab == tab) release("reset");
			return;
		}
		if (resetX || resetY)             // half of a reset: wait for the other one
			return;
		float px, py;
		toPixel(rx, ry, px, py);
		lastRaw_[0] = rx; lastRaw_[1] = ry; lastPx_[0] = px; lastPx_[1] = py;
		const int page = tab < 3 ? tab : 3 + caseShown_;
		if (g_.active && g_.tab == tab) {
			const float dx = px - g_.x, dy = py - g_.y;
			if (dx * dx + dy * dy > 220.f * 220.f) {   // a jump: the release was lost, this is a new touch
				release("jump");
				begin(tab, page, px, py, rx, ry);
			} else {
				move(px, py);
			}
		} else {
			if (g_.active) release("tab");
			begin(tab, page, px, py, rx, ry);
		}
	}

	void updateFrames()
	{
		std::vector<int> frame(size_t(geo::kNumJacks), 0);
		std::vector<int> count(size_t(geo::kNumJacks), 0);
		{
			std::lock_guard<std::mutex> l(mu_);
			for (const Cable &c : cables_)
				for (int e = 0; e < 2; ++e) {
					const int j = e ? c.b : c.a, o = e ? c.a : c.b;
					if (++count[size_t(j)] == 1) frame[size_t(j)] = geo::kFrSingle + c.colour * 8 + dirTo(j, o);
					else frame[size_t(j)] = geo::kFrStack + c.colour;
				}
			if (g_.lifted) {   // the held cable's fixed end points at the plug in the finger (or at the edge, from the other case)
				const int j = g_.fixedJack, p = g_.page;
				const int d = onPage(j, p) ? dirIndex(plugX_ - geo::kJacks[j].x[p], plugY_ - geo::kJacks[j].y[p])
				                           : (caseOfPage(p) > caseOf(j) ? 0 : 4);
				frame[size_t(j)] = ++count[size_t(j)] == 1 ? geo::kFrSingle + g_.colour * 8 + d : geo::kFrStack + g_.colour;
				if (g_.hover >= 0)
					frame[size_t(g_.hover)] = count[size_t(g_.hover)] ? geo::kFrStack + g_.colour : geo::kFrHover;
			}
			for (int o : far_) frame[size_t(o)] = geo::kFrHover;
			if (sel_ >= 0) frame[size_t(sel_)] = geo::kFrSel;
		}
		for (int j = 0; j < geo::kJacksPerCase; ++j)
			pushValue(kJack0 + j, float(frame[size_t(j)]));
		for (int k = 0; k < geo::kJacksPerCase; ++k)   // the CASES tab's jacks show the case on screen
			pushValue(kVJack0 + k, float(frame[size_t(caseShown_ * geo::kJacksPerCase + k)]));
	}

	void updateBeads()
	{
		bool show = false;
		float x0 = 0, y0 = 0, x1 = 0, y1 = 0;
		if (getBool(kBeadsOn)) {
			std::lock_guard<std::mutex> l(mu_);
			if (g_.lifted && onPage(g_.fixedJack, g_.page)) {
				x0 = geo::kJacks[g_.fixedJack].x[g_.page]; y0 = geo::kJacks[g_.fixedJack].y[g_.page];
				x1 = plugX_; y1 = plugY_;
				show = true;
			} else if (!g_.lifted && lastCable_ >= 0 && lastCable_ < int(cables_.size())) {
				const Cable &c = cables_[size_t(lastCable_)];
				if (onPage(c.a, lastPage_) && onPage(c.b, lastPage_)) {
					x0 = geo::kJacks[c.a].x[lastPage_]; y0 = geo::kJacks[c.a].y[lastPage_];
					x1 = geo::kJacks[c.b].x[lastPage_]; y1 = geo::kJacks[c.b].y[lastPage_];
					show = true;
				}
			}
		}
		if (show) {    // a hanging cable: a quadratic curve whose middle sags with the cable's length
			const float d = std::hypot(x1 - x0, y1 - y0);
			const float cx = (x0 + x1) * 0.5f, cy = (y0 + y1) * 0.5f + 0.35f * d + 20.f;
			for (int i = 0; i < geo::kNumBeads; ++i) {
				const float t = float(i) / float(geo::kNumBeads - 1), u = 1.f - t;
				const float px = u * u * x0 + 2 * u * t * cx + t * t * x1;
				const float py = std::fmin(kH - 4.f, u * u * y0 + 2 * u * t * cy + t * t * y1);
				float vx, vy;
				toValue(px, py, vx, vy);
				pushValue(kBead0 + 2 * i, vx);
				pushValue(kBead0 + 2 * i + 1, vy);
			}
		}
		pushValue(kBeadsVis, show ? 1.f : 0.f);
	}

	void stressTick(long long now)
	{
		if (!getBool(kAnim)) return;
		if (now < quietUntil_) return;
		const int rate = kRates[mpc::clamp(getInt(kAnimRate), 0, 3)];
		if (now - lastAnim_ < 1000 / rate) return;
		lastAnim_ = now;
		++phase_;
		const auto t0 = std::chrono::steady_clock::now();
		for (int i = 0; i < geo::kNumStress; ++i)
			pushValue(kStress0 + i, float((i + phase_) % geo::kNumFrames));
		const double us = std::chrono::duration<double, std::micro>(std::chrono::steady_clock::now() - t0).count();
		animUs_ = animUs_ * 0.9 + us * 0.1;
	}

	void workerMain()
	{
		long long lastStat = nowMs(), lastStatus = 0;
		while (!quit_.load()) {
			std::this_thread::sleep_for(std::chrono::milliseconds(4));
			const long long now = nowMs();
			for (int t = 0; t < kTouchTabs; ++t) {
				const unsigned s = touchSeq_[t].load();
				if (s != lastSeq_[t]) { lastSeq_[t] = s; onTouch(t); }
			}
			if (caseReq_.exchange(false)) {   // CASE 1 / CASE 2 keys
				const int c = getInt(kCaseView);
				if (c != caseShown_) { caseShown_ = c; pushed_[size_t(kCaseView)] = param(kCaseView).toNormalised(float(c)); lastPage_ = 3 + c;
				                       framesDirty_.store(true); logf("case key: case %d", c + 1); }
			}
			if (clearReq_.exchange(false)) {
				std::lock_guard<std::mutex> l(mu_);
				cables_.clear();
				sel_ = lastCable_ = -1;
				far_.clear();
				framesDirty_.store(true);
				beadsDirty_ = true;
				logf("clear");
			}
			if (renameReq_.exchange(false)) {   // nothing else is pushed for 1 s either side of the display update
				quietUntil_ = now + 2000;
				std::this_thread::sleep_for(std::chrono::milliseconds(1000));
				renamed_ = !renamed_;
				{
					std::lock_guard<std::mutex> l(nameMu_);
					for (int i = 0; i < kRenamed; ++i)
						names_[size_t(kFill0 + i)] = (renamed_ ? "Renamed " : "Filler ") + std::to_string(i + 1);
				}
				const long long t = nowMs();
				requestDisplayUpdate();
				logf("rename -> %s, requestDisplayUpdate took %lld ms", renamed_ ? "Renamed" : "Filler", nowMs() - t);
			}
			if (framesDirty_.exchange(false)) updateFrames();
			if (beadsDirty_) { beadsDirty_ = false; updateBeads(); }
			stressTick(now);
			if (now - lastStat >= 1000) {
				const int te = touchEvents_.exchange(0), ce = controlEvents_.exchange(0);
				if (te || pushes_ > 0 || ce)
					logf("stats: touch %d/s, controls %d/s, pushes %d/s, anim push %.0f us, cables %d", te, ce, pushes_, animUs_, int(cables_.size()));
				char buf[200];
				std::snprintf(buf, sizeof buf, "raw %.3f %.3f px %.0f %.0f | touch %d/s push %d/s | cables %d | %s%s", lastRaw_[0],
				              lastRaw_[1], lastPx_[0], lastPx_[1], te, pushes_, int(cables_.size()), lastRelease_,
				              getBool(kAnim) ? (" | anim " + std::to_string(int(animUs_)) + " us").c_str() : "");
				std::string st = buf;
				if (sel_ >= 0) {
					st += " | selected " + jackName(sel_);
					for (int o : far_) st += " > " + jackName(o);
				}
				setStatus(st);
				pushes_ = 0;
				lastStat = now;
			}
			if (statusDirty_ && now - lastStatus >= 200) {
				statusDirty_ = false;
				lastStatus = now;
				statusCounter_ = (statusCounter_ + 1) % 1024;
				pushValue(kStatus, float(statusCounter_));
			}
			if (log_) std::fflush(log_);
		}
	}

	std::vector<std::string> names_;
	std::mutex nameMu_, mu_, statusMu_;
	std::vector<float> pushed_;
	std::vector<Cable> cables_;
	Gesture g_;
	int sel_ = -1, lastCable_ = -1, nextColour_ = 0, lastPage_ = 1;
	float plugX_ = 0, plugY_ = 0;
	float lastRaw_[2] = {0, 0}, lastPx_[2] = {0, 0};
	const char *lastRelease_ = "-";
	static constexpr int kTouchTabs = 4;
	std::atomic<unsigned> touchSeq_[kTouchTabs] = {};
	unsigned lastSeq_[kTouchTabs] = {};
	std::vector<int> far_;
	int caseShown_ = 0;
	std::atomic<bool> caseReq_{false};
	std::atomic<int> touchEvents_{0}, controlEvents_{0}, clickReq_{0};
	std::atomic<bool> clearReq_{false}, renameReq_{false}, framesDirty_{true}, quit_{false};
	bool beadsDirty_ = true, statusDirty_ = true, renamed_ = false;
	int pushes_ = 0, statusCounter_ = 0, phase_ = 0, logLines_ = 0;
	long long lastAnim_ = 0, t0_ = 0, quietUntil_ = 0;
	double animUs_ = 0;
	std::string status_ = "Patch Lab", logPath_;
	FILE *log_ = nullptr;
	std::thread worker_;
	double sr_ = 44100.0, blipHz_ = 1000.0, blipPhase_ = 0;
	int blipLeft_ = 0;
};

AEffectDispatcherProc g_origDispatcher = nullptr;

VstIntPtr patchLabDispatcher(AEffect *e, VstInt32 opcode, VstInt32 index, VstIntPtr value, void *ptr, float opt)
{
	if (opcode == effGetParamName && ptr) {   // names change at run time (the rename test)
		auto *p = static_cast<PatchLab *>(static_cast<mpc::Plugin *>(e->object));
		if (p && index >= 0 && index < p->numParams()) {
			mpc::copyString(static_cast<char *>(ptr), 32, p->nameOf(index).c_str());
			return 0;
		}
	}
	return g_origDispatcher(e, opcode, index, value, ptr, opt);
}

} // namespace

extern "C" MPC_EXPORT AEffect *VSTPluginMain(audioMasterCallback host)
{
	if (host != nullptr && host(nullptr, audioMasterVersion, 0, 0, nullptr, 0.0f) == 0)
		return nullptr;
	AEffect *e = mpc::detail::createEffect(new PatchLab(), host);
	if (e && !g_origDispatcher)
		g_origDispatcher = e->dispatcher;
	if (e)
		e->dispatcher = patchLabDispatcher;
	return e;
}
