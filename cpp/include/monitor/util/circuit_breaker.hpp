#pragma once

#include <atomic>
#include <chrono>
#include <cstdint>
#include <mutex>

namespace monitor::util {

enum class CircuitState : std::uint8_t {
  kClosed = 0,
  kOpen = 1,
  kHalfOpen = 2,
};

class CircuitBreaker {
 public:
  CircuitBreaker(std::uint32_t failure_threshold,
                 std::chrono::milliseconds open_duration);

  [[nodiscard]] bool allow_request();
  void record_success();
  void record_failure();
  [[nodiscard]] CircuitState state() const;

 private:
  std::uint32_t failure_threshold_;
  std::chrono::milliseconds open_duration_;
  std::atomic<CircuitState> state_{CircuitState::kClosed};
  std::atomic<std::uint32_t> failure_count_{0};
  std::chrono::steady_clock::time_point opened_at_;
  mutable std::mutex mutex_;
};

}  // namespace monitor::util
