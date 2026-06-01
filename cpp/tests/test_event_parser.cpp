#include <gtest/gtest.h>

#include "monitor/ingest/event_parser.hpp"

TEST(EventParser, ParsesValidEvent) {
  monitor::ingest::EventParser parser;
  const std::string json = R"({
    "event_id": "evt-1",
    "source_service": "api-gateway",
    "host_id": "host-1",
    "environment": "dev",
    "event_type": "request",
    "severity": "info",
    "timestamp": 1717000000000,
    "trace_id": "trace-abc",
    "latency_ms": 42.5
  })";
  auto result = parser.parse(json);
  ASSERT_TRUE(result.valid) << result.error;
  EXPECT_EQ(result.event.event_id, "evt-1");
  EXPECT_EQ(result.event.source_service, "api-gateway");
  EXPECT_DOUBLE_EQ(*result.event.latency_ms, 42.5);
}

TEST(EventParser, RejectsMalformedJson) {
  monitor::ingest::EventParser parser;
  auto result = parser.parse("not json");
  EXPECT_FALSE(result.valid);
}

TEST(EventParser, RejectsMissingEventId) {
  monitor::ingest::EventParser parser;
  const std::string json = R"({
    "source_service": "svc",
    "timestamp": 1717000000000
  })";
  auto result = parser.parse(json);
  EXPECT_FALSE(result.valid);
}

TEST(EventParser, ParsesBatch) {
  monitor::ingest::EventParser parser;
  const std::string json = R"([
    {"event_id":"e1","source_service":"s1","timestamp":1717000000000,"severity":"info"},
    {"event_id":"e2","source_service":"s2","timestamp":1717000001000,"severity":"error"}
  ])";
  auto results = parser.parse_batch(json);
  ASSERT_EQ(results.size(), 2u);
  EXPECT_TRUE(results[0].valid);
  EXPECT_TRUE(results[1].valid);
}
