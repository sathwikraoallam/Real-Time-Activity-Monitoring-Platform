#include <gtest/gtest.h>

#include "monitor/ingest/event_validator.hpp"

using namespace std::chrono_literals;

TEST(EventValidator, RejectsFutureTimestamp) {
  monitor::ingest::EventValidator validator;
  monitor::core::Event event;
  event.event_id = "e1";
  event.source_service = "svc";
  event.severity = monitor::core::Severity::kInfo;
  event.timestamp = std::chrono::system_clock::now() + 3600s;
  std::string err;
  EXPECT_FALSE(validator.validate(event, err));
}

TEST(EventValidator, DetectsDuplicate) {
  monitor::ingest::EventValidator validator;
  validator.mark_seen("dup-1");
  monitor::core::Event event;
  event.event_id = "dup-1";
  event.source_service = "svc";
  event.severity = monitor::core::Severity::kInfo;
  event.timestamp = std::chrono::system_clock::now();
  std::string err;
  EXPECT_FALSE(validator.validate(event, err));
}
