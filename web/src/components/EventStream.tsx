import type { ActivityEvent } from "../types/event";

interface Props {
  events: ActivityEvent[];
  selectedId: string | null;
  onSelect: (event: ActivityEvent) => void;
}

export default function EventStream({ events, selectedId, onSelect }: Props) {
  return (
    <div className="panel">
      <h2>Live Event Stream</h2>
      <div className="event-list">
        {events.map((e) => (
          <div
            key={e.event_id}
            className={`event-item ${selectedId === e.event_id ? "selected" : ""}`}
            onClick={() => onSelect(e)}
          >
            <div>
              <span className={`severity-${e.severity}`}>{e.severity}</span>{" "}
              <strong>{e.source_service}</strong> · {e.event_type}
            </div>
            <div style={{ color: "var(--muted)" }}>
              {e.event_id?.slice(0, 8)}…
              {e.trace_id && ` · trace ${e.trace_id.slice(0, 8)}`}
              {e.latency_ms != null && ` · ${e.latency_ms.toFixed(1)}ms`}
            </div>
          </div>
        ))}
      </div>
    </div>
  );
}
