#pragma once

#include <atomic>
#include <cstddef>
#include <memory>
#include <optional>
#include <vector>

namespace monitor::util {

/// Single-producer single-consumer lock-free ring buffer.
template <typename T>
class SPSCQueue {
 public:
  explicit SPSCQueue(std::size_t capacity)
      : capacity_(capacity + 1),
        buffer_(capacity_),
        head_(0),
        tail_(0) {}

  [[nodiscard]] bool push(T item) {
    const auto tail = tail_.load(std::memory_order_relaxed);
    const auto next = (tail + 1) % capacity_;
    if (next == head_.load(std::memory_order_acquire)) {
      return false;
    }
    buffer_[tail] = std::move(item);
    tail_.store(next, std::memory_order_release);
    return true;
  }

  [[nodiscard]] std::optional<T> pop() {
    const auto head = head_.load(std::memory_order_relaxed);
    if (head == tail_.load(std::memory_order_acquire)) {
      return std::nullopt;
    }
    T item = std::move(buffer_[head]);
    head_.store((head + 1) % capacity_, std::memory_order_release);
    return item;
  }

  [[nodiscard]] std::size_t size() const {
    const auto head = head_.load(std::memory_order_acquire);
    const auto tail = tail_.load(std::memory_order_acquire);
    return (tail + capacity_ - head) % capacity_;
  }

  [[nodiscard]] std::size_t capacity() const { return capacity_ - 1; }

 private:
  std::size_t capacity_;
  std::vector<T> buffer_;
  std::atomic<std::size_t> head_;
  std::atomic<std::size_t> tail_;
};

}  // namespace monitor::util
