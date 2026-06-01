# Real-Time Activity Monitoring Platform — Architecture

## Overview

The platform ingests distributed activity events, operational metrics, logs, and telemetry from multiple services, processes them through a C++23 event-driven core, persists to time-series storage, and exposes analytics via FastAPI with a React real-time dashboard.

```
┌─────────────┐  HTTP/WS/gRPC   ┌──────────────┐   pybind11    ┌─────────────────┐
│  Simulators │ ──────────────► │ FastAPI API  │ ◄───────────► │  C++23 Engine   │
│  & Clients  │                 │   (Python)   │               │  (Processing)   │
└─────────────┘                 └──────┬───────┘               └────────┬────────┘
                                       │                                │
                    ┌──────────────────┼──────────────────┐            │
                    ▼                  ▼                  ▼            ▼
              ┌──────────┐      ┌────────────┐      ┌──────────┐  ┌──────────┐
              │  Redis   │      │ TimescaleDB│      │ ClickHouse│  │ In-Mem   │
              │ cache/DLQ│      │ metrics/raw│      │ (optional)│  │  Kafka   │
              └──────────┘      └────────────┘      └──────────┘  └──────────┘
                                       │
                                       ▼
                              ┌─────────────────┐
                              │ React Dashboard │
                              │  (WebSocket)    │
                              └─────────────────┘
```

## Layer Responsibilities

| Layer | Technology | Responsibility |
|-------|------------|----------------|
| Ingestion API | FastAPI | HTTP batch/single, WebSocket streams, schema validation, rate limits, idempotency |
| Processing Core | C++23 | Worker pools, aggregation windows, anomaly detection, replay, backpressure |
| Streaming | Kafka abstraction | Event bus; in-memory broker for local dev |
| Storage | PostgreSQL/TimescaleDB | Raw events, hypertable metrics, alerts, retention |
| Analytics (optional) | ClickHouse | High-volume event analytics |
| Cache | Redis | Idempotency keys, rate limit counters, pub/sub for dashboard |
| Frontend | React + Vite + ECharts | Live dashboards, filters, replay mode |
| Observability | Prometheus + OTel | Platform self-monitoring |

## Event Flow

1. Client submits event(s) to `/api/v1/events` (single or batch).
2. FastAPI validates JSON schema, checks idempotency in Redis, applies rate limiting.
3. Valid events enqueue to C++ `ProcessingPipeline` via pybind11.
4. Workers parse, validate timestamps, dedupe by `event_id`, route to aggregators.
5. `SlidingWindowAggregator` updates 10s / 1m / 5m / 1h windows per service.
6. `AlertRuleEngine` evaluates threshold, deviation, spike, and silence rules.
7. `StorageWriter` batch-flushes to TimescaleDB; failures go to DLQ with circuit breaker.
8. Dashboard WebSocket receives filtered snapshots from Redis pub/sub + in-memory state.

## C++ Core Modules

```
monitor::core::Event              — Canonical event struct
monitor::ingest::EventParser      — JSON → Event
monitor::ingest::EventValidator   — Schema + timestamp bounds
monitor::ingest::EventQueue       — Lock-free MPMC queue
monitor::processing::WorkerPool   — std::jthread workers + stop_token
monitor::processing::ProcessingPipeline
monitor::aggregation::SlidingWindowAggregator
monitor::aggregation::LatencyHistogram
monitor::aggregation::ServiceHealthCalculator
monitor::anomaly::AlertRuleEngine
monitor::replay::ReplayRecorder / ReplayPlayer
monitor::metrics::MetricsRegistry  — Prometheus-style counters
monitor::storage::StorageWriter
monitor::storage::DeadLetterQueue
monitor::util::RateLimiter
monitor::util::CircuitBreaker
```

## Data Model

Events carry: `event_id`, `source_service`, `host_id`, `environment`, `event_type`, `severity`, `timestamp`, `trace_id`, `span_id`, user/session/request IDs, `attributes`, `metrics`, `log` payloads.

Aggregated metrics per window: throughput, error_rate, p50/p95/p99 latency, health_score, dropped_count, queue_depth, ingestion_lag.

## Reliability Patterns

- **Backpressure**: configurable drop-oldest, drop-newest, or block-producer when queue full.
- **Circuit breaker**: opens on storage failure threshold; half-open retry.
- **DLQ**: invalid events and failed writes with observable counters.
- **Graceful shutdown**: stop accepting, drain queue with timeout, flush batches.
- **Idempotency**: Redis SET NX on `idempotency_key` with TTL.

## Deployment Topology (Docker Compose)

| Service | Port | Role |
|---------|------|------|
| api | 8000 | FastAPI |
| web | 5173 | Vite dev / nginx prod |
| postgres | 5432 | TimescaleDB |
| redis | 6379 | Cache |
| clickhouse | 8123 | Optional analytics |
| prometheus | 9090 | Metrics scrape |

## Security & Operations (production extensions)

- mTLS between services, API keys for ingestion, RBAC on alert management.
- Retention policies via TimescaleDB `add_retention_policy`.
- Horizontal scale: multiple API replicas + partitioned Kafka topics.

## Testing Strategy

| Type | Tool | Scope |
|------|------|-------|
| Unit | GoogleTest | C++ parsers, aggregators, anomaly |
| Property | RapidCheck (optional) / fuzz | EventParser edge cases |
| Integration | pytest | API + DB |
| E2E | Playwright | Dashboard flows |
| Benchmark | Google Benchmark | Ingestion throughput |

## Phase Implementation Map

1. **Skeleton** — repo layout, CMake, Poetry, Vite, migrations, configs.
2. **C++ core** — event model through pipeline and aggregation.
3. **Python binding** — pybind11 module, FastAPI routes.
4. **Storage** — SQL migrations, batch writer integration.
5. **Frontend** — dashboard, WebSocket client, charts.
6. **Ops** — Docker Compose, simulators, README.
