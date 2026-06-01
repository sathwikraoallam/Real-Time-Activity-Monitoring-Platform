#pragma once

#include <atomic>
#include <cstdint>
#include <mutex>
#include <vector>

namespace monitor::aggregation {

class LatencyHistogram {
 public:
  explicit LatencyHistogram(std::size_t bucket_count = 100);

  void record(double latency_ms);
  [[nodiscard]] double percentile(double p) const;
  [[nodiscard]] double p50() const { return percentile(0.50); }
  [[nodiscard]] double p95() const { return percentile(0.95); }
  [[nodiscard]] double p99() const { return percentile(0.99); }
  [[nodiscard]] std::uint64_t count() const;
  void reset();

 private:
  std::size_t bucket_count_;
  mutable std::mutex mutex_;
  std::vector<double> samples_;
  std::atomic<std::uint64_t> total_count_{0};
};

}  // namespace monitor::aggregation
