import { useCallback, useEffect, useRef, useState } from "react";
import type { ActivityEvent, Alert, WindowMetric } from "../types/event";

const WS_URL = import.meta.env.VITE_WS_URL || `${location.protocol === "https:" ? "wss" : "ws"}://${location.host}`;

export function useDashboardStream(paused: boolean) {
  const [events, setEvents] = useState<ActivityEvent[]>([]);
  const [metrics, setMetrics] = useState<WindowMetric[]>([]);
  const [alerts, setAlerts] = useState<Alert[]>([]);
  const [connected, setConnected] = useState(false);
  const wsRef = useRef<WebSocket | null>(null);

  const connect = useCallback(() => {
    const ws = new WebSocket(`${WS_URL}/ws/dashboard`);
    wsRef.current = ws;
    ws.onopen = () => setConnected(true);
    ws.onclose = () => {
      setConnected(false);
      setTimeout(connect, 2000);
    };
    ws.onmessage = (msg) => {
      if (paused) return;
      const payload = JSON.parse(msg.data);
      if (payload.type === "event") {
        setEvents((prev) => [payload.data, ...prev].slice(0, 500));
      } else if (payload.type === "metrics") {
        setMetrics(payload.data);
      } else if (payload.type === "alert") {
        setAlerts((prev) => [payload.data, ...prev].slice(0, 100));
      }
    };
  }, [paused]);

  useEffect(() => {
    connect();
    return () => wsRef.current?.close();
  }, [connect]);

  useEffect(() => {
    const ws = wsRef.current;
    if (!ws || ws.readyState !== WebSocket.OPEN) return;
    ws.send(JSON.stringify({ action: paused ? "pause" : "resume" }));
  }, [paused]);

  return { events, metrics, alerts, connected };
}
