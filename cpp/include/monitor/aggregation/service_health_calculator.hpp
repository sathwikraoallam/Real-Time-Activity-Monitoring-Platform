#pragma once

#include "monitor/aggregation/sliding_window_aggregator.hpp"

#include <string>
#include <vector>

namespace monitor::aggregation {

struct ServiceHealth {
  std::string service;
  double score{100.0};
  double error_rate{0.0};
  double latency_p99_ms{0.0};
  double throughput_eps{0.0};
  bool silent{false};
  std::string status;  // healthy | degraded | critical | silent
};

class ServiceHealthCalculator {
 public:
  [[nodiscard]] std::vector<ServiceHealth> compute(
      const std::vector<WindowMetrics>& metrics,
      std::chrono::seconds silence_threshold = std::chrono::seconds{120}) const;
};

}  // namespace monitor::aggregation
