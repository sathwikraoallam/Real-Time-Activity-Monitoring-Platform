#include "monitor/processing/processing_pipeline.hpp"

#include <random>
#include <thread>

namespace monitor::processing {

ProcessingPipeline::ProcessingPipeline(PipelineConfig config)
    : config_(std::move(config)),
      queue_(config_.queue_capacity, config_.drop_policy),
      validator_(config_.validation) {}

ProcessingPipeline::~ProcessingPipeline() { stop(); }

bool ProcessingPipeline::submit(core::Event event) {
  if (!running_.load()) return false;
  std::string err;
  if (!validator_.validate(event, err)) {
    rejected_.fetch_add(1, std::memory_order_relaxed);
    dlq_.push(std::move(event), err);
    metrics_.counter_inc("events_rejected");
    return false;
  }
  validator_.mark_seen(event.event_id);
  validator_.prune_seen(100000);
  const auto result = queue_.enqueue(std::move(event));
  if (!result.accepted) {
    rejected_.fetch_add(1, std::memory_order_relaxed);
    metrics_.counter_inc("events_dropped_enqueue");
    return false;
  }
  if (result.dropped) {
    metrics_.counter_inc("events_dropped_policy");
  }
  return true;
}

void ProcessingPipeline::start(AlertHandler alert_handler,
                               MetricsSnapshotHandler metrics_handler) {
  alert_handler_ = std::move(alert_handler);
  metrics_handler_ = std::move(metrics_handler);
  running_.store(true);
  pool_ = std::make_unique<WorkerPool>(config_.worker_threads,
#ifdef MONITOR_HAS_JTHREAD
                                       [this](std::stop_token token) { worker_loop(token); });
#else
                                       [this](std::atomic<bool>& stop) { worker_loop(stop); });
#endif
  pool_->start();
}

void ProcessingPipeline::stop() {
  if (!running_.exchange(false)) return;
  queue_.shutdown();
  if (pool_) {
    pool_->request_stop();
    pool_->join();
    pool_.reset();
  }
  if (storage_) storage_->flush();
}

PipelineStats ProcessingPipeline::stats() const {
  PipelineStats s;
  s.processed = processed_.load(std::memory_order_relaxed);
  s.rejected = rejected_.load(std::memory_order_relaxed);
  s.dropped = queue_.dropped_count();
  s.queue_depth = queue_.depth();
  return s;
}

aggregation::SlidingWindowAggregator& ProcessingPipeline::aggregator() {
  return aggregator_;
}

anomaly::AlertRuleEngine& ProcessingPipeline::alert_engine() {
  return alert_engine_;
}

replay::ReplayRecorder& ProcessingPipeline::replay_recorder() {
  return replay_recorder_;
}

void ProcessingPipeline::set_storage_writer(
    std::shared_ptr<storage::StorageWriter> writer) {
  storage_ = std::move(writer);
}

void ProcessingPipeline::load_alert_rules(std::vector<anomaly::AlertRule> rules) {
  alert_engine_.load_rules(std::move(rules));
}

#ifdef MONITOR_HAS_JTHREAD
void ProcessingPipeline::worker_loop(std::stop_token token) {
  while (!token.stop_requested() && running_.load()) {
#else
void ProcessingPipeline::worker_loop(std::atomic<bool>& stop) {
  while (!stop.load(std::memory_order_acquire) && running_.load()) {
#endif
    auto event = queue_.try_dequeue();
    if (!event) {
      std::this_thread::sleep_for(std::chrono::milliseconds(1));
      aggregator_.tick(std::chrono::system_clock::now());
      continue;
    }
    if (!should_sample()) {
      metrics_.counter_inc("events_sampled_out");
      continue;
    }
    process_event(*event);
    processed_.fetch_add(1, std::memory_order_relaxed);
    metrics_.counter_inc("events_processed");
  }
}

bool ProcessingPipeline::should_sample() const {
  if (!config_.adaptive_sampling) return true;
  const double load =
      static_cast<double>(queue_.depth()) / static_cast<double>(queue_.capacity());
  if (load < config_.overload_queue_threshold) return true;
  thread_local std::mt19937 rng{std::random_device{}()};
  std::uniform_real_distribution dist(0.0, 1.0);
  return dist(rng) < config_.overload_sample_rate;
}

void ProcessingPipeline::process_event(core::Event& event) {
  const auto now = std::chrono::system_clock::now();
  const auto lag_ms = std::chrono::duration<double, std::milli>(now - event.timestamp)
                          .count();

  replay_recorder_.record(event);

  aggregator_.ingest(event, queue_.depth(), queue_.dropped_count(), lag_ms);

  if (storage_ && storage_->circuit_breaker().allow_request()) {
    storage_->enqueue_event(event);
  }

  const auto metrics = aggregator_.snapshot();
  if (metrics_handler_) metrics_handler_(metrics);

  alert_engine_.evaluate(metrics, [&](const anomaly::Alert& a) {
    metrics_.counter_inc("alerts_fired");
    if (alert_handler_) alert_handler_(a);
  });
}

}  // namespace monitor::processing
