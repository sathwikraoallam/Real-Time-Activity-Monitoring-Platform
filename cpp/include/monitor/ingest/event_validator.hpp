#pragma once

#include "monitor/core/event.hpp"

#include <chrono>
#include <cstddef>
#include <set>
#include <string>

namespace monitor::ingest {

struct ValidationConfig {
  std::chrono::seconds max_timestamp_skew{300};
  std::chrono::hours max_event_age{168};
  std::size_t max_attributes{64};
  std::size_t max_attribute_key_length{128};
  std::size_t max_attribute_value_length{4096};
};

class EventValidator {
 public:
  explicit EventValidator(ValidationConfig config = {});

  [[nodiscard]] bool validate(const core::Event& event, std::string& error) const;
  [[nodiscard]] bool is_duplicate(const std::string& event_id) const;
  void mark_seen(const std::string& event_id);
  void prune_seen(std::size_t max_entries);

 private:
  ValidationConfig config_;
  mutable std::set<std::string> seen_ids_;
};

}  // namespace monitor::ingest
