#include "monitor/ingest/event_parser.hpp"
#include "monitor/ingest/event_queue.hpp"
#include "monitor/processing/processing_pipeline.hpp"

#include <chrono>
#include <iostream>

int main() {
  monitor::processing::PipelineConfig config;
  config.worker_threads = 4;
  config.queue_capacity = 100000;
  monitor::processing::ProcessingPipeline pipeline(config);

  int alerts = 0;
  pipeline.start(
      [&](const monitor::anomaly::Alert&) { ++alerts; },
      [](const std::vector<monitor::aggregation::WindowMetrics>&) {});

  const auto start = std::chrono::steady_clock::now();
  constexpr int kCount = 50000;
  for (int i = 0; i < kCount; ++i) {
    monitor::core::Event e;
    e.event_id = "bench-" + std::to_string(i);
    e.source_service = "benchmark";
    e.host_id = "host-0";
    e.environment = "dev";
    e.event_type = "metric";
    e.severity = monitor::core::Severity::kInfo;
    e.timestamp = std::chrono::system_clock::now();
    e.latency_ms = static_cast<double>(i % 100);
    pipeline.submit(std::move(e));
  }

  std::this_thread::sleep_for(std::chrono::seconds(2));
  pipeline.stop();

  const auto elapsed = std::chrono::duration<double>(
                           std::chrono::steady_clock::now() - start)
                           .count();
  const auto stats = pipeline.stats();
  std::cout << "Submitted: " << kCount << "\n";
  std::cout << "Processed: " << stats.processed << "\n";
  std::cout << "Throughput: " << (stats.processed / elapsed) << " events/s\n";
  return 0;
}
