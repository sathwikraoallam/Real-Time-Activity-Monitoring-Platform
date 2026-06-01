#include "monitor/aggregation/service_health_calculator.hpp"

#include "monitor/core/types.hpp"

namespace monitor::aggregation {

std::vector<ServiceHealth> ServiceHealthCalculator::compute(
    const std::vector<WindowMetrics>& metrics,
    std::chrono::seconds silence_threshold) const {
  std::map<std::string, ServiceHealth> by_service;
  const auto now = std::chrono::system_clock::now();

  for (const auto& m : metrics) {
    if (m.window != core::WindowDuration::k1Minute) continue;
    auto& h = by_service[m.service];
    h.service = m.service;
    h.score = m.health_score;
    h.error_rate = m.error_rate;
    h.latency_p99_ms = m.latency_p99_ms;
    h.throughput_eps = m.throughput_eps;
    h.silent = m.throughput_eps < 0.001 &&
               (now - m.window_start) > silence_threshold;
    if (h.score >= 80.0) h.status = "healthy";
    else if (h.score >= 50.0) h.status = "degraded";
    else if (h.silent) h.status = "silent";
    else h.status = "critical";
  }

  std::vector<ServiceHealth> result;
  result.reserve(by_service.size());
  for (auto& [_, h] : by_service) {
    result.push_back(std::move(h));
  }
  return result;
}

}  // namespace monitor::aggregation
