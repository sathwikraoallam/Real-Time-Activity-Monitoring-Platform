"""Kafka-compatible event bus with in-memory fallback for development."""

from __future__ import annotations

import asyncio
import logging
from collections import deque
from typing import Any, AsyncIterator, Callable

from app.config import get_settings

logger = logging.getLogger(__name__)


class InMemoryEventBus:
    def __init__(self) -> None:
        self._topics: dict[str, deque[dict[str, Any]]] = {}
        self._subscribers: dict[str, list[Callable[[dict[str, Any]], None]]] = {}

    async def publish(self, topic: str, message: dict[str, Any]) -> None:
        self._topics.setdefault(topic, deque(maxlen=100_000)).append(message)
        for cb in self._subscribers.get(topic, []):
            cb(message)

    def subscribe(self, topic: str, callback: Callable[[dict[str, Any]], None]) -> None:
        self._subscribers.setdefault(topic, []).append(callback)

    async def consume(self, topic: str) -> AsyncIterator[dict[str, Any]]:
        q: asyncio.Queue[dict[str, Any]] = asyncio.Queue()

        def _cb(msg: dict[str, Any]) -> None:
            q.put_nowait(msg)

        self.subscribe(topic, _cb)
        while True:
            yield await q.get()


class KafkaEventBus:
    def __init__(self, bootstrap: str, topic: str) -> None:
        self.bootstrap = bootstrap
        self.topic = topic
        self._producer = None

    async def publish(self, topic: str, message: dict[str, Any]) -> None:
        from aiokafka import AIOKafkaProducer
        import json

        if self._producer is None:
            self._producer = AIOKafkaProducer(bootstrap_servers=self.bootstrap)
            await self._producer.start()
        await self._producer.send_and_wait(topic, json.dumps(message).encode())


def create_event_bus() -> InMemoryEventBus | KafkaEventBus:
    settings = get_settings()
    if settings.kafka_bootstrap_servers:
        return KafkaEventBus(settings.kafka_bootstrap_servers, settings.kafka_topic_events)
    logger.info("Using in-memory Kafka-compatible event bus")
    return InMemoryEventBus()


event_bus = create_event_bus()
