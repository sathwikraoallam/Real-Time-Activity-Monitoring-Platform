from __future__ import annotations

import json
import logging
from datetime import datetime
from typing import Any

from sqlalchemy import text
from sqlalchemy.ext.asyncio import AsyncSession, async_sessionmaker, create_async_engine

from app.config import get_settings

logger = logging.getLogger(__name__)
settings = get_settings()

engine = create_async_engine(
    settings.database_url,
    pool_size=settings.database_pool_size,
    echo=settings.environment == "development",
)
SessionLocal = async_sessionmaker(engine, expire_on_commit=False)


async def init_db() -> None:
    async with engine.begin() as conn:
        await conn.execute(text("SELECT 1"))


async def store_events(session: AsyncSession, events: list[dict[str, Any]]) -> None:
    if not events:
        return
    for ev in events:
        await session.execute(
            text(
                """
                INSERT INTO events (
                  event_id, source_service, host_id, environment, event_type,
                  severity, timestamp, trace_id, span_id, user_id, session_id,
                  request_id, attributes, metrics, log_payload, latency_ms, raw_payload
                ) VALUES (
                  :event_id, :source_service, :host_id, :environment, :event_type,
                  :severity, :timestamp, :trace_id, :span_id, :user_id, :session_id,
                  :request_id, :attributes::jsonb, :metrics::jsonb, :log_payload::jsonb,
                  :latency_ms, :raw_payload::jsonb
                ) ON CONFLICT (event_id, timestamp) DO NOTHING
                """
            ),
            {
                "event_id": ev["event_id"],
                "source_service": ev.get("source_service", "unknown"),
                "host_id": ev.get("host_id", "unknown"),
                "environment": ev.get("environment", "dev"),
                "event_type": ev.get("event_type", "log"),
                "severity": ev.get("severity", "info"),
                "timestamp": ev.get("timestamp", datetime.utcnow()),
                "trace_id": ev.get("trace_id"),
                "span_id": ev.get("span_id"),
                "user_id": ev.get("user_id"),
                "session_id": ev.get("session_id"),
                "request_id": ev.get("request_id"),
                "attributes": json.dumps(ev.get("attributes", {})),
                "metrics": json.dumps(ev.get("metrics", [])),
                "log_payload": json.dumps(ev.get("log") or {}),
                "latency_ms": ev.get("latency_ms"),
                "raw_payload": json.dumps(ev),
            },
        )


async def query_events(
    session: AsyncSession,
    *,
    service: str | None = None,
    environment: str | None = None,
    severity: str | None = None,
    event_type: str | None = None,
    trace_id: str | None = None,
    limit: int = 100,
) -> list[dict[str, Any]]:
    clauses = ["1=1"]
    params: dict[str, Any] = {"limit": limit}
    if service:
        clauses.append("source_service = :service")
        params["service"] = service
    if environment:
        clauses.append("environment = :environment")
        params["environment"] = environment
    if severity:
        clauses.append("severity = :severity")
        params["severity"] = severity
    if event_type:
        clauses.append("event_type = :event_type")
        params["event_type"] = event_type
    if trace_id:
        clauses.append("trace_id = :trace_id")
        params["trace_id"] = trace_id

    sql = f"""
        SELECT event_id, source_service, host_id, environment, event_type,
               severity, timestamp, trace_id, span_id, latency_ms, raw_payload
        FROM events
        WHERE {' AND '.join(clauses)}
        ORDER BY timestamp DESC
        LIMIT :limit
    """
    result = await session.execute(text(sql), params)
    rows = []
    for row in result.mappings():
        rows.append(dict(row))
    return rows


async def store_metric_windows(session: AsyncSession, metrics: list[dict[str, Any]]) -> None:
    for m in metrics:
        await session.execute(
            text(
                """
                INSERT INTO metric_windows (
                  bucket, service, window_name, event_count, error_rate,
                  throughput_eps, latency_p50_ms, latency_p95_ms, latency_p99_ms,
                  health_score, queue_depth, ingestion_lag_ms
                ) VALUES (
                  NOW(), :service, :window_name, :event_count, :error_rate,
                  :throughput_eps, :latency_p50_ms, :latency_p95_ms, :latency_p99_ms,
                  :health_score, :queue_depth, :ingestion_lag_ms
                )
                """
            ),
            m,
        )


async def store_alert(session: AsyncSession, alert: dict[str, Any]) -> None:
    await session.execute(
        text(
            """
            INSERT INTO alerts (alert_id, rule_id, service, severity, message, value, triggered_at)
            VALUES (:alert_id, :rule_id, :service, :severity, :message, :value, :triggered_at)
            ON CONFLICT (alert_id) DO NOTHING
            """
        ),
        alert,
    )


async def query_alerts(session: AsyncSession, limit: int = 100) -> list[dict[str, Any]]:
    result = await session.execute(
        text(
            """
            SELECT alert_id, rule_id, service, severity, message, value, triggered_at, acknowledged
            FROM alerts ORDER BY triggered_at DESC LIMIT :limit
            """
        ),
        {"limit": limit},
    )
    return [dict(r) for r in result.mappings()]
