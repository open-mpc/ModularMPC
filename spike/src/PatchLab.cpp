// Patch Lab: a throwaway device test for the modular plugin's patching (local only, never released).
//
// One RACK tab with two cases (case_view), to compare cable looks on the MPC (results go to <plugin folder>/patchlab.log):
//   TAILS  every plug has a drooping tail pointing at its cable's other end (32 directions).
//   FULL   whole cables as chains of plugin-driven XYPad pucks, redrawn only when the patch or the case changes. Each colour has
//          a pool of pucks; cables that do not fit keep their tails.
//   MAP    the panel dimmed behind all cables.
// Patching: a full-page XYPad is the touch pad; ResetOnGestureEnd/ marks the release (drag or tap, Live III 2026-12-04).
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
	kStatus, kMode, kLift, kClear, kDemo, kCables, kMap, kCaseView, kTCx, kTCy, kDragX, kDragY, kDragCol,
	kPoolVis0,
	kHeldVis0 = kPoolVis0 + geo::kNumColours,
	kVJack0 = kHeldVis0 + geo::kNumColours,
	kPool0 = kVJack0 + geo::kJacksPerCase,                    // colour, puck, x/y
	kHeld0 = kPool0 + 2 * geo::kNumColours * geo::kPool,
	kParamsEnd = kHeld0 + 2 * geo::kNumColours * geo::kHeld,
};
static_assert(kParamsEnd == geo::kNumParams, "parameter table");

