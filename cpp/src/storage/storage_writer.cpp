#include "monitor/storage/storage_writer.hpp"

namespace monitor::storage {

StorageWriter::StorageWriter(StorageCallback callback, std::size_t batch_size)
    : callback_(std::move(callback)),
      batch_size_(batch_size),
      breaker_(5, std::chrono::seconds{30}) {}

void StorageWriter::enqueue_event(core::Event event) {
  std::lock_guard lock(mutex_);
  event_batch_.push_back(std::move(event));
  if (event_batch_.size() >= batch_size_) flush();
}

void StorageWriter::enqueue_metrics(
    std::vector<aggregation::WindowMetrics> metrics) {
  std::lock_guard lock(mutex_);
  metrics_batch_.insert(metrics_batch_.end(), metrics.begin(), metrics.end());
  if (metrics_batch_.size() >= batch_size_) flush();
}

void StorageWriter::flush() {
  if (!breaker_.allow_request()) return;
  std::vector<core::Event> events;
  std::vector<aggregation::WindowMetrics> metrics;
  {
    std::lock_guard lock(mutex_);
    events.swap(event_batch_);
    metrics.swap(metrics_batch_);
  }
  if (events.empty() && metrics.empty()) return;
  if (callback_(events, metrics)) {
    breaker_.record_success();
  } else {
    breaker_.record_failure();
  }
}

util::CircuitBreaker& StorageWriter::circuit_breaker() { return breaker_; }

std::size_t StorageWriter::pending_count() const {
  std::lock_guard lock(mutex_);
  return event_batch_.size() + metrics_batch_.size();
}

}  // namespace monitor::storage
