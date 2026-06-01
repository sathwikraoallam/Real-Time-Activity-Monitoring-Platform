#include <gtest/gtest.h>

#include "monitor/anomaly/alert_rule_engine.hpp"

TEST(AlertRuleEngine, FiresThresholdAlert) {
  monitor::anomaly::AlertRuleEngine engine;
  monitor::anomaly::AlertRule rule;
  rule.id = "high_error";
  rule.metric = "error_rate";
  rule.threshold = 0.1;
  rule.type = monitor::anomaly::AlertType::kThreshold;
  rule.window = monitor::core::WindowDuration::k1Minute;
  rule.enabled = true;
  engine.load_rules({rule});

  monitor::aggregation::WindowMetrics m;
  m.service = "payments";
  m.window = monitor::core::WindowDuration::k1Minute;
  m.error_rate = 0.5;

  int fired = 0;
  engine.evaluate({m}, [&](const monitor::anomaly::Alert&) { ++fired; });
  EXPECT_GE(fired, 1);
}
