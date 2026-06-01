#pragma once

#include "monitor/core/event.hpp"

#include <fstream>
#include <mutex>
#include <string>
#include <vector>

namespace monitor::replay {

class ReplayRecorder {
 public:
  explicit ReplayRecorder(std::string path = "");
  void record(const core::Event& event);
  void flush();
  [[nodiscard]] std::string path() const;

 private:
  std::string path_;
  mutable std::mutex mutex_;
  std::ofstream stream_;
  std::vector<std::string> buffer_;
};

}  // namespace monitor::replay
