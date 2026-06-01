#include "monitor/util/rate_limiter.hpp"

namespace monitor::util {

RateLimiter::RateLimiter(double requests_per_second, std::uint64_t burst)
    : rate_(requests_per_second),
      burst_(burst),
      tokens_(static_cast<double>(burst)),
      last_refill_(std::chrono::steady_clock::now()) {}

bool RateLimiter::try_acquire(std::uint64_t tokens) {
  std::lock_guard lock(mutex_);
  const auto now = std::chrono::steady_clock::now();
  const auto elapsed =
      std::chrono::duration<double>(now - last_refill_).count();
  const auto refill = elapsed * rate_;
  double current = tokens_.load(std::memory_order_relaxed) + refill;
  if (current > static_cast<double>(burst_)) {
    current = static_cast<double>(burst_);
  }
  if (current < static_cast<double>(tokens)) {
    tokens_.store(current, std::memory_order_relaxed);
    last_refill_ = now;
    return false;
  }
  current -= static_cast<double>(tokens);
  tokens_.store(current, std::memory_order_relaxed);
  last_refill_ = now;
  return true;
}

void RateLimiter::reset() {
  std::lock_guard lock(mutex_);
  tokens_.store(static_cast<double>(burst_), std::memory_order_relaxed);
  last_refill_ = std::chrono::steady_clock::now();
}

}  // namespace monitor::util