constexpr float kW = 1280.f, kH = 628.f;
constexpr float kPlugLift = 40.f;      // LIFT: the dragged plug is drawn this far above the finger
constexpr float kDragStart = 12.f;     // px a touch must move before it is a drag, not a tap
constexpr float kMaxSpacing = 15.f;    // px between chain pucks; cables that would be sparser keep their tails
constexpr int kPaceHz = 3000;          // chain pushes per second (15000/s + a display update deadlocked MPC, 2026-12-04)
constexpr int kPaceBurst = 120;
constexpr int kHeldMs = 66;            // the held cable redraws at ~15 Hz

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
			else if (i == kCables) p = mpc::choiceParam(id, "Cables", {"Tails", "Full"}, 0);
			else if (i == kDragCol) p = mpc::choiceParam(id, "Drag Col", {"Off", "Red", "Yellow", "Blue", "Green"}, 0);
			else if (i == kLift) p = mpc::boolParam(id, "Lift", false);
			else if (i == kMap) p = mpc::boolParam(id, "Map", false);
			else if (i == kClear || i == kDemo || (i >= kPoolVis0 && i < kVJack0)) p = mpc::boolParam(id, id, false);
			else if (i >= kVJack0 && i < kPool0) p = mpc::intParam(id, id, 0, geo::kNumFrames - 1, 0);
			else p = mpc::floatParam(id, id, 0.f, 1.f, 0.f, "", 3);
			p.automatable = false;
			addParam(p);
		}
		pushed_.assign(size_t(geo::kNumParams), -1.f);
		want_.assign(size_t(geo::kNumParams), 0.f);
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

	void parameterChanged(int index, float plain) override
	{
		if (t_pushing == index)
			return;
		if (index == kTCx || index == kTCy) {
			touchSeq_.fetch_add(1);
			touchEvents_.fetch_add(1);
			return;
		}
		if (index == kClear && plain >= 0.5f) clearReq_.store(true);
		if (index == kDemo && plain >= 0.5f) demoReq_.store(true);
		if (index == kCaseView) caseReq_.store(true);
		if (index == kMode || index == kCables || index == kMap) framesDirty_.store(true);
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
		std::string s = "patchlab2;";
		for (const Cable &c : cables_)
			s += std::to_string(c.a) + "," + std::to_string(c.b) + "," + std::to_string(c.colour) + ";";
		out.assign(s.begin(), s.end());
	}

	void loadExtraState(const uint8_t *data, size_t size) override
	{
		std::string s(reinterpret_cast<const char *>(data), size);
		if (s.compare(0, 10, "patchlab2;") != 0)
			return;
		std::vector<Cable> v;
		size_t at = 10;
		while (at < s.size()) {
			const size_t end = s.find(';', at);
			if (end == std::string::npos) break;
			Cable c{};
			if (std::sscanf(s.c_str() + at, "%d,%d,%d", &c.a, &c.b, &c.colour) == 3 && c.a >= 0 && c.a < geo::kNumJacks && c.b >= 0 &&
			    c.b < geo::kNumJacks && c.colour >= 0 && c.colour < geo::kNumColours)
				v.push_back(c);
			at = end + 1;
		}
		std::lock_guard<std::mutex> l(mu_);
		cables_ = v;
		framesDirty_.store(true);
		reload_.store(true);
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
	static void toPixel(float x, float y, float &px, float &py) { px = x * kW; py = (1.f - y) * kH; }   // the XYPad's y is 0 at the bottom
	static void toValue(float px, float py, float &x, float &y)
	{
		x = mpc::clamp(px / kW, 0.f, 1.f);
		y = 1.f - mpc::clamp(py / kH, 0.f, 1.f);
	}
	static int caseOf(int j) { return geo::kJacks[j].caseNo; }
	static bool shown(int j, int c) { return j >= 0 && caseOf(j) == c && geo::kJacks[j].x >= 0.f; }
	static int nearestJack(int c, float px, float py, float r)
	{
		int best = -1;
		float bd = r * r;
		for (int j = 0; j < geo::kNumJacks; ++j) {
			if (!shown(j, c)) continue;
			const float dx = geo::kJacks[j].x - px, dy = geo::kJacks[j].y - py;
			const float d = dx * dx + dy * dy;
			if (d < bd) { bd = d; best = j; }
		}
		return best;
	}
	static int dirIndex(float dx, float dy)
	{
		if (dx == 0.f && dy == 0.f) return geo::kNumDirs / 4;   // straight down
		const int k = int(std::lround(std::atan2(dy, dx) / (2.f * 3.14159265f / float(geo::kNumDirs))));
		return ((k % geo::kNumDirs) + geo::kNumDirs) % geo::kNumDirs;
	}
	// the direction a plug's cable leaves jack j towards jack o: along the line, or towards the other case's edge
	static int dirTo(int j, int o)
	{
		if (caseOf(o) != caseOf(j)) return caseOf(o) > caseOf(j) ? 0 : geo::kNumDirs / 2;
		return dirIndex(geo::kJacks[o].x - geo::kJacks[j].x, geo::kJacks[o].y - geo::kJacks[j].y);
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
		float x = 0, y = 0, downX = 0, downY = 0;
		long long downMs = 0;
		int startJack = -1;
		bool lifted = false, pickedUp = false;
		int fixedJack = -1, colour = 0, hover = -1;
		int moves = 0;
		long long edgeSince = 0;
		bool edgeArmed = true;
	};

	void begin(float px, float py)
	{
		g_ = Gesture{};
		g_.active = true;
		g_.x = g_.downX = px;
		g_.y = g_.downY = py;
		g_.downMs = nowMs();
		g_.startJack = nearestJack(caseShown_, px, py, geo::kHitR[caseShown_]);
		logf("down case %d px %.0f %.0f jack %s", caseShown_ + 1, px, py, jackName(g_.startJack).c_str());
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
			chained_.clear();
			g_.fixedJack = c.a == j ? c.b : c.a;
			g_.colour = c.colour;
			g_.pickedUp = true;
			chainsDirty_ = true;
		} else {
			g_.fixedJack = j;
			g_.colour = nextColour_;
			nextColour_ = (nextColour_ + 1) % geo::kNumColours;
		}
		g_.lifted = true;
		sel_ = -1;
		far_.clear();
	}

	void showCase(int to)
	{
		caseShown_ = to;
		framesDirty_.store(true);
		chainsDirty_ = true;
		heldDirty_ = true;
		for (int c = 0; c < geo::kNumColours; ++c)
			pushValue(kPoolVis0 + c, 0.f);   // the old case's chains go at once
	}

	void flipCase(int to)
	{
		pushValue(kCaseView, float(to));
		showCase(to);
		logf("flip to case %d", to + 1);
		clickReq_.store(3);
	}

	void dragTo(float px, float py)
	{
		const float lift = getBool(kLift) ? std::fmin(kPlugLift, py - 6.f) : 0.f;
		float qx = px, qy = py - lift;
		g_.hover = nearestJack(caseShown_, qx, qy, geo::kHitR[caseShown_] * 1.4f);
		if (g_.hover == g_.fixedJack) g_.hover = -1;
		if (g_.hover >= 0) {   // snap into the jack under the finger
			qx = geo::kJacks[g_.hover].x;
			qy = geo::kJacks[g_.hover].y;
		}
		if (g_.lifted) {
			float vx, vy;
			toValue(qx, qy, vx, vy);
			pushValue(kDragX, vx);
			pushValue(kDragY, vy);
			pushValue(kDragCol, float(g_.colour + 1));
			plugX_ = qx;
			plugY_ = qy;
			framesDirty_.store(true);
			heldDirty_ = true;
		}
		// hold the plug (or a selection) at a side of the page to go to the other case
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

	void move(float px, float py)
	{
		g_.x = px;
		g_.y = py;
		++g_.moves;
		const float dx = px - g_.downX, dy = py - g_.downY;
		if (!g_.lifted && getInt(kMode) != 2 && g_.startJack >= 0 && dx * dx + dy * dy > kDragStart * kDragStart)
			lift();
		if (g_.lifted || sel_ >= 0)
			dragTo(px, py);
	}

	void connect(int a, int b, int colour)   // mu_ held
	{
		cables_.push_back({a, b, colour});
		chained_.clear();
		chainsDirty_ = true;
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
			pushValue(kDragCol, 0.f);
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
		heldDirty_ = true;
	}

	void onTouch()
	{
		const float rx = get(kTCx), ry = get(kTCy);
		const bool resetX = rx == 0.f, resetY = ry == 0.f;
		if (resetX && resetY) {           // ResetOnGestureEnd puts both at the minimum when the finger lifts
			if (g_.active) release("reset");
			return;
		}
		if (resetX || resetY)             // half of a reset: wait for the other one
			return;
		float px, py;
		toPixel(rx, ry, px, py);
		lastPx_[0] = px; lastPx_[1] = py;
		if (g_.active) {
			const float dx = px - g_.x, dy = py - g_.y;
			if (dx * dx + dy * dy > 220.f * 220.f) {   // a jump: the release was lost, this is a new touch
				release("jump");
				begin(px, py);
			} else {
				move(px, py);
			}
		} else {
			begin(px, py);
		}
	}

	// ---- cables as chains ----------------------------------------------------------------------------------------------------
	struct Curve {   // a hanging cable: a quadratic curve whose middle sags with its length
		static constexpr int kSeg = 32;
		float x0, y0, cx, cy, x1, y1;
		float at[kSeg + 1];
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
			y = std::fmin(kH - 5.f, u * u * y0 + 2 * u * t * cy + t * t * y1);
		}
		float length() const { return at[kSeg]; }
		void along(float s, float &x, float &y) const   // the point s pixels along the cable
		{
			int i = 1;
			while (i < kSeg && at[i] < s) ++i;
			const float seg = at[i] - at[i - 1];
			const float f = seg > 0.f ? mpc::clamp((s - at[i - 1]) / seg, 0.f, 1.f) : 0.f;
			point((float(i - 1) + f) / kSeg, x, y);
		}
	};
	// add the on-screen curve of a cable between a and b on the case shown (false if neither end is on it)
	bool curveFor(int a, int b, std::vector<Curve> &out) const
	{
		const bool sa = shown(a, caseShown_), sb = shown(b, caseShown_);
		if (!sa && !sb) return false;
		const int j = sa ? a : b, o = sa ? b : a;
		const float x0 = geo::kJacks[j].x, y0 = geo::kJacks[j].y;
		if (sa && sb)
			out.emplace_back(x0, y0, geo::kJacks[o].x, geo::kJacks[o].y);
		else   // to the side the other case is on
			out.emplace_back(x0, y0, caseOf(o) > caseShown_ ? kW - 6.f : 6.f, std::fmin(kH - 40.f, y0 + 90.f));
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

	// share each colour's pool between its cables (newest first) by length; sets which cables are drawn (chained_)
	void layoutChains()
	{
		const bool on = getInt(kCables) == 1 || getBool(kMap);
		std::lock_guard<std::mutex> l(mu_);
		chained_.assign(cables_.size(), false);
		int drawn = 0, left = 0;
		for (int col = 0; col < geo::kNumColours; ++col) {
			std::vector<Curve> curves;
			float total = 0.f;
			for (int c = int(cables_.size()) - 1; on && c >= 0; --c) {
				const Cable &k = cables_[size_t(c)];
				if (k.colour != col || !curveFor(k.a, k.b, curves)) continue;
				const float len = curves.back().length();
				if ((total + len) / geo::kPool > kMaxSpacing) { curves.pop_back(); ++left; continue; }
				total += len;
				chained_[size_t(c)] = true;
				++drawn;
			}
			int used = 0;
			float before = 0.f;
			for (size_t n = 0; n < curves.size(); ++n) {
				const Curve &cv = curves[n];
				before += cv.length();
				const int end = n + 1 == curves.size() ? geo::kPool : int(std::lround(geo::kPool * before / total));
				const int cnt = end - used;
				// no denser than a puck every 5 px: spare pucks park under the cable's last one
				const int dense = std::min(cnt, std::max(2, int(cv.length() / 5.f) + 1));
				for (int i = 0; i < cnt; ++i) {
					float x, y;
					cv.along(cv.length() * float(std::min(i, dense - 1)) / float(std::max(1, dense - 1)), x, y);
					setPuck(kPool0, col, geo::kPool, used + i, x, y, false);
				}
				used = end;
			}
			poolWanted_[col] = !curves.empty();
			if (!poolWanted_[col]) pushValue(kPoolVis0 + col, 0.f);
		}
		if (on) logf("chains: %d drawn, %d left as tails, case %d", drawn, left, caseShown_ + 1);
		chainStart_ = nowMs();
		chainPushes_ = 0;
		pumping_ = true;
	}

	// send the chain positions at a bounded rate; a colour's chain appears once its pucks are all in place
	void pump(long long now)
	{
		budget_ = std::min(float(kPaceBurst), budget_ + float(now - lastPump_) * kPaceHz / 1000.f);
		lastPump_ = now;
		if (!pumping_) return;
		for (int col = 0; col < geo::kNumColours; ++col) {
			if (!poolWanted_[col]) continue;
			const int from = kPool0 + 2 * col * geo::kPool;
			for (int i = from; i < from + 2 * geo::kPool; ++i) {
				if (pushed_[size_t(i)] == param(i).toNormalised(want_[size_t(i)])) continue;
				if (budget_ < 1.f) return;
				pushValue(i, want_[size_t(i)]);
				budget_ -= 1.f;
				++chainPushes_;
			}
			pushValue(kPoolVis0 + col, 1.f);
		}
		pumping_ = false;
		if (chainPushes_) logf("chains placed: %d pushes in %lld ms", chainPushes_, now - chainStart_);
	}

	// the cable in the finger
	void updateHeld()
	{
		int col = -1;
		if (g_.lifted) {
			const int j = g_.fixedJack;
			const bool here = shown(j, caseShown_);
			const float x0 = here ? geo::kJacks[j].x : (caseShown_ > caseOf(j) ? 6.f : kW - 6.f);
			const float y0 = here ? geo::kJacks[j].y : std::fmin(kH - 40.f, geo::kJacks[j].y + 90.f);
			const Curve cv(x0, y0, plugX_, plugY_);
			col = g_.colour;
			for (int i = 0; i < geo::kHeld; ++i) {
				float x, y;
				cv.along(cv.length() * float(i) / float(geo::kHeld - 1), x, y);
				setPuck(kHeld0, col, geo::kHeld, i, x, y, true);
			}
		}
		for (int c = 0; c < geo::kNumColours; ++c)
			pushValue(kHeldVis0 + c, c == col ? 1.f : 0.f);
	}

	void updateFrames()
	{
		std::vector<int> frame(size_t(geo::kNumJacks), 0);
		std::vector<int> count(size_t(geo::kNumJacks), 0);
		{
			std::lock_guard<std::mutex> l(mu_);
			for (size_t n = 0; n < cables_.size(); ++n) {
				const Cable &c = cables_[n];
				const bool plain = n < chained_.size() && chained_[n];
				for (int e = 0; e < 2; ++e) {
					const int j = e ? c.b : c.a, o = e ? c.a : c.b;
					if (++count[size_t(j)] == 1)
						frame[size_t(j)] = plain ? geo::kFrPlain + c.colour : geo::kFrSingle + c.colour * geo::kNumDirs + dirTo(j, o);
					else
						frame[size_t(j)] = (plain ? geo::kFrStackPlain : geo::kFrStack) + c.colour;
				}
			}
			if (g_.lifted) {   // the held cable is drawn as a chain: its fixed end is a plug alone
				const int j = g_.fixedJack;
				frame[size_t(j)] = (++count[size_t(j)] == 1 ? geo::kFrPlain : geo::kFrStackPlain) + g_.colour;
				if (g_.hover >= 0)
					frame[size_t(g_.hover)] = count[size_t(g_.hover)] ? geo::kFrStackPlain + g_.colour : geo::kFrHover;
			}
			for (int o : far_) frame[size_t(o)] = geo::kFrHover;
			if (sel_ >= 0) frame[size_t(sel_)] = geo::kFrSel;
		}
		for (int k = 0; k < geo::kJacksPerCase; ++k)   // the jacks show the case on screen
			pushValue(kVJack0 + k, float(frame[size_t(caseShown_ * geo::kJacksPerCase + k)]));
	}

	void demoPatch()   // 12 cables on the case shown and one to the other case, to compare the looks
	{
		std::vector<int> on;
		for (int j = 0; j < geo::kNumJacks; ++j)
			if (shown(j, caseShown_)) on.push_back(j);
		const int n = int(on.size());
		std::lock_guard<std::mutex> l(mu_);
		cables_.clear();
		chained_.clear();
		for (int i = 0; i < 12; ++i)
			cables_.push_back({on[size_t((i * 17 + 3) % n)], on[size_t((i * 29 + 41) % n)], i % geo::kNumColours});
		for (int j = 0; j < geo::kNumJacks; ++j)
			if (shown(j, 1 - caseShown_)) { cables_.push_back({on[size_t(n / 2)], j, 0}); break; }
		sel_ = -1;
		far_.clear();
		chainsDirty_ = true;
		logf("demo patch on case %d", caseShown_ + 1);
	}

	void workerMain()
	{
		long long lastStat = nowMs(), lastStatus = 0;
		lastPump_ = lastStat;
		int lastView = -1;
		while (!quit_.load()) {
			std::this_thread::sleep_for(std::chrono::milliseconds(4));
			const long long now = nowMs();
			const unsigned s = touchSeq_.load();
			if (s != lastSeq_) { lastSeq_ = s; onTouch(); }
			if (caseReq_.exchange(false)) {   // CASE 1 / CASE 2 keys
				const int c = getInt(kCaseView);
				if (c != caseShown_) {
					pushed_[size_t(kCaseView)] = param(kCaseView).toNormalised(float(c));
					showCase(c);
					logf("case key: case %d", c + 1);
				}
			}
			if (clearReq_.exchange(false)) {
				{
					std::lock_guard<std::mutex> l(mu_);
					cables_.clear();
					chained_.clear();
					sel_ = -1;
					far_.clear();
				}
				chainsDirty_ = true;
				logf("clear");
			}
			if (demoReq_.exchange(false)) demoPatch();
			const int view = getInt(kCables) * 2 + (getBool(kMap) ? 1 : 0);
			if (view != lastView) {
				lastView = view;
				chainsDirty_ = true;
				logf("view: %s%s", getInt(kCables) ? "full" : "tails", getBool(kMap) ? " + map" : "");
			}
			if (reload_.exchange(false)) chainsDirty_ = true;
			if (chainsDirty_) { chainsDirty_ = false; layoutChains(); framesDirty_.store(true); }
			if (framesDirty_.exchange(false)) updateFrames();
			if (heldDirty_ && now - lastHeld_ >= kHeldMs) { heldDirty_ = false; lastHeld_ = now; updateHeld(); }
			pump(now);
			if (now - lastStat >= 1000) {
				const int te = touchEvents_.exchange(0);
				if (te || pushes_ > 1)
					logf("stats: touch %d/s, pushes %d/s, cables %d", te, pushes_, int(cables_.size()));
				char buf[200];
				std::snprintf(buf, sizeof buf, "px %.0f %.0f | push %d/s | cables %d | %s", lastPx_[0], lastPx_[1], pushes_,
				              int(cables_.size()), lastRelease_);
				std::string st = buf;
				if (sel_ >= 0) {
					st = "selected " + jackName(sel_);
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

	std::mutex mu_, statusMu_;
	std::vector<float> pushed_, want_;
	std::vector<Cable> cables_;
	std::vector<bool> chained_;
	Gesture g_;
	int sel_ = -1, nextColour_ = 0;
	float plugX_ = 0, plugY_ = 0;
	float lastPx_[2] = {0, 0};
	const char *lastRelease_ = "-";
	std::atomic<unsigned> touchSeq_{0};
	unsigned lastSeq_ = 0;
	std::vector<int> far_;
	int caseShown_ = 0;
	std::atomic<bool> caseReq_{false}, clearReq_{false}, demoReq_{false}, framesDirty_{true}, reload_{false}, quit_{false};
	std::atomic<int> touchEvents_{0}, clickReq_{0};
	bool chainsDirty_ = true, heldDirty_ = true, pumping_ = false, statusDirty_ = true;
	bool poolWanted_[geo::kNumColours] = {};
	float budget_ = 0.f;
	int pushes_ = 0, chainPushes_ = 0, statusCounter_ = 0, logLines_ = 0;
	long long t0_ = 0, lastPump_ = 0, lastHeld_ = 0, chainStart_ = 0;
	std::string status_ = "Patch Lab", logPath_;
	FILE *log_ = nullptr;
	std::thread worker_;
	double sr_ = 44100.0, blipHz_ = 1000.0, blipPhase_ = 0;
	int blipLeft_ = 0;
};

} // namespace

extern "C" MPC_EXPORT AEffect *VSTPluginMain(audioMasterCallback host)
{
	if (host != nullptr && host(nullptr, audioMasterVersion, 0, 0, nullptr, 0.0f) == 0)
		return nullptr;
	return mpc::detail::createEffect(new PatchLab(), host);
}
