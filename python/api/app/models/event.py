from datetime import datetime
from enum import Enum
from typing import Any

from pydantic import BaseModel, Field, field_validator


class Severity(str, Enum):
    debug = "debug"
    info = "info"
    warning = "warning"
    error = "error"
    critical = "critical"


class MetricSample(BaseModel):
    name: str
    value: float
    unit: str = ""


class LogPayload(BaseModel):
    message: str = ""
    level: str = "info"
    fields: dict[str, str] = Field(default_factory=dict)


class EventCreate(BaseModel):
    event_id: str
    source_service: str
    host_id: str = "unknown"
    environment: str = "dev"
    event_type: str = "log"
    severity: Severity = Severity.info
    timestamp: datetime | int | float | None = None
    trace_id: str | None = None
    span_id: str | None = None
    user_id: str | None = None
    session_id: str | None = None
    request_id: str | None = None
    attributes: dict[str, Any] = Field(default_factory=dict)
    metrics: list[MetricSample] = Field(default_factory=list)
    log: LogPayload | None = None
    latency_ms: float | None = None

    @field_validator("timestamp", mode="before")
    @classmethod
    def normalize_timestamp(cls, v: Any) -> datetime:
        if v is None:
            return datetime.utcnow()
        if isinstance(v, (int, float)):
            ts = float(v)
            if ts > 1e12:
                ts /= 1000.0
            return datetime.utcfromtimestamp(ts)
        if isinstance(v, datetime):
            return v
        return datetime.fromisoformat(str(v).replace("Z", "+00:00"))


class EventBatchCreate(BaseModel):
    events: list[EventCreate] = Field(..., min_length=1, max_length=1000)


class IngestResponse(BaseModel):
    accepted: int
    rejected: int
    errors: list[str] = Field(default_factory=list)


class EventQuery(BaseModel):
    service: str | None = None
    environment: str | None = None
    severity: Severity | None = None
    event_type: str | None = None
    trace_id: str | None = None
    limit: int = Field(default=100, ge=1, le=1000)
