#include <pybind11/chrono.h>
#include <pybind11/functional.h>
#include <pybind11/pybind11.h>
#include <pybind11/stl.h>

#include "monitor/anomaly/alert_rule_engine.hpp"
#include "monitor/core/event.hpp"
#include "monitor/core/types.hpp"
#include "monitor/ingest/event_parser.hpp"
#include "monitor/processing/processing_pipeline.hpp"
#include "monitor/replay/replay_player.hpp"

namespace py = pybind11;

PYBIND11_MODULE(monitor_native, m) {
  m.doc() = "Real-Time Activity Monitoring C++ engine bindings";

  py::enum_<monitor::core::Severity>(m, "Severity")
      .value("DEBUG", monitor::core::Severity::kDebug)
      .value("INFO", monitor::core::Severity::kInfo)
      .value("WARNING", monitor::core::Severity::kWarning)
      .value("ERROR", monitor::core::Severity::kError)
      .value("CRITICAL", monitor::core::Severity::kCritical);

  py::class_<monitor::core::Event>(m, "Event")
      .def(py::init<>())
      .def_readwrite("event_id", &monitor::core::Event::event_id)
      .def_readwrite("source_service", &monitor::core::Event::source_service)
      .def_readwrite("host_id", &monitor::core::Event::host_id)
      .def_readwrite("environment", &monitor::core::Event::environment)
      .def_readwrite("event_type", &monitor::core::Event::event_type)
      .def_readwrite("severity", &monitor::core::Event::severity)
      .def_readwrite("trace_id", &monitor::core::Event::trace_id)
      .def_readwrite("span_id", &monitor::core::Event::span_id);

  py::class_<monitor::ingest::EventParser>(m, "EventParser")
      .def(py::init<>())
      .def("parse", &monitor::ingest::EventParser::parse)
      .def("parse_batch", &monitor::ingest::EventParser::parse_batch);

  py::class_<monitor::processing::PipelineStats>(m, "PipelineStats")
      .def_readonly("processed", &monitor::processing::PipelineStats::processed)
      .def_readonly("rejected", &monitor::processing::PipelineStats::rejected)
      .def_readonly("dropped", &monitor::processing::PipelineStats::dropped)
      .def_readonly("queue_depth", &monitor::processing::PipelineStats::queue_depth);

  py::class_<monitor::processing::ProcessingPipeline>(m, "ProcessingPipeline")
      .def(py::init<>())
      .def("start", &monitor::processing::ProcessingPipeline::start)
      .def("stop", &monitor::processing::ProcessingPipeline::stop)
      .def("submit_json",
           [](monitor::processing::ProcessingPipeline& pipeline,
              const std::string& json) {
             monitor::ingest::EventParser parser;
             auto parsed = parser.parse(json);
             if (!parsed.valid) {
               throw std::runtime_error(parsed.error);
             }
             return pipeline.submit(std::move(parsed.event));
           })
      .def("stats", &monitor::processing::ProcessingPipeline::stats);
}
