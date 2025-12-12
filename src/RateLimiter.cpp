#include "RateLimiter.h"

RateLimiter::RateLimiter(int rps, int burst)
    : rps_(rps), burst_(burst),
      lastCleanup_(std::chrono::steady_clock::now())
{}

bool RateLimiter::allow(const std::string& ip) {
    using namespace std::chrono;

    auto now = steady_clock::now();
    std::lock_guard<std::mutex> lock(mtx_);

    cleanupIfNeeded();

    auto& b = buckets_[ip];
    if (b.last.time_since_epoch().count() == 0) {
        b.last = now;
        b.tokens = burst_;
    }

    double elapsed = duration<double>(now - b.last).count();
    b.last = now;

    b.tokens += elapsed * rps_;
    if (b.tokens > burst_) b.tokens = burst_;

    if (b.tokens >= 1.0) {
        b.tokens -= 1.0;
        return true;
    }
    return false;
}

void RateLimiter::cleanupIfNeeded() {
    using namespace std::chrono;

    auto now = steady_clock::now();
    auto diff = duration_cast<seconds>(now - lastCleanup_);
    if (diff.count() < 30) return;

    lastCleanup_ = now;

    for (auto it = buckets_.begin(); it != buckets_.end(); ) {
        auto idle = duration_cast<seconds>(now - it->second.last).count();
        if (idle > 300) it = buckets_.erase(it);
        else ++it;
    }
}
