import { useEffect, useMemo, useState } from "react";
import { downloadExport, fetchMetricWindows, fetchServiceHealth } from "../api/client";
import MetricChart from "../charts/MetricChart";
import TimeSeriesChart from "../charts/TimeSeriesChart";
import AlertTimeline from "../components/AlertTimeline";
import DependencyGraph from "../components/DependencyGraph";
import EventStream from "../components/EventStream";
import FilterBar from "../components/FilterBar";
import ServiceHealthPanel from "../components/ServiceHealthPanel";
import { useDashboardStream } from "../hooks/useDashboardStream";
import { useTheme } from "../hooks/useTheme";
import type { ActivityEvent, DashboardFilters, ServiceHealth } from "../types/event";

interface Props {
  replayMode: boolean;
  onToggleReplay: () => void;
}

const defaultFilters: DashboardFilters = {
  service: "",
  environment: "",
  severity: "",
  eventType: "",
  traceId: "",
};

export default function Dashboard({ replayMode, onToggleReplay }: Props) {
  const { theme, toggle } = useTheme();
  const [paused, setPaused] = useState(false);
  const [filters, setFilters] = useState(defaultFilters);
  const [selected, setSelected] = useState<ActivityEvent | null>(null);
  const [health, setHealth] = useState<ServiceHealth[]>([]);
  const [exportError, setExportError] = useState<string | null>(null);
  const [metrics, setMetrics] = useState<Awaited<ReturnType<typeof fetchMetricWindows>>>([]);
  const { events, metrics: liveMetrics, alerts, connected } = useDashboardStream(paused);

  const filteredEvents = useMemo(() => {
    return events.filter((e) => {
      if (filters.service && e.source_service !== filters.service) return false;
      if (filters.environment && e.environment !== filters.environment) return false;
      if (filters.severity && e.severity !== filters.severity) return false;
      if (filters.eventType && e.event_type !== filters.eventType) return false;
      if (filters.traceId && e.trace_id !== filters.traceId) return false;
      return true;
    });
  }, [events, filters]);

  const displayMetrics = liveMetrics.length ? liveMetrics : metrics;
  const services = useMemo(
    () => [...new Set([...events.map((e) => e.source_service), ...health.map((h) => h.service)])],
    [events, health]
  );

  const throughputSeries = useMemo(() => {
    const now = Date.now();
    return filteredEvents.slice(0, 60).map((_, i) => ({
      t: now - (60 - i) * 1000,
      v: filteredEvents.filter((e) => e.source_service).length / 60,
    }));
  }, [filteredEvents]);

  useEffect(() => {
    const load = async () => {
      try {
        setHealth(await fetchServiceHealth());
        setMetrics(await fetchMetricWindows(filters.service || undefined));
      } catch {
        /* API may be offline during dev */
      }
    };
    load();
    const id = setInterval(load, 5000);
    return () => clearInterval(id);
  }, [filters.service]);

  return (
    <div className="dashboard">
      <header className="header">
        <h1>Real-Time Activity Monitor</h1>
        <FilterBar filters={filters} onChange={setFilters} services={services} />
        <div className="controls">
          <span className={connected ? "connected" : "disconnected"}>
            {connected ? "● Live" : "○ Offline"}
          </span>
          {replayMode && <span className="badge">REPLAY</span>}
          <button onClick={() => setPaused((p) => !p)}>{paused ? "Resume" : "Pause"}</button>
          <button onClick={onToggleReplay}>{replayMode ? "Exit Replay" : "Replay"}</button>
          <button onClick={toggle}>{theme === "dark" ? "Light" : "Dark"}</button>
          <button
            onClick={async () => {
              try {
                setExportError(null);
                await downloadExport("csv");
              } catch (e) {
                setExportError(e instanceof Error ? e.message : "Export failed");
              }
            }}
          >
            Export CSV
          </button>
          {exportError && (
            <span style={{ color: "var(--danger)", fontSize: "0.75rem" }}>{exportError}</span>
          )}
        </div>
      </header>

      <main className="grid">
        <aside>
          <ServiceHealthPanel health={health} />
          <AlertTimeline alerts={alerts} />
        </aside>

        <section>
          <div className="charts-row">
            <div className="panel chart-box">
              <MetricChart title="Throughput (eps)" metrics={displayMetrics} field="throughput_eps" color="#60a5fa" />
            </div>
            <div className="panel chart-box">
              <MetricChart title="Error Rate" metrics={displayMetrics} field="error_rate" color="#f87171" />
            </div>
          </div>
          <div className="charts-row">
            <div className="panel chart-box">
              <MetricChart title="P99 Latency (ms)" metrics={displayMetrics} field="latency_p99_ms" color="#fbbf24" />
            </div>
            <div className="panel chart-box">
              <TimeSeriesChart title="Event Rate" series={throughputSeries} />
            </div>
          </div>
          <DependencyGraph events={filteredEvents} />
          <EventStream
            events={filteredEvents}
            selectedId={selected?.event_id ?? null}
            onSelect={setSelected}
          />
        </section>

        <aside>
          <div className="panel">
            <h2>Debug Panel</h2>
            <div className="debug-panel">
              {selected ? JSON.stringify(selected, null, 2) : "Select an event to inspect raw payload"}
            </div>
          </div>
        </aside>
      </main>
    </div>
  );
}
