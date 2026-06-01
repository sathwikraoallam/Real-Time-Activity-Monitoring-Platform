#include "monitor/metrics/metrics_registry.hpp"

#include <sstream>

namespace monitor::metrics {

void MetricsRegistry::counter_inc(const std::string& name, double value) {
  std::lock_guard lock(mutex_);
  if (!counters_.contains(name)) {
    counters_[name] = 0.0;
  }
  const double current = counters_[name].load(std::memory_order_relaxed);
  counters_[name].store(current + value, std::memory_order_relaxed);
}

void MetricsRegistry::gauge_set(const std::string& name, double value) {
  std::lock_guard lock(mutex_);
  gauges_[name] = value;
}

double MetricsRegistry::counter_get(const std::string& name) const {
  std::lock_guard lock(mutex_);
  auto it = counters_.find(name);
  if (it == counters_.end()) return 0.0;
  return it->second.load(std::memory_order_relaxed);
}

double MetricsRegistry::gauge_get(const std::string& name) const {
  std::lock_guard lock(mutex_);
  auto it = gauges_.find(name);
  if (it == gauges_.end()) return 0.0;
  return it->second;
}

std::string MetricsRegistry::export_prometheus() const {
  std::lock_guard lock(mutex_);
  std::ostringstream out;
  for (const auto& [name, val] : counters_) {
    out << "# TYPE " << name << " counter\n";
    out << name << " " << val.load(std::memory_order_relaxed) << "\n";
  }
  for (const auto& [name, val] : gauges_) {
    out << "# TYPE " << name << " gauge\n";
    out << name << " " << val << "\n";
  }
  return out.str();
}

}  // namespace monitor::metrics
