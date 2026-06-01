import json
import logging
from datetime import datetime

from fastapi import APIRouter, Header, HTTPException, Request, status

from app.models.event import EventBatchCreate, EventCreate, IngestResponse
from app.services.engine import engine_service
from app.services.kafka_bus import event_bus
from app.services.rate_limiter import rate_limiter
from app.services.redis_client import check_idempotency

logger = logging.getLogger(__name__)
router = APIRouter(prefix="/api/v1/events", tags=["events"])


def _to_json(event: EventCreate) -> str:
    data = event.model_dump(mode="json")
    if isinstance(data.get("timestamp"), datetime):
        data["timestamp"] = int(data["timestamp"].timestamp() * 1000)
    return json.dumps(data)


@router.post("", response_model=IngestResponse, status_code=status.HTTP_202_ACCEPTED)
async def ingest_event(
    event: EventCreate,
    request: Request,
    idempotency_key: str | None = Header(default=None),
) -> IngestResponse:
    if not rate_limiter.allow():
        raise HTTPException(status_code=429, detail="rate limit exceeded")
    if idempotency_key and not await check_idempotency(idempotency_key):
        return IngestResponse(accepted=0, rejected=1, errors=["duplicate idempotency key"])
    payload = _to_json(event)
    ok = engine_service.ingest(payload)
    if ok:
        await event_bus.publish("activity.events", json.loads(payload))
    return IngestResponse(
        accepted=1 if ok else 0,
        rejected=0 if ok else 1,
        errors=[] if ok else ["engine rejected event"],
    )


@router.post("/batch", response_model=IngestResponse, status_code=status.HTTP_202_ACCEPTED)
async def ingest_batch(
    batch: EventBatchCreate,
    idempotency_key: str | None = Header(default=None),
) -> IngestResponse:
    if not rate_limiter.allow(len(batch.events)):
        raise HTTPException(status_code=429, detail="rate limit exceeded")
    if idempotency_key and not await check_idempotency(idempotency_key):
        return IngestResponse(accepted=0, rejected=len(batch.events), errors=["duplicate key"])

    accepted = rejected = 0
    errors: list[str] = []
    for ev in batch.events:
        payload = _to_json(ev)
        if engine_service.ingest(payload):
            accepted += 1
            await event_bus.publish("activity.events", json.loads(payload))
        else:
            rejected += 1
            errors.append(f"rejected {ev.event_id}")
    return IngestResponse(accepted=accepted, rejected=rejected, errors=errors)
