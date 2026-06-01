#include "monitor/util/circuit_breaker.hpp"

namespace monitor::util {

CircuitBreaker::CircuitBreaker(std::uint32_t failure_threshold,
                               std::chrono::milliseconds open_duration)
    : failure_threshold_(failure_threshold), open_duration_(open_duration) {}

bool CircuitBreaker::allow_request() {
  const auto state = state_.load(std::memory_order_acquire);
  if (state == CircuitState::kClosed) return true;
  if (state == CircuitState::kOpen) {
    std::lock_guard lock(mutex_);
    const auto now = std::chrono::steady_clock::now();
    if (now - opened_at_ >= open_duration_) {
      state_.store(CircuitState::kHalfOpen, std::memory_order_release);
      return true;
    }
    return false;
  }
  return true;  // half-open allows probe
}

void CircuitBreaker::record_success() {
  failure_count_.store(0, std::memory_order_relaxed);
  state_.store(CircuitState::kClosed, std::memory_order_release);
}

void CircuitBreaker::record_failure() {
  const auto count =
      failure_count_.fetch_add(1, std::memory_order_relaxed) + 1;
  if (count >= failure_threshold_) {
    std::lock_guard lock(mutex_);
    opened_at_ = std::chrono::steady_clock::now();
    state_.store(CircuitState::kOpen, std::memory_order_release);
  }
}

CircuitState CircuitBreaker::state() const {
  return state_.load(std::memory_order_acquire);
}

}  // namespace monitor::util
