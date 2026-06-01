"""Bridge to C++ engine with Python fallback."""

from __future__ import annotations

import json
import logging
import threading
import time
from collections import deque
from dataclasses import dataclass, field
from datetime import datetime
from typing import Any, Callable

from app.config import get_settings

logger = logging.getLogger(__name__)

try:
    import monitor_native  # type: ignore

    _HAS_NATIVE = True
except ImportError:
    _HAS_NATIVE = False
    logger.warning("monitor_native not built; using Python fallback engine")


@dataclass
class PipelineStats:
    processed: int = 0
    rejected: int = 0
    dropped: int = 0
    queue_depth: int = 0


@dataclass
class WindowMetric:
    service: str
    window: str
    event_count: int = 0
    error_rate: float = 0.0
    throughput_eps: float = 0.0
    latency_p50_ms: float = 0.0
    latency_p95_ms: float = 0.0
    latency_p99_ms: float = 0.0
    health_score: float = 100.0
    queue_depth: int = 0
    ingestion_lag_ms: float = 0.0


@dataclass
class Alert:
    id: str
    rule_id: str
    service: str
    message: str
    severity: str
    value: float = 0.0
    triggered_at: datetime = field(default_factory=datetime.utcnow)


class PythonFallbackEngine:
    """Lightweight in-process engine when C++ bindings unavailable."""

    def __init__(self) -> None:
        settings = get_settings()
        self._queue: deque[dict[str, Any]] = deque(maxlen=settings.cpp_queue_capacity)
        self._seen: set[str] = set()
        self._stats = PipelineStats()
        self._metrics: dict[str, WindowMetric] = {}
        self._alerts: list[Alert] = []
        self._lock = threading.Lock()
        self._running = False
        self._workers: list[threading.Thread] = []
        self._alert_cb: Callable[[Alert], None] | None = None
        self._metrics_cb: Callable[[list[WindowMetric]], None] | None = None

    def start(
        self,
        alert_handler: Callable[[Alert], None] | None = None,
        metrics_handler: Callable[[list[WindowMetric]], None] | None = None,
    ) -> None:
        self._alert_cb = alert_handler
        self._metrics_cb = metrics_handler
        self._running = True
        for _ in range(get_settings().cpp_worker_threads):
            t = threading.Thread(target=self._worker, daemon=True)
            t.start()
            self._workers.append(t)

    def stop(self) -> None:
        self._running = False

    def submit_json(self, payload: str) -> bool:
        data = json.loads(payload)
        eid = data.get("event_id", "")
        if not eid or eid in self._seen:
            self._stats.rejected += 1
            return False
        self._seen.add(eid)
        if len(self._seen) > 100_000:
            self._seen.clear()
        with self._lock:
            if len(self._queue) >= self._queue.maxlen:
                self._queue.popleft()
                self._stats.dropped += 1
            self._queue.append(data)
            self._stats.queue_depth = len(self._queue)
        return True

    def stats(self) -> PipelineStats:
        return self._stats

    def snapshot_metrics(self) -> list[WindowMetric]:
        with self._lock:
            return list(self._metrics.values())

    def active_alerts(self) -> list[Alert]:
        with self._lock:
            return list(self._alerts[-100:])

    def _worker(self) -> None:
        while self._running:
            item = None
            with self._lock:
                if self._queue:
                    item = self._queue.popleft()
                    self._stats.queue_depth = len(self._queue)
            if not item:
                time.sleep(0.001)
                continue
            self._process(item)

    def _process(self, data: dict[str, Any]) -> None:
        svc = data.get("source_service", "unknown")
        key = f"{svc}:1m"
        with self._lock:
            m = self._metrics.get(key) or WindowMetric(service=svc, window="1m")
            m.event_count += 1
            sev = data.get("severity", "info")
            if sev in ("error", "critical"):
                m.error_rate = (m.error_rate * (m.event_count - 1) + 1) / m.event_count
            lat = data.get("latency_ms")
            if lat:
                m.latency_p99_ms = max(m.latency_p99_ms, float(lat))
            m.throughput_eps = m.event_count / 60.0
            m.health_score = max(0.0, 100.0 - m.error_rate * 200 - m.latency_p99_ms / 50)
            self._metrics[key] = m
            self._stats.processed += 1
            if m.error_rate > 0.05 and self._alert_cb:
                alert = Alert(
                    id=f"high_error-{svc}-{time.time()}",
                    rule_id="high_error_rate",
                    service=svc,
                    message=f"error_rate={m.error_rate:.3f}",
                    severity="critical",
                    value=m.error_rate,
                )
                self._alerts.append(alert)
                self._alert_cb(alert)
            if self._metrics_cb:
                self._metrics_cb(list(self._metrics.values()))


class EngineService:
    def __init__(self) -> None:
        if _HAS_NATIVE:
            self._pipeline = monitor_native.ProcessingPipeline()
            self._native = True
        else:
            self._pipeline = PythonFallbackEngine()
            self._native = False
        self._started = False
        self.recent_events: deque[dict[str, Any]] = deque(maxlen=5000)
        self._subscribers: list[Callable[[dict[str, Any]], None]] = []

    def start(self) -> None:
        if self._started:
            return

        def on_alert(alert: Any) -> None:
            payload = {
                "type": "alert",
                "data": alert.__dict__ if hasattr(alert, "__dict__") else alert,
            }
            self._broadcast(payload)

        def on_metrics(metrics: Any) -> None:
            payload = {"type": "metrics", "data": [m.__dict__ for m in metrics]}
            self._broadcast(payload)

        if self._native:
            self._pipeline.start(on_alert, on_metrics)
        else:
            self._pipeline.start(on_alert, on_metrics)
        self._started = True

    def stop(self) -> None:
        self._pipeline.stop()
        self._started = False

    def ingest(self, event_json: str) -> bool:
        ok = self._pipeline.submit_json(event_json)
        if ok:
            data = json.loads(event_json)
            self.recent_events.appendleft(data)
            self._broadcast({"type": "event", "data": data})
        return ok

    def stats(self) -> PipelineStats:
        s = self._pipeline.stats()
        if isinstance(s, PipelineStats):
            return s
        return PipelineStats(
            processed=s.processed,
            rejected=s.rejected,
            dropped=s.dropped,
            queue_depth=s.queue_depth,
        )

    def subscribe(self, callback: Callable[[dict[str, Any]], None]) -> None:
        self._subscribers.append(callback)

    def _broadcast(self, message: dict[str, Any]) -> None:
        for cb in self._subscribers:
            try:
                cb(message)
            except Exception:
                logger.exception("subscriber error")

    def metrics_snapshot(self) -> list[WindowMetric]:
        if hasattr(self._pipeline, "snapshot_metrics"):
            return self._pipeline.snapshot_metrics()
        return []

    def alerts(self) -> list[Alert]:
        if hasattr(self._pipeline, "active_alerts"):
            return self._pipeline.active_alerts()
        return []


engine_service = EngineService()
