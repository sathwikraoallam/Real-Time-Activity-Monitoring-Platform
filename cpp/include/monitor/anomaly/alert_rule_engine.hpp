#pragma once

#include "monitor/aggregation/sliding_window_aggregator.hpp"
#include "monitor/core/types.hpp"

#include <chrono>
#include <functional>
#include <map>
#include <string>
#include <vector>

namespace monitor::anomaly {

enum class AlertType : std::uint8_t {
  kThreshold = 0,
  kMovingAverageDeviation = 1,
  kSpike = 2,
  kSilence = 3,
};

struct Alert {
  std::string id;
  std::string rule_id;
  std::string service;
  AlertType type{AlertType::kThreshold};
  core::Severity severity{core::Severity::kWarning};
  std::string message;
  std::chrono::system_clock::time_point triggered_at{};
  double value{0.0};
  double threshold{0.0};
};

struct AlertRule {
  std::string id;
  std::string name;
  AlertType type{AlertType::kThreshold};
  std::string metric;
  core::WindowDuration window{core::WindowDuration::k1Minute};
  double threshold{0.0};
  double deviation_factor{3.0};
  double spike_factor{5.0};
  std::chrono::seconds silence_duration{120};
  core::Severity severity{core::Severity::kWarning};
  bool enabled{true};
};

using AlertCallback = std::function<void(const Alert&)>;

class AlertRuleEngine {
 public:
  void load_rules(std::vector<AlertRule> rules);
  void evaluate(const std::vector<aggregation::WindowMetrics>& metrics,
                AlertCallback callback);
  [[nodiscard]] std::vector<Alert> active_alerts() const;
  void acknowledge(const std::string& alert_id);
  void set_what_if_rules(std::vector<AlertRule> rules);
  void clear_what_if();

 private:
  std::vector<AlertRule> rules_;
  std::vector<AlertRule> what_if_rules_;
  mutable std::mutex mutex_;
  std::vector<Alert> active_;
  std::map<std::string, std::vector<double>> history_;

  void evaluate_rules(const std::vector<AlertRule>& rules,
                      const std::vector<aggregation::WindowMetrics>& metrics,
                      AlertCallback callback);
  [[nodiscard]] double metric_value(const aggregation::WindowMetrics& m,
                                    const std::string& name) const;
};

}  // namespace monitor::anomaly
