#include "monitor/ingest/event_validator.hpp"

namespace monitor::ingest {

EventValidator::EventValidator(ValidationConfig config)
    : config_(std::move(config)) {}

bool EventValidator::validate(const core::Event& event,
                              std::string& error) const {
  const auto now = std::chrono::system_clock::now();

  if (event.event_id.empty()) {
    error = "empty event_id";
    return false;
  }
  if (event.source_service.empty()) {
    error = "empty source_service";
    return false;
  }
  if (event.timestamp == std::chrono::system_clock::time_point{}) {
    error = "missing timestamp";
    return false;
  }
  if (event.timestamp > now + config_.max_timestamp_skew) {
    error = "timestamp in the future";
    return false;
  }
  if (event.timestamp < now - config_.max_event_age) {
    error = "timestamp too old";
    return false;
  }
  if (event.severity == core::Severity::kUnknown) {
    error = "invalid severity";
    return false;
  }
  if (event.attributes.size() > config_.max_attributes) {
    error = "too many attributes";
    return false;
  }
  for (const auto& [k, v] : event.attributes) {
    if (k.size() > config_.max_attribute_key_length ||
        v.size() > config_.max_attribute_value_length) {
      error = "attribute size exceeded";
      return false;
    }
  }
  if (is_duplicate(event.event_id)) {
    error = "duplicate event_id";
    return false;
  }
  return true;
}

bool EventValidator::is_duplicate(const std::string& event_id) const {
  return seen_ids_.contains(event_id);
}

void EventValidator::mark_seen(const std::string& event_id) {
  seen_ids_.insert(event_id);
}

void EventValidator::prune_seen(std::size_t max_entries) {
  while (seen_ids_.size() > max_entries) {
    seen_ids_.erase(seen_ids_.begin());
  }
}

}  // namespace monitor::ingest
