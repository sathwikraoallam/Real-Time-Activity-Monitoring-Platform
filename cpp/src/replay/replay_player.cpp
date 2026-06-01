#include "monitor/replay/replay_player.hpp"

#include "monitor/ingest/event_parser.hpp"

#include <fstream>
#include <sstream>
#include <thread>

namespace monitor::replay {

ReplayPlayer::ReplayPlayer(processing::ProcessingPipeline& pipeline)
    : pipeline_(pipeline) {}

void ReplayPlayer::load(const std::string& path) {
  events_.clear();
  std::ifstream in(path);
  ingest::EventParser parser;
  std::string line;
  while (std::getline(in, line)) {
    if (line.empty()) continue;
    std::istringstream ss(line);
    std::string event_id, service, ts_str, sev_str, event_type;
    std::getline(ss, event_id, '\t');
    std::getline(ss, service, '\t');
    std::getline(ss, ts_str, '\t');
    std::getline(ss, sev_str, '\t');
    std::getline(ss, event_type, '\t');
    const std::string json = R"({"event_id":")" + event_id + R"(","source_service":")" +
                             service + R"(","host_id":"replay","environment":"replay",)" +
                             R"("event_type":")" + event_type + R"(","severity":"info",)" +
                             R"("timestamp":)" + ts_str + "}";
    auto parsed = parser.parse(json);
    if (parsed.valid) events_.push_back(std::move(parsed.event));
  }
}

void ReplayPlayer::play(double speed_multiplier) {
  stop();
  playing_.store(true);
  stop_.store(false);
  player_thread_ = std::thread([this, speed_multiplier]() {
    std::chrono::system_clock::time_point prev{};
    for (const auto& event : events_) {
      if (stop_.load()) break;
      if (prev != std::chrono::system_clock::time_point{}) {
        const auto delta = event.timestamp - prev;
        const auto sleep_ms = static_cast<std::int64_t>(
            std::chrono::duration_cast<std::chrono::milliseconds>(delta).count() /
            speed_multiplier);
        if (sleep_ms > 0) {
          std::this_thread::sleep_for(std::chrono::milliseconds(sleep_ms));
        }
      }
      prev = event.timestamp;
      core::Event copy = event;
      pipeline_.submit(std::move(copy));
    }
    playing_.store(false);
  });
}

void ReplayPlayer::stop() {
  playing_.store(false);
  stop_.store(true);
  if (player_thread_.joinable()) {
    player_thread_.join();
  }
}

bool ReplayPlayer::is_playing() const { return playing_.load(); }

}  // namespace monitor::replay
