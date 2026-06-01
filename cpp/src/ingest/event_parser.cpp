#include "monitor/ingest/event_parser.hpp"

#include "monitor/core/types.hpp"

#include <charconv>
#include <cctype>
#include <chrono>
#include <iomanip>
#include <sstream>

namespace monitor::ingest {
namespace {

std::string trim(std::string_view s) {
  while (!s.empty() && std::isspace(static_cast<unsigned char>(s.front()))) {
    s.remove_prefix(1);
  }
  while (!s.empty() && std::isspace(static_cast<unsigned char>(s.back()))) {
    s.remove_suffix(1);
  }
  return std::string(s);
}

std::optional<std::string> extract_string(const std::string& json,
                                          const std::string& key) {
  const auto pattern = "\"" + key + "\"";
  auto pos = json.find(pattern);
  if (pos == std::string::npos) return std::nullopt;
  pos = json.find(':', pos);
  if (pos == std::string::npos) return std::nullopt;
  pos = json.find('"', pos);
  if (pos == std::string::npos) return std::nullopt;
  auto end = json.find('"', pos + 1);
  if (end == std::string::npos) return std::nullopt;
  return json.substr(pos + 1, end - pos - 1);
}

std::optional<double> extract_number(const std::string& json,
                                     const std::string& key) {
  const auto pattern = "\"" + key + "\"";
  auto pos = json.find(pattern);
  if (pos == std::string::npos) return std::nullopt;
  pos = json.find(':', pos);
  if (pos == std::string::npos) return std::nullopt;
  ++pos;
  while (pos < json.size() &&
         std::isspace(static_cast<unsigned char>(json[pos]))) {
    ++pos;
  }
  try {
    std::size_t consumed = 0;
    const auto sub = json.substr(pos);
    const double val = std::stod(sub, &consumed);
    return val;
  } catch (...) {
    return std::nullopt;
  }
}

std::chrono::system_clock::time_point parse_timestamp(
    const std::string& json) {
  if (auto ts = extract_string(json, "timestamp")) {
  } else if (auto ts_num = extract_number(json, "timestamp")) {
    const auto ms = static_cast<std::int64_t>(*ts_num);
    return std::chrono::system_clock::time_point{std::chrono::milliseconds(ms)};
  }
  if (auto ts = extract_string(json, "timestamp")) {
    if (ts->empty()) {
      return std::chrono::system_clock::now();
    }
    std::int64_t ms = 0;
    if (auto parsed = std::from_chars(ts->data(), ts->data() + ts->size(), ms);
        parsed.ec == std::errc{}) {
      return std::chrono::system_clock::time_point{std::chrono::milliseconds(ms)};
    }
    if (ts->find('T') != std::string::npos) {
      std::tm tm{};
      std::istringstream ss(*ts);
      ss >> std::get_time(&tm, "%Y-%m-%dT%H:%M:%S");
      if (!ss.fail()) {
        const auto tt = std::mktime(&tm);
        return std::chrono::system_clock::from_time_t(tt);
      }
    }
  }
  if (auto ts_num = extract_number(json, "timestamp")) {
    const auto ms = static_cast<std::int64_t>(*ts_num);
    return std::chrono::system_clock::time_point{std::chrono::milliseconds(ms)};
  }
  return {};
}

core::ParsedEventResult parse_object(std::string_view json,
                                     const EventParser::Options& options) {
  core::ParsedEventResult result;
  const std::string body(json);

  if (body.empty() || (body.front() != '{' && body.front() != '[')) {
    result.error = "malformed JSON: expected object";
    return result;
  }

  result.event.event_id = extract_string(body, "event_id").value_or("");
  result.event.source_service =
      extract_string(body, "source_service").value_or("");
  result.event.host_id = extract_string(body, "host_id").value_or("");
  result.event.environment = extract_string(body, "environment").value_or("dev");
  result.event.event_type = extract_string(body, "event_type").value_or("log");
  const auto sev = extract_string(body, "severity").value_or("info");
  result.event.severity = core::parse_severity(sev);
  result.event.trace_id = extract_string(body, "trace_id");
  result.event.span_id = extract_string(body, "span_id");
  result.event.user_id = extract_string(body, "user_id");
  result.event.session_id = extract_string(body, "session_id");
  result.event.request_id = extract_string(body, "request_id");
  result.event.timestamp = parse_timestamp(body);

  if (auto lat = extract_number(body, "latency_ms")) {
    result.event.latency_ms = *lat;
  }

  if (auto log_msg = extract_string(body, "message")) {
    core::LogPayload log;
    log.message = *log_msg;
    log.level = extract_string(body, "level").value_or("info");
    result.event.log = std::move(log);
    if (result.event.log->message.size() > options.max_log_payload_bytes) {
      result.error = "log payload too large";
      return result;
    }
  }

  if (result.event.event_id.empty()) {
    result.error = "missing event_id";
    return result;
  }
  if (result.event.source_service.empty()) {
    result.error = "missing source_service";
    return result;
  }
  if (result.event.timestamp == std::chrono::system_clock::time_point{}) {
    result.error = "missing or invalid timestamp";
    return result;
  }

  result.valid = true;
  return result;
}

}  // namespace

EventParser::EventParser() : options_{} {}

EventParser::EventParser(Options options) : options_(std::move(options)) {}

core::ParsedEventResult EventParser::parse(std::string_view json) const {
  return parse_object(json, options_);
}

std::vector<core::ParsedEventResult> EventParser::parse_batch(
    std::string_view json_array) const {
  std::vector<core::ParsedEventResult> results;
  const std::string input(json_array);
  if (input.empty() || input.front() != '[') {
    results.push_back({});
    results.back().error = "expected JSON array";
    return results;
  }
  std::size_t depth = 0;
  std::size_t start = std::string::npos;
  for (std::size_t i = 0; i < input.size(); ++i) {
    if (input[i] == '{') {
      if (depth == 0) start = i;
      ++depth;
    } else if (input[i] == '}') {
      --depth;
      if (depth == 0 && start != std::string::npos) {
        results.push_back(parse_object(input.substr(start, i - start + 1), options_));
        start = std::string::npos;
      }
    }
  }
  return results;
}

}  // namespace monitor::ingest
