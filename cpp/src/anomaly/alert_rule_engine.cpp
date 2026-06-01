#include "monitor/anomaly/alert_rule_engine.hpp"

#include <algorithm>
#include <cmath>
#include <numeric>
#include <sstream>

namespace monitor::anomaly {

void AlertRuleEngine::load_rules(std::vector<AlertRule> rules) {
  std::lock_guard lock(mutex_);
  rules_ = std::move(rules);
}

void AlertRuleEngine::evaluate(
    const std::vector<aggregation::WindowMetrics>& metrics,
    AlertCallback callback) {
  std::lock_guard lock(mutex_);
  evaluate_rules(rules_, metrics, callback);
  if (!what_if_rules_.empty()) {
    evaluate_rules(what_if_rules_, metrics, [&](const Alert& a) {
      Alert what_if = a;
      what_if.id = "whatif-" + a.id;
      what_if.message = "[what-if] " + a.message;
      callback(what_if);
    });
  }
}

std::vector<Alert> AlertRuleEngine::active_alerts() const {
  std::lock_guard lock(mutex_);
  return active_;
}

void AlertRuleEngine::acknowledge(const std::string& alert_id) {
  std::lock_guard lock(mutex_);
  active_.erase(
      std::remove_if(active_.begin(), active_.end(),
                     [&](const Alert& a) { return a.id == alert_id; }),
      active_.end());
}

void AlertRuleEngine::set_what_if_rules(std::vector<AlertRule> rules) {
  std::lock_guard lock(mutex_);
  what_if_rules_ = std::move(rules);
}

void AlertRuleEngine::clear_what_if() {
  std::lock_guard lock(mutex_);
  what_if_rules_.clear();
}

void AlertRuleEngine::evaluate_rules(
    const std::vector<AlertRule>& rules,
    const std::vector<aggregation::WindowMetrics>& metrics,
    AlertCallback callback) {
  for (const auto& rule : rules) {
    if (!rule.enabled) continue;
    for (const auto& m : metrics) {
      if (m.window != rule.window) continue;
      const double val = metric_value(m, rule.metric);
      history_[m.service + rule.metric].push_back(val);
      auto& hist = history_[m.service + rule.metric];
      if (hist.size() > 100) hist.erase(hist.begin());

      bool fire = false;
      std::string msg;

      switch (rule.type) {
        case AlertType::kThreshold:
          fire = val >= rule.threshold;
          msg = rule.metric + " " + std::to_string(val) + " >= " +
                std::to_string(rule.threshold);
          break;
        case AlertType::kMovingAverageDeviation: {
          if (hist.size() >= 5) {
            const double mean =
                std::accumulate(hist.begin(), hist.end(), 0.0) /
                static_cast<double>(hist.size());
            const double dev = std::abs(val - mean);
            fire = dev > rule.deviation_factor * (mean + 1e-9);
            msg = "deviation on " + rule.metric;
          }
          break;
        }
        case AlertType::kSpike:
          if (hist.size() >= 2) {
            const double prev = hist[hist.size() - 2];
            fire = prev > 0 && val > prev * rule.spike_factor;
            msg = "spike on " + rule.metric;
          }
          break;
        case AlertType::kSilence:
          fire = m.throughput_eps < 0.001;
          msg = "service silence detected";
          break;
      }

      if (fire) {
        Alert alert;
        alert.id = rule.id + "-" + m.service + "-" +
                   std::to_string(std::chrono::duration_cast<std::chrono::milliseconds>(
                                      std::chrono::system_clock::now().time_since_epoch())
                                      .count());
        alert.rule_id = rule.id;
        alert.service = m.service;
        alert.type = rule.type;
        alert.severity = rule.severity;
        alert.message = msg;
        alert.triggered_at = std::chrono::system_clock::now();
        alert.value = val;
        alert.threshold = rule.threshold;
        active_.push_back(alert);
        callback(alert);
      }
    }
  }
}

double AlertRuleEngine::metric_value(const aggregation::WindowMetrics& m,
                                     const std::string& name) const {
  if (name == "error_rate") return m.error_rate;
  if (name == "throughput") return m.throughput_eps;
  if (name == "latency_p99_ms") return m.latency_p99_ms;
  if (name == "queue_depth") return static_cast<double>(m.queue_depth);
  if (name == "ingestion_lag_ms") return m.ingestion_lag_ms;
  if (name == "health_score") return m.health_score;
  return 0.0;
}

}  // namespace monitor::anomaly
