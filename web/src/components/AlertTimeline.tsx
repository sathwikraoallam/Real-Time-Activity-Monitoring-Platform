import type { Alert } from "../types/event";

export default function AlertTimeline({ alerts }: { alerts: Alert[] }) {
  return (
    <div className="panel">
      <h2>Alert Timeline</h2>
      <div className="event-list" style={{ maxHeight: "300px" }}>
        {alerts.map((a, i) => (
          <div key={a.id || a.alert_id || i} className="event-item">
            <span className={`severity-${a.severity}`}>{a.severity}</span>{" "}
            <strong>{a.service}</strong>
            <div>{a.message}</div>
            <div style={{ color: "var(--muted)", fontSize: "0.7rem" }}>
              {a.rule_id} · {a.triggered_at ? new Date(a.triggered_at).toLocaleTimeString() : ""}
            </div>
          </div>
        ))}
      </div>
    </div>
  );
}
