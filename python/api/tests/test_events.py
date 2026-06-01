import pytest
from httpx import ASGITransport, AsyncClient

from app.main import app


@pytest.mark.asyncio
async def test_health():
    async with AsyncClient(transport=ASGITransport(app=app), base_url="http://test") as client:
        resp = await client.get("/health")
    assert resp.status_code == 200
    assert resp.json()["status"] == "ok"


@pytest.mark.asyncio
async def test_ingest_event():
    payload = {
        "event_id": "test-evt-1",
        "source_service": "api-gateway",
        "host_id": "host-1",
        "environment": "dev",
        "event_type": "request",
        "severity": "info",
        "timestamp": 1717000000000,
        "latency_ms": 25.0,
    }
    async with AsyncClient(transport=ASGITransport(app=app), base_url="http://test") as client:
        resp = await client.post("/api/v1/events", json=payload)
    assert resp.status_code == 202
    assert resp.json()["accepted"] == 1
