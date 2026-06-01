#include <gtest/gtest.h>

#include "monitor/ingest/event_queue.hpp"

monitor::core::Event make_event(const std::string& id) {
  monitor::core::Event e;
  e.event_id = id;
  e.source_service = "test";
  e.severity = monitor::core::Severity::kInfo;
  e.timestamp = std::chrono::system_clock::now();
  return e;
}

TEST(EventQueue, DropOldestPolicy) {
  monitor::ingest::EventQueue queue(2, monitor::core::DropPolicy::kDropOldest);
  EXPECT_TRUE(queue.enqueue(make_event("1")).accepted);
  EXPECT_TRUE(queue.enqueue(make_event("2")).accepted);
  auto r = queue.enqueue(make_event("3"));
  EXPECT_TRUE(r.accepted);
  EXPECT_TRUE(r.dropped);
  EXPECT_EQ(queue.depth(), 2u);
}
