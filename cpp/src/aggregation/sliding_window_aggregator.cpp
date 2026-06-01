#include "monitor/aggregation/sliding_window_aggregator.hpp"

#include "monitor/core/types.hpp"

#include <algorithm>
#include <cmath>

namespace monitor::aggregation {

void SlidingWindowAggregator::ingest(const core::Event& event,
                                     std::size_t queue_depth,
                                     std::uint64_t dropped,
                                     double ingestion_lag_ms) {
  std::lock_guard lock(mutex_);
  auto& state = services_[event.source_service];
  state.last_event = event.timestamp;
  ++state.events_in_window;
  if (event.is_error()) ++state.errors_in_window;

  if (event.latency_ms) {
    state.latency.record(*event.latency_ms);
  }

  const core::WindowDuration windows[] = {
      core::WindowDuration::k10Seconds, core::WindowDuration::k1Minute,
      core::WindowDuration::k5Minutes, core::WindowDuration::k1Hour};

  for (const auto w : windows) {
    auto& m = state.windows[w];
    m.window = w;
    m.service = event.source_service;
    ++m.event_count;
    if (event.is_error()) ++m.error_count;
    m.dropped_events = dropped;
    m.queue_depth = queue_depth;
    m.ingestion_lag_ms = ingestion_lag_ms;
    m.latency_p50_ms = state.latency.p50();
    m.latency_p95_ms = state.latency.p95();
    m.latency_p99_ms = state.latency.p99();

    const auto secs = core::window_duration_seconds(w);
    m.throughput_eps = static_cast<double>(m.event_count) / static_cast<double>(secs);
    m.error_rate = m.event_count > 0
                       ? static_cast<double>(m.error_count) / static_cast<double>(m.event_count)
                       : 0.0;
    const auto silent =
        (std::chrono::system_clock::now() - state.last_event) > std::chrono::seconds{120};
    m.health_score = compute_health(m.error_rate, m.latency_p99_ms, m.throughput_eps, silent);
  }
}

std::vector<WindowMetrics> SlidingWindowAggregator::snapshot(
    const std::string& service) const {
  std::lock_guard lock(mutex_);
  std::vector<WindowMetrics> out;
  for (const auto& [svc, state] : services_) {
    if (!service.empty() && svc != service) continue;
    for (const auto& [_, m] : state.windows) {
      out.push_back(m);
    }
  }
  return out;
}

void SlidingWindowAggregator::tick(std::chrono::system_clock::time_point now) {
  std::lock_guard lock(mutex_);
  for (auto& [_, state] : services_) {
    rotate_windows(state, now);
  }
}

void SlidingWindowAggregator::reset() {
  std::lock_guard lock(mutex_);
  services_.clear();
}

void SlidingWindowAggregator::rotate_windows(
    ServiceState& state, std::chrono::system_clock::time_point now) {
  (void)now;
  state.events_in_window = 0;
  state.errors_in_window = 0;
  for (auto& [_, m] : state.windows) {
    m.event_count = 0;
    m.error_count = 0;
    m.window_start = now;
  }
  state.latency.reset();
}

double SlidingWindowAggregator::compute_health(double error_rate, double p99_ms,
                                               double throughput_eps, bool silent) {
  if (silent) return 0.0;
  double score = 100.0;
  score -= std::min(50.0, error_rate * 500.0);
  score -= std::min(30.0, p99_ms / 100.0);
  if (throughput_eps < 0.01) score -= 20.0;
  return std::max(0.0, std::min(100.0, score));
}

}  // namespace monitor::aggregation
