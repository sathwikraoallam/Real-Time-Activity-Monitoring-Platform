#include "monitor/replay/replay_recorder.hpp"

#include <sstream>

namespace monitor::replay {

ReplayRecorder::ReplayRecorder(std::string path) : path_(std::move(path)) {
  if (!path_.empty()) {
    stream_.open(path_, std::ios::app);
  }
}

void ReplayRecorder::record(const core::Event& event) {
  std::ostringstream line;
  line << event.event_id << "\t" << event.source_service << "\t"
       << event.timestamp_unix_ms() << "\t" << static_cast<int>(event.severity)
       << "\t" << event.event_type;
  std::lock_guard lock(mutex_);
  buffer_.push_back(line.str());
  if (buffer_.size() >= 100) flush();
}

void ReplayRecorder::flush() {
  if (!stream_.is_open()) return;
  for (const auto& l : buffer_) {
    stream_ << l << "\n";
  }
  buffer_.clear();
  stream_.flush();
}

std::string ReplayRecorder::path() const { return path_; }

}  // namespace monitor::replay
