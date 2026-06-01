#pragma once

#include <atomic>
#include <map>
#include <mutex>
#include <string>

namespace monitor::metrics {

class MetricsRegistry {
 public:
  void counter_inc(const std::string& name, double value = 1.0);
  void gauge_set(const std::string& name, double value);
  [[nodiscard]] double counter_get(const std::string& name) const;
  [[nodiscard]] double gauge_get(const std::string& name) const;
  [[nodiscard]] std::string export_prometheus() const;

 private:
  mutable std::mutex mutex_;
  std::map<std::string, std::atomic<double>> counters_;
  std::map<std::string, double> gauges_;
};

}  // namespace monitor::metrics
