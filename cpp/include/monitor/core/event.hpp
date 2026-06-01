#pragma once

#include "monitor/core/types.hpp"

#include <chrono>
#include <cstdint>
#include <map>
#include <optional>
#include <string>
#include <vector>

namespace monitor::core {

struct MetricSample {
  std::string name;
  double value{0.0};
  std::string unit;
};

struct LogPayload {
  std::string message;
  std::string level;
  std::map<std::string, std::string> fields;
};

struct Event {
  std::string event_id;
  std::string source_service;
  std::string host_id;
  std::string environment;
  std::string event_type;
  Severity severity{Severity::kInfo};
  std::chrono::system_clock::time_point timestamp{};
  std::optional<std::string> trace_id;
  std::optional<std::string> span_id;
  std::optional<std::string> user_id;
  std::optional<std::string> session_id;
  std::optional<std::string> request_id;
  std::map<std::string, std::string> attributes;
  std::vector<MetricSample> metrics;
  std::optional<LogPayload> log;
  std::optional<double> latency_ms;

  [[nodiscard]] bool is_error() const noexcept;
  [[nodiscard]] std::int64_t timestamp_unix_ms() const noexcept;
};

struct ParsedEventResult {
  Event event;
  bool valid{false};
  std::string error;
};

}  // namespace monitor::core
