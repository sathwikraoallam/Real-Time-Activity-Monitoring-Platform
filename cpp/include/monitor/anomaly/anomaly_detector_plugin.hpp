#pragma once

#include "monitor/aggregation/sliding_window_aggregator.hpp"
#include "monitor/anomaly/alert_rule_engine.hpp"

#include <memory>
#include <string>
#include <vector>

namespace monitor::anomaly {

/// Plugin interface for custom anomaly detectors.
class IAnomalyDetector {
 public:
  virtual ~IAnomalyDetector() = default;
  virtual std::string name() const = 0;
  virtual std::vector<Alert> detect(
      const std::vector<aggregation::WindowMetrics>& metrics) = 0;
};

class AnomalyDetectorRegistry {
 public:
  void register_detector(std::shared_ptr<IAnomalyDetector> detector);
  std::vector<Alert> run_all(
      const std::vector<aggregation::WindowMetrics>& metrics) const;

 private:
  std::vector<std::shared_ptr<IAnomalyDetector>> detectors_;
};

}  // namespace monitor::anomaly
