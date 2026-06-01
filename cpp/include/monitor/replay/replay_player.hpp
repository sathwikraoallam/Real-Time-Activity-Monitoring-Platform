#pragma once

#include "monitor/core/event.hpp"
#include "monitor/processing/processing_pipeline.hpp"

#include <atomic>
#include <functional>
#include <string>
#include <atomic>
#include <thread>
#include <vector>

namespace monitor::replay {

class ReplayPlayer {
 public:
  explicit ReplayPlayer(processing::ProcessingPipeline& pipeline);

  void load(const std::string& path);
  void play(double speed_multiplier = 1.0);
  void stop();
  [[nodiscard]] bool is_playing() const;

 private:
  processing::ProcessingPipeline& pipeline_;
  std::vector<core::Event> events_;
  std::atomic<bool> playing_{false};
  std::thread player_thread_;
  std::atomic<bool> stop_{false};
};

}  // namespace monitor::replay
