#include "monitor/core/event.hpp"
#include "monitor/core/types.hpp"

namespace monitor::core {

bool Event::is_error() const noexcept {
  return severity == Severity::kError || severity == Severity::kCritical;
}

std::int64_t Event::timestamp_unix_ms() const noexcept {
  return std::chrono::duration_cast<std::chrono::milliseconds>(
             timestamp.time_since_epoch())
      .count();
}

Severity parse_severity(std::string_view value) noexcept {
  if (value == "debug") return Severity::kDebug;
  if (value == "info") return Severity::kInfo;
  if (value == "warning" || value == "warn") return Severity::kWarning;
  if (value == "error") return Severity::kError;
  if (value == "critical" || value == "fatal") return Severity::kCritical;
  return Severity::kUnknown;
}

std::string_view severity_to_string(Severity s) noexcept {
  switch (s) {
    case Severity::kDebug: return "debug";
    case Severity::kInfo: return "info";
    case Severity::kWarning: return "warning";
    case Severity::kError: return "error";
    case Severity::kCritical: return "critical";
    default: return "unknown";
  }
}

std::int64_t window_duration_seconds(WindowDuration w) noexcept {
  switch (w) {
    case WindowDuration::k10Seconds: return 10;
    case WindowDuration::k1Minute: return 60;
    case WindowDuration::k5Minutes: return 300;
    case WindowDuration::k1Hour: return 3600;
  }
  return 60;
}

}  // namespace monitor::core
