#pragma once

#include "monitor/aggregation/latency_histogram.hpp"
#include "monitor/core/event.hpp"
#include "monitor/core/types.hpp"

#include <chrono>
#include <map>
#include <mutex>
#include <string>
#include <vector>

namespace monitor::aggregation {

struct WindowMetrics {
  core::WindowDuration window{};
  std::string service;
  std::chrono::system_clock::time_point window_start{};
  std::uint64_t event_count{0};
  std::uint64_t error_count{0};
  double throughput_eps{0.0};
  double error_rate{0.0};
  double latency_p50_ms{0.0};
  double latency_p95_ms{0.0};
  double latency_p99_ms{0.0};
  double health_score{100.0};
  std::uint64_t dropped_events{0};
  std::size_t queue_depth{0};
  double ingestion_lag_ms{0.0};
};

class SlidingWindowAggregator {
 public:
  void ingest(const core::Event& event, std::size_t queue_depth,
              std::uint64_t dropped, double ingestion_lag_ms);
  [[nodiscard]] std::vector<WindowMetrics> snapshot(
      const std::string& service = "") const;
  void tick(std::chrono::system_clock::time_point now);
  void reset();

 private:
  struct ServiceState {
    std::map<core::WindowDuration, WindowMetrics> windows;
    LatencyHistogram latency;
    std::chrono::system_clock::time_point last_event{};
    std::uint64_t events_in_window{0};
    std::uint64_t errors_in_window{0};
  };

  mutable std::mutex mutex_;
  std::map<std::string, ServiceState> services_;

  void rotate_windows(ServiceState& state,
                      std::chrono::system_clock::time_point now);
  static double compute_health(double error_rate, double p99_ms,
                               double throughput_eps, bool silent);
};

}  // namespace monitor::aggregation
