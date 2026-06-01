#include <gtest/gtest.h>

#include "monitor/aggregation/sliding_window_aggregator.hpp"

TEST(SlidingWindowAggregator, ComputesThroughput) {
  monitor::aggregation::SlidingWindowAggregator agg;
  monitor::core::Event e;
  e.source_service = "orders";
  e.severity = monitor::core::Severity::kInfo;
  e.timestamp = std::chrono::system_clock::now();
  e.latency_ms = 10.0;
  for (int i = 0; i < 10; ++i) agg.ingest(e, 0, 0, 1.0);
  auto snap = agg.snapshot("orders");
  ASSERT_FALSE(snap.empty());
  EXPECT_GE(snap[0].event_count, 10u);
}
