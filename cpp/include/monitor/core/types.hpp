#pragma once

#include <cstdint>
#include <string>
#include <string_view>

namespace monitor::core {

enum class Severity : std::uint8_t {
  kDebug = 0,
  kInfo = 1,
  kWarning = 2,
  kError = 3,
  kCritical = 4,
  kUnknown = 255,
};

[[nodiscard]] Severity parse_severity(std::string_view value) noexcept;
[[nodiscard]] std::string_view severity_to_string(Severity s) noexcept;

enum class DropPolicy : std::uint8_t {
  kDropOldest = 0,
  kDropNewest = 1,
  kBlock = 2,
};

enum class WindowDuration : std::uint8_t {
  k10Seconds = 0,
  k1Minute = 1,
  k5Minutes = 2,
  k1Hour = 3,
};

[[nodiscard]] std::int64_t window_duration_seconds(WindowDuration w) noexcept;

}  // namespace monitor::core
