#pragma once

#include "monitor/core/event.hpp"

#include <string>
#include <string_view>
#include <vector>

namespace monitor::ingest {

class EventParser {
 public:
  struct Options {
    std::size_t max_log_payload_bytes{65536};
    std::size_t max_attributes{64};
  };

  explicit EventParser(Options options);
  EventParser();

  [[nodiscard]] core::ParsedEventResult parse(std::string_view json) const;
  [[nodiscard]] std::vector<core::ParsedEventResult> parse_batch(
      std::string_view json_array) const;

 private:
  Options options_;
};

}  // namespace monitor::ingest
