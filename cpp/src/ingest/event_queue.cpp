#include "monitor/ingest/event_queue.hpp"

namespace monitor::ingest {

EventQueue::EventQueue(std::size_t capacity, core::DropPolicy policy)
    : capacity_(capacity), policy_(policy) {}

EnqueueResult EventQueue::enqueue(core::Event event) {
  EnqueueResult result;
  std::unique_lock lock(mutex_);
  if (shutdown_.load()) {
    result.reason = "queue shutdown";
    return result;
  }

  result.queue_depth = queue_.size();

  if (queue_.size() < capacity_) {
    queue_.push_back(std::move(event));
    result.accepted = true;
    result.queue_depth = queue_.size();
    not_empty_.notify_one();
    return result;
  }

  switch (policy_) {
    case core::DropPolicy::kDropOldest:
      queue_.pop_front();
      queue_.push_back(std::move(event));
      dropped_.fetch_add(1, std::memory_order_relaxed);
      result.accepted = true;
      result.dropped = true;
      result.reason = "dropped oldest";
      not_empty_.notify_one();
      break;
    case core::DropPolicy::kDropNewest:
      dropped_.fetch_add(1, std::memory_order_relaxed);
      result.dropped = true;
      result.reason = "dropped newest";
      break;
    case core::DropPolicy::kBlock:
      not_full_.wait(lock, [this] {
        return shutdown_.load() || queue_.size() < capacity_;
      });
      if (shutdown_.load()) {
        result.reason = "queue shutdown during block";
        return result;
      }
      queue_.push_back(std::move(event));
      result.accepted = true;
      not_empty_.notify_one();
      break;
  }

  result.queue_depth = queue_.size();
  return result;
}

std::optional<core::Event> EventQueue::dequeue() {
  std::unique_lock lock(mutex_);
  not_empty_.wait(lock, [this] { return shutdown_.load() || !queue_.empty(); });
  if (queue_.empty()) return std::nullopt;
  auto event = std::move(queue_.front());
  queue_.pop_front();
  not_full_.notify_one();
  return event;
}

std::optional<core::Event> EventQueue::try_dequeue() {
  std::lock_guard lock(mutex_);
  if (queue_.empty()) return std::nullopt;
  auto event = std::move(queue_.front());
  queue_.pop_front();
  not_full_.notify_one();
  return event;
}

std::size_t EventQueue::depth() const {
  std::lock_guard lock(mutex_);
  return queue_.size();
}

std::size_t EventQueue::capacity() const { return capacity_; }

std::uint64_t EventQueue::dropped_count() const {
  return dropped_.load(std::memory_order_relaxed);
}

void EventQueue::shutdown() {
  shutdown_.store(true);
  not_empty_.notify_all();
  not_full_.notify_all();
}

bool EventQueue::is_shutdown() const { return shutdown_.load(); }

}  // namespace monitor::ingest
