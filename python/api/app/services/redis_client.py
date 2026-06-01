from __future__ import annotations

import logging

import redis.asyncio as redis

from app.config import get_settings

logger = logging.getLogger(__name__)
_client: redis.Redis | None = None


async def get_redis() -> redis.Redis:
    global _client
    if _client is None:
        _client = redis.from_url(get_settings().redis_url, decode_responses=True)
    return _client


async def check_idempotency(key: str) -> bool:
    """Return True if key is new (accepted)."""
    if not key:
        return True
    client = await get_redis()
    settings = get_settings()
    result = await client.set(
        f"idempotency:{key}",
        "1",
        nx=True,
        ex=settings.idempotency_ttl_seconds,
    )
    return bool(result)


async def publish_dashboard(channel: str, message: str) -> None:
    try:
        client = await get_redis()
        await client.publish(channel, message)
    except Exception:
        logger.exception("redis publish failed")
