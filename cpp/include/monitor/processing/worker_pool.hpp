#pragma once

#include <atomic>
#include <functional>
#include <thread>
#include <vector>

#if __has_include(<stop_token>) && __has_include(<jthread>)
#include <stop_token>
#include <jthread>
#define MONITOR_HAS_JTHREAD 1
#endif

namespace monitor::processing {

class WorkerPool {
 public:
#ifdef MONITOR_HAS_JTHREAD
  using Task = std::function<void(std::stop_token)>;
#else
  using Task = std::function<void(std::atomic<bool>& stop)>;
#endif

  WorkerPool(std::size_t thread_count, Task task);
  ~WorkerPool();

  WorkerPool(const WorkerPool&) = delete;
  WorkerPool& operator=(const WorkerPool&) = delete;

  void start();
  void request_stop();
  void join();

 private:
  std::size_t thread_count_;
  Task task_;
#ifdef MONITOR_HAS_JTHREAD
  std::vector<std::jthread> workers_;
#else
  std::vector<std::thread> workers_;
  std::atomic<bool> stop_{false};
#endif
};

}  // namespace monitor::processing
