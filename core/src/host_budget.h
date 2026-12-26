// How fast the plugin may tell the host about its own parameter changes.
//
// MPC copies each update to 16 listeners on a queue of 10240 messages (640 updates) that its main thread empties. While that thread is
// busy (adding a track, loading a project) nothing is taken off, and on a full queue MPC's audio thread waits for ever, holding the lock
// the main thread needs: MPC freezes (Live III, 2026-12-07 and 2026-12-26, read from the frozen process). So what matters is the number of
// updates that can be sent while the main thread is away, not only their rate. Updates over the budget wait in the plugin (RackPlugin's
// outbox). One budget for every instance in the process: they share the host's queue.
#pragma once
#include <algorithm>
#include <mutex>

namespace cm {

class HostBudget
{
public:
	static HostBudget &get() { static HostBudget b; return b; }
	// a new instance (a track being added, a project loading); a state loaded into a plugin that has been there for a while is not one
	void created(long long now) { std::lock_guard<std::mutex> l(mu_); refill(now); slowUntil_ = now + kSlowMs; madeAt_ = now; notUser_ = now + 1000; userUntil_ = 0; }
	void loaded(long long now)
	{
		std::lock_guard<std::mutex> l(mu_);
		refill(now);
		if (now < slowUntil_) slowUntil_ = std::max(slowUntil_, madeAt_ + kSlowMs > now ? now + kSlowMs : 0);
		if (now - loadedAt_ < 2000) slowUntil_ = std::max(slowUntil_, now + 1500); // one after another (the preset wheel): the main thread is busy
		loadedAt_ = now;
		notUser_ = std::max(notUser_, now + 300);
		userUntil_ = 0;
	}
	// the user touched the plugin's screen: the main thread is running. (Not just after a load: that sets the screen's parameters too)
	void user(long long now)
	{
		std::lock_guard<std::mutex> l(mu_);
		refill(now);
		if (now < notUser_) return;
		slowUntil_ = std::min(slowUntil_, now);
		userUntil_ = now + kUserMs;
	}
	bool take(long long now)
	{
		std::lock_guard<std::mutex> l(mu_);
		refill(now);
		if (tokens_ < 1.0) return false;
		tokens_ -= 1.0;
		return true;
	}

private:
	static constexpr int kBurst = 250;                                       // at most this many at once
	static constexpr int kSlow = 40, kIdle = 150, kUser = 2000;              // then per second: after a load, normally, while it is being used
	static constexpr long long kSlowMs = 10000, kUserMs = 2000;
	void refill(long long now)
	{
		if (now <= at_) return;
		const int rate = now < slowUntil_ ? kSlow : now < userUntil_ ? kUser : kIdle;
		tokens_ = std::min(double(kBurst), tokens_ + double(std::min(now - at_, 10000LL)) * rate / 1000.0);
		at_ = now;
	}
	std::mutex mu_;
	double tokens_ = kBurst;
	long long at_ = 0, slowUntil_ = 0, userUntil_ = 0, notUser_ = 0, madeAt_ = -kSlowMs, loadedAt_ = -kSlowMs;
};

} // namespace cm
