#include "monitor/processing/worker_pool.hpp"

namespace monitor::processing {

WorkerPool::WorkerPool(std::size_t thread_count, Task task)
    : thread_count_(thread_count), task_(std::move(task)) {}

WorkerPool::~WorkerPool() {
  request_stop();
  join();
}

void WorkerPool::start() {
#ifdef MONITOR_HAS_JTHREAD
  workers_.reserve(thread_count_);
  for (std::size_t i = 0; i < thread_count_; ++i) {
    workers_.emplace_back([this](std::stop_token token) { task_(token); });
  }
#else
  stop_.store(false, std::memory_order_release);
  workers_.reserve(thread_count_);
  for (std::size_t i = 0; i < thread_count_; ++i) {
    workers_.emplace_back([this]() { task_(stop_); });
  }
#endif
}

void WorkerPool::request_stop() {
#ifdef MONITOR_HAS_JTHREAD
  for (auto& w : workers_) {
    w.request_stop();
  }
#else
  stop_.store(true, std::memory_order_release);
#endif
}

void WorkerPool::join() {
  for (auto& w : workers_) {
    if (w.joinable()) w.join();
  }
  workers_.clear();
}

}  // namespace monitor::processing
