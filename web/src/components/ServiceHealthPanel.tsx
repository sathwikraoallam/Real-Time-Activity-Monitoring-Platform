import type { ServiceHealth } from "../types/event";

export default function ServiceHealthPanel({ health }: { health: ServiceHealth[] }) {
  return (
    <div className="panel">
      <h2>Service Health</h2>
      {health.length === 0 && <p style={{ color: "var(--muted)" }}>Waiting for metrics…</p>}
      {health.map((h) => (
        <div key={h.service} className="health-card">
          <div>
            <strong>{h.service}</strong>
            <div style={{ fontSize: "0.75rem", color: "var(--muted)" }}>
              {h.throughput_eps?.toFixed(2)} eps · p99 {h.latency_p99_ms?.toFixed(0)}ms
            </div>
          </div>
          <div>
            <span className={`status-${h.status}`}>{h.status}</span>
            <div style={{ textAlign: "right" }}>{h.health_score?.toFixed(0)}</div>
          </div>
        </div>
      ))}
    </div>
  );
}
