#include "monitor/aggregation/latency_histogram.hpp"

#include <algorithm>
#include <cmath>

namespace monitor::aggregation {

LatencyHistogram::LatencyHistogram(std::size_t bucket_count)
    : bucket_count_(bucket_count) {
  samples_.reserve(bucket_count_ * 100);
}

void LatencyHistogram::record(double latency_ms) {
  std::lock_guard lock(mutex_);
  samples_.push_back(latency_ms);
  if (samples_.size() > bucket_count_ * 1000) {
    samples_.erase(samples_.begin(),
                   samples_.begin() + static_cast<std::ptrdiff_t>(samples_.size() / 2));
  }
  total_count_.fetch_add(1, std::memory_order_relaxed);
}

double LatencyHistogram::percentile(double p) const {
  std::lock_guard lock(mutex_);
  if (samples_.empty()) return 0.0;
  auto sorted = samples_;
  std::sort(sorted.begin(), sorted.end());
  const auto idx = static_cast<std::size_t>(
      std::floor(p * static_cast<double>(sorted.size() - 1)));
  return sorted[std::min(idx, sorted.size() - 1)];
}

std::uint64_t LatencyHistogram::count() const {
  return total_count_.load(std::memory_order_relaxed);
}

void LatencyHistogram::reset() {
  std::lock_guard lock(mutex_);
  samples_.clear();
  total_count_.store(0, std::memory_order_relaxed);
}

}  // namespace monitor::aggregation
