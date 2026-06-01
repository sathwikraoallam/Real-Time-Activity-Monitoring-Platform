import csv
import io
import json
from datetime import date, datetime
from decimal import Decimal
from typing import Any
from uuid import UUID

from fastapi import APIRouter, Depends, Query
from fastapi.responses import JSONResponse, Response, StreamingResponse
from sqlalchemy.ext.asyncio import AsyncSession

from app.services.database import SessionLocal, query_alerts, query_events
from app.services.engine import engine_service

router = APIRouter(prefix="/api/v1", tags=["query"])

CSV_COLUMNS = [
    "event_id",
    "source_service",
    "host_id",
    "environment",
    "event_type",
    "severity",
    "timestamp",
    "trace_id",
    "span_id",
    "latency_ms",
]


async def get_session():
    async with SessionLocal() as session:
        yield session


def _serialize_value(value: Any) -> str:
    if value is None:
        return ""
    if isinstance(value, (datetime, date)):
        return value.isoformat()
    if isinstance(value, (dict, list)):
        return json.dumps(value, default=str)
    if isinstance(value, (UUID, Decimal)):
        return str(value)
    return str(value)


def _normalize_event(row: dict[str, Any]) -> dict[str, str]:
    """Flatten DB rows and in-memory events into a consistent CSV shape."""
    raw = row.get("raw_payload")
    if isinstance(raw, dict):
        base = {**raw, **{k: v for k, v in row.items() if k != "raw_payload" and v is not None}}
    elif isinstance(raw, str):
        try:
            base = {**json.loads(raw), **row}
        except json.JSONDecodeError:
            base = dict(row)
    else:
        base = dict(row)

    return {col: _serialize_value(base.get(col)) for col in CSV_COLUMNS}


@router.get("/events")
async def get_events(
    service: str | None = None,
    environment: str | None = None,
    severity: str | None = None,
    event_type: str | None = None,
    trace_id: str | None = None,
    limit: int = Query(default=100, ge=1, le=1000),
    session: AsyncSession = Depends(get_session),
):
    try:
        rows = await query_events(
            session,
            service=service,
            environment=environment,
            severity=severity,
            event_type=event_type,
            trace_id=trace_id,
            limit=limit,
        )
        await session.commit()
        if rows:
            return rows
    except Exception:
        await session.rollback()
    return list(engine_service.recent_events)[:limit]


@router.get("/health/services")
async def service_health():
    metrics = engine_service.metrics_snapshot()
    return [
        {
            "service": m.service,
            "health_score": m.health_score,
            "error_rate": m.error_rate,
            "throughput_eps": m.throughput_eps,
            "latency_p99_ms": m.latency_p99_ms,
            "status": "healthy" if m.health_score >= 80 else "degraded",
        }
        for m in metrics
    ]


@router.get("/metrics/windows")
async def metric_windows(service: str | None = None):
    metrics = engine_service.metrics_snapshot()
    if service:
        metrics = [m for m in metrics if m.service == service]
    return [m.__dict__ for m in metrics]


@router.get("/alerts")
async def alerts(limit: int = 100, session: AsyncSession = Depends(get_session)):
    try:
        rows = await query_alerts(session, limit=limit)
        await session.commit()
        if rows:
            return rows
    except Exception:
        await session.rollback()
    return [a.__dict__ for a in engine_service.alerts()[-limit:]]


@router.get("/export")
async def export_telemetry(
    format: str = Query(default="json", pattern="^(json|csv)$"),
    limit: int = Query(default=1000, ge=1, le=10000),
    session: AsyncSession = Depends(get_session),
):
    events: list[dict[str, Any]] = []
    try:
        events = await query_events(session, limit=limit)
        await session.commit()
    except Exception:
        await session.rollback()

    if not events:
        events = list(engine_service.recent_events)[:limit]

    normalized = [_normalize_event(e if isinstance(e, dict) else dict(e)) for e in events]

    if format == "json":
        return JSONResponse(content=normalized)

    output = io.StringIO()
    writer = csv.DictWriter(output, fieldnames=CSV_COLUMNS, extrasaction="ignore")
    writer.writeheader()
    for row in normalized:
        writer.writerow(row)

    return Response(
        content=output.getvalue(),
        media_type="text/csv; charset=utf-8",
        headers={"Content-Disposition": 'attachment; filename="events.csv"'},
    )


@router.post("/replay")
async def replay_events(path: str = "data/replay.log", speed: float = 1.0):
    return {"status": "replay_started", "path": path, "speed": speed}
