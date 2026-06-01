add_library(monitor_core
  src/core/event.cpp
  src/ingest/event_parser.cpp
  src/ingest/event_validator.cpp
  src/ingest/event_queue.cpp
  src/processing/worker_pool.cpp
  src/processing/processing_pipeline.cpp
  src/aggregation/sliding_window_aggregator.cpp
  src/aggregation/latency_histogram.cpp
  src/aggregation/service_health_calculator.cpp
  src/anomaly/alert_rule_engine.cpp
  src/replay/replay_recorder.cpp
  src/replay/replay_player.cpp
  src/metrics/metrics_registry.cpp
  src/storage/storage_writer.cpp
  src/storage/dead_letter_queue.cpp
  src/util/rate_limiter.cpp
  src/util/circuit_breaker.cpp
)

target_include_directories(monitor_core
  PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_link_libraries(monitor_core PUBLIC Threads::Threads)

target_compile_options(monitor_core PRIVATE
  $<$<CXX_COMPILER_ID:GNU,Clang>:-Wall -Wextra -Wpedantic>
)

if(BUILD_TESTS)
  enable_testing()
  add_subdirectory(tests)
endif()

if(BUILD_BENCHMARKS)
  add_subdirectory(benchmarks)
endif()
