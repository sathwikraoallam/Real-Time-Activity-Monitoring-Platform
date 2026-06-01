#pragma once

#include "monitor/core/event.hpp"
#include "monitor/core/types.hpp"

#include <atomic>
#include <condition_variable>
#include <cstddef>
#include <cstdint>
#include <deque>
#include <mutex>
#include <optional>

namespace monitor::ingest {

struct EnqueueResult {
  bool accepted{false};
  bool dropped{false};
  std::size_t queue_depth{0};
  std::string reason;
};

class EventQueue {
 public:
  EventQueue(std::size_t capacity, core::DropPolicy policy);

  EnqueueResult enqueue(core::Event event);
  [[nodiscard]] std::optional<core::Event> dequeue();
  [[nodiscard]] std::optional<core::Event> try_dequeue();
  [[nodiscard]] std::size_t depth() const;
  [[nodiscard]] std::size_t capacity() const;
  [[nodiscard]] std::uint64_t dropped_count() const;
  void shutdown();
  [[nodiscard]] bool is_shutdown() const;

 private:
  std::size_t capacity_;
  core::DropPolicy policy_;
  mutable std::mutex mutex_;
  std::condition_variable not_empty_;
  std::condition_variable not_full_;
  std::deque<core::Event> queue_;
  std::atomic<std::uint64_t> dropped_{0};
  std::atomic<bool> shutdown_{false};
};

}  // namespace monitor::ingest
