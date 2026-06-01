#pragma once

#include "monitor/anomaly/alert_rule_engine.hpp"
#include "monitor/aggregation/sliding_window_aggregator.hpp"
#include "monitor/aggregation/service_health_calculator.hpp"
#include "monitor/core/event.hpp"
#include "monitor/core/types.hpp"
#include "monitor/ingest/event_queue.hpp"
#include "monitor/ingest/event_validator.hpp"
#include "monitor/processing/worker_pool.hpp"
#include "monitor/metrics/metrics_registry.hpp"
#include "monitor/replay/replay_recorder.hpp"
#include "monitor/storage/dead_letter_queue.hpp"
#include "monitor/storage/storage_writer.hpp"

#include <atomic>
#include <functional>
#include <memory>
#include <vector>

namespace monitor::processing {

struct PipelineConfig {
  std::size_t worker_threads{4};
  std::size_t queue_capacity{100000};
  core::DropPolicy drop_policy{core::DropPolicy::kDropOldest};
  ingest::ValidationConfig validation{};
  bool adaptive_sampling{true};
  double overload_sample_rate{0.1};
  double overload_queue_threshold{0.85};
};

struct PipelineStats {
  std::uint64_t processed{0};
  std::uint64_t rejected{0};
  std::uint64_t dropped{0};
  std::size_t queue_depth{0};
  double ingestion_lag_ms{0.0};
};

using AlertHandler = std::function<void(const anomaly::Alert&)>;
using MetricsSnapshotHandler =
    std::function<void(const std::vector<aggregation::WindowMetrics>&)>;

class ProcessingPipeline {
 public:
  explicit ProcessingPipeline(PipelineConfig config);
  ~ProcessingPipeline();

  bool submit(core::Event event);
  void start(AlertHandler alert_handler, MetricsSnapshotHandler metrics_handler);
  void stop();
  [[nodiscard]] PipelineStats stats() const;
  [[nodiscard]] aggregation::SlidingWindowAggregator& aggregator();
  [[nodiscard]] anomaly::AlertRuleEngine& alert_engine();
  [[nodiscard]] replay::ReplayRecorder& replay_recorder();
  void set_storage_writer(std::shared_ptr<storage::StorageWriter> writer);
  void load_alert_rules(std::vector<anomaly::AlertRule> rules);

 private:
  PipelineConfig config_;
  ingest::EventQueue queue_;
  ingest::EventValidator validator_;
  aggregation::SlidingWindowAggregator aggregator_;
  aggregation::ServiceHealthCalculator health_calc_;
  anomaly::AlertRuleEngine alert_engine_;
  replay::ReplayRecorder replay_recorder_;
  metrics::MetricsRegistry metrics_;
  std::shared_ptr<storage::StorageWriter> storage_;
  storage::DeadLetterQueue dlq_;

  std::unique_ptr<WorkerPool> pool_;
  std::atomic<bool> running_{false};
  std::atomic<std::uint64_t> processed_{0};
  std::atomic<std::uint64_t> rejected_{0};

  AlertHandler alert_handler_;
  MetricsSnapshotHandler metrics_handler_;

#ifdef MONITOR_HAS_JTHREAD
  void worker_loop(std::stop_token token);
#else
  void worker_loop(std::atomic<bool>& stop);
#endif
  bool should_sample() const;
  void process_event(core::Event& event);
};

}  // namespace monitor::processing
