#pragma once

#include "monitor/core/event.hpp"

#include <deque>
#include <mutex>
#include <string>
#include <vector>

namespace monitor::storage {

struct DeadLetterEntry {
  core::Event event;
  std::string reason;
  std::chrono::system_clock::time_point enqueued_at{};
};

class DeadLetterQueue {
 public:
  void push(core::Event event, std::string reason);
  [[nodiscard]] std::vector<DeadLetterEntry> drain(std::size_t max_count = 100);
  [[nodiscard]] std::size_t size() const;

 private:
  mutable std::mutex mutex_;
  std::deque<DeadLetterEntry> entries_;
  static constexpr std::size_t kMaxSize = 10000;
};

}  // namespace monitor::storage
