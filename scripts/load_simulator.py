#!/usr/bin/env python3
"""Synthetic load generator for the activity monitoring platform."""

from __future__ import annotations

import argparse
import asyncio
import random
import time
import uuid
from datetime import datetime

import httpx

SERVICES = [
    "api-gateway",
    "auth-service",
    "orders-service",
    "payments-service",
    "inventory-service",
    "notification-service",
]

EVENT_TYPES = ["request", "response", "metric", "log", "span"]
SEVERITIES = ["debug", "info", "info", "info", "warning", "error"]


def make_event(service: str) -> dict:
    trace_id = str(uuid.uuid4())
    latency = random.expovariate(1 / 50.0)
    severity = random.choice(SEVERITIES)
    if latency > 200:
        severity = random.choice(["warning", "error"])
    return {
        "event_id": str(uuid.uuid4()),
        "source_service": service,
        "host_id": f"host-{random.randint(1, 5)}",
        "environment": random.choice(["dev", "staging", "prod"]),
        "event_type": random.choice(EVENT_TYPES),
        "severity": severity,
        "timestamp": int(datetime.utcnow().timestamp() * 1000),
        "trace_id": trace_id,
        "span_id": str(uuid.uuid4())[:8],
        "user_id": f"user-{random.randint(1, 1000)}",
        "session_id": str(uuid.uuid4()),
        "request_id": str(uuid.uuid4()),
        "attributes": {
            "region": random.choice(["us-east", "eu-west", "ap-south"]),
            "version": random.choice(["1.0.0", "1.1.0", "1.2.0"]),
        },
        "metrics": [
            {"name": "cpu_usage", "value": random.uniform(10, 90), "unit": "percent"},
            {"name": "memory_mb", "value": random.uniform(100, 2048), "unit": "mb"},
        ],
        "log": {
            "message": f"processed request on {service}",
            "level": severity,
            "fields": {"duration_ms": str(latency)},
        },
        "latency_ms": latency,
    }


async def worker(
    client: httpx.AsyncClient,
    url: str,
    eps: float,
    duration: float,
    batch_size: int,
) -> int:
    sent = 0
    end = time.monotonic() + duration
    interval = batch_size / eps if eps > 0 else 0.1
    while time.monotonic() < end:
        batch = [make_event(random.choice(SERVICES)) for _ in range(batch_size)]
        try:
            resp = await client.post(f"{url}/api/v1/events/batch", json={"events": batch})
            if resp.status_code == 202:
                sent += resp.json().get("accepted", 0)
        except httpx.HTTPError as exc:
            print(f"error: {exc}")
        await asyncio.sleep(interval)
    return sent


async def main() -> None:
    parser = argparse.ArgumentParser(description="Synthetic event load simulator")
    parser.add_argument("--url", default="http://localhost:8000")
    parser.add_argument("--eps", type=float, default=100, help="events per second")
    parser.add_argument("--duration", type=float, default=60)
    parser.add_argument("--batch-size", type=int, default=10)
    parser.add_argument("--workers", type=int, default=2)
    args = parser.parse_args()

    async with httpx.AsyncClient(timeout=10.0) as client:
        tasks = [
            worker(client, args.url, args.eps / args.workers, args.duration, args.batch_size)
            for _ in range(args.workers)
        ]
        results = await asyncio.gather(*tasks)
    print(f"Sent {sum(results)} events in {args.duration}s")


if __name__ == "__main__":
    asyncio.run(main())
