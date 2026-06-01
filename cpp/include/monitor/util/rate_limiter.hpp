#pragma once

#include <atomic>
#include <chrono>
#include <cstdint>
#include <mutex>

namespace monitor::util {

class RateLimiter {
 public:
  RateLimiter(double requests_per_second, std::uint64_t burst);

  [[nodiscard]] bool try_acquire(std::uint64_t tokens = 1);
  void reset();

 private:
  double rate_;
  std::uint64_t burst_;
  std::atomic<double> tokens_;
  std::chrono::steady_clock::time_point last_refill_;
  mutable std::mutex mutex_;
};

}  // namespace monitor::util
