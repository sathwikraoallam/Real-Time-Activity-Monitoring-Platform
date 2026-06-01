-- Enable TimescaleDB
CREATE EXTENSION IF NOT EXISTS timescaledb CASCADE;

-- Raw events
CREATE TABLE IF NOT EXISTS events (
    event_id        TEXT NOT NULL,
    source_service  TEXT NOT NULL,
    host_id         TEXT NOT NULL DEFAULT 'unknown',
    environment     TEXT NOT NULL DEFAULT 'dev',
    event_type      TEXT NOT NULL DEFAULT 'log',
    severity        TEXT NOT NULL DEFAULT 'info',
    timestamp       TIMESTAMPTZ NOT NULL,
    trace_id        TEXT,
    span_id         TEXT,
    user_id         TEXT,
    session_id      TEXT,
    request_id      TEXT,
    attributes      JSONB NOT NULL DEFAULT '{}',
    metrics         JSONB NOT NULL DEFAULT '[]',
    log_payload     JSONB NOT NULL DEFAULT '{}',
    latency_ms      DOUBLE PRECISION,
    raw_payload     JSONB NOT NULL DEFAULT '{}',
    created_at      TIMESTAMPTZ NOT NULL DEFAULT NOW(),
    PRIMARY KEY (event_id, timestamp)
);

CREATE INDEX IF NOT EXISTS idx_events_timestamp ON events (timestamp DESC);
CREATE INDEX IF NOT EXISTS idx_events_service ON events (source_service, timestamp DESC);
CREATE INDEX IF NOT EXISTS idx_events_severity ON events (severity, timestamp DESC);
CREATE INDEX IF NOT EXISTS idx_events_trace ON events (trace_id) WHERE trace_id IS NOT NULL;
CREATE INDEX IF NOT EXISTS idx_events_environment ON events (environment, timestamp DESC);

SELECT create_hypertable('events', 'timestamp', if_not_exists => TRUE);

-- Aggregated metric windows
CREATE TABLE IF NOT EXISTS metric_windows (
    bucket          TIMESTAMPTZ NOT NULL,
    service         TEXT NOT NULL,
    window_name     TEXT NOT NULL,
    event_count     BIGINT NOT NULL DEFAULT 0,
    error_rate      DOUBLE PRECISION NOT NULL DEFAULT 0,
    throughput_eps  DOUBLE PRECISION NOT NULL DEFAULT 0,
    latency_p50_ms  DOUBLE PRECISION NOT NULL DEFAULT 0,
    latency_p95_ms  DOUBLE PRECISION NOT NULL DEFAULT 0,
    latency_p99_ms  DOUBLE PRECISION NOT NULL DEFAULT 0,
    health_score    DOUBLE PRECISION NOT NULL DEFAULT 100,
    queue_depth     INTEGER NOT NULL DEFAULT 0,
    ingestion_lag_ms DOUBLE PRECISION NOT NULL DEFAULT 0
);

SELECT create_hypertable('metric_windows', 'bucket', if_not_exists => TRUE);

CREATE INDEX IF NOT EXISTS idx_metric_windows_service ON metric_windows (service, bucket DESC);

-- Alerts
CREATE TABLE IF NOT EXISTS alerts (
    alert_id      TEXT PRIMARY KEY,
    rule_id       TEXT NOT NULL,
    service       TEXT NOT NULL,
    severity      TEXT NOT NULL,
    message       TEXT NOT NULL,
    value         DOUBLE PRECISION,
    triggered_at  TIMESTAMPTZ NOT NULL DEFAULT NOW(),
    acknowledged  BOOLEAN NOT NULL DEFAULT FALSE
);

CREATE INDEX IF NOT EXISTS idx_alerts_triggered ON alerts (triggered_at DESC);
CREATE INDEX IF NOT EXISTS idx_alerts_service ON alerts (service, triggered_at DESC);

-- Dead letter queue
CREATE TABLE IF NOT EXISTS dead_letter_events (
    id            BIGSERIAL PRIMARY KEY,
    event_id      TEXT,
    reason        TEXT NOT NULL,
    payload       JSONB NOT NULL,
    enqueued_at   TIMESTAMPTZ NOT NULL DEFAULT NOW()
);

-- Service dependencies (inferred)
CREATE TABLE IF NOT EXISTS service_dependencies (
    source_service TEXT NOT NULL,
    target_service TEXT NOT NULL,
    call_count     BIGINT NOT NULL DEFAULT 0,
    last_seen      TIMESTAMPTZ NOT NULL DEFAULT NOW(),
    PRIMARY KEY (source_service, target_service)
);

-- Retention policies (hypertables only)
SELECT add_retention_policy('metric_windows', INTERVAL '30 days', if_not_exists => TRUE);
SELECT add_retention_policy('events', INTERVAL '14 days', if_not_exists => TRUE);
