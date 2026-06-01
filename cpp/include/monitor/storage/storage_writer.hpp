#pragma once

#include "monitor/aggregation/sliding_window_aggregator.hpp"
#include "monitor/core/event.hpp"
#include "monitor/util/circuit_breaker.hpp"

#include <functional>
#include <mutex>
#include <vector>

namespace monitor::storage {

using StorageCallback = std::function<bool(
    const std::vector<core::Event>& events,
    const std::vector<aggregation::WindowMetrics>& metrics)>;

class StorageWriter {
 public:
  explicit StorageWriter(StorageCallback callback,
                         std::size_t batch_size = 100);

  void enqueue_event(core::Event event);
  void enqueue_metrics(std::vector<aggregation::WindowMetrics> metrics);
  void flush();
  [[nodiscard]] util::CircuitBreaker& circuit_breaker();
  [[nodiscard]] std::size_t pending_count() const;

 private:
  StorageCallback callback_;
  std::size_t batch_size_;
  util::CircuitBreaker breaker_;
  mutable std::mutex mutex_;
  std::vector<core::Event> event_batch_;
  std::vector<aggregation::WindowMetrics> metrics_batch_;
};

}  // namespace monitor::storage
