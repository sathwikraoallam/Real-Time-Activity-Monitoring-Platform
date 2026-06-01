#include "monitor/storage/dead_letter_queue.hpp"

namespace monitor::storage {

void DeadLetterQueue::push(core::Event event, std::string reason) {
  std::lock_guard lock(mutex_);
  if (entries_.size() >= kMaxSize) {
    entries_.pop_front();
  }
  entries_.push_back(DeadLetterEntry{
      .event = std::move(event),
      .reason = std::move(reason),
      .enqueued_at = std::chrono::system_clock::now(),
  });
}

std::vector<DeadLetterEntry> DeadLetterQueue::drain(std::size_t max_count) {
  std::lock_guard lock(mutex_);
  std::vector<DeadLetterEntry> out;
  while (!entries_.empty() && out.size() < max_count) {
    out.push_back(std::move(entries_.front()));
    entries_.pop_front();
  }
  return out;
}

std::size_t DeadLetterQueue::size() const {
  std::lock_guard lock(mutex_);
  return entries_.size();
}

}  // namespace monitor::storage
