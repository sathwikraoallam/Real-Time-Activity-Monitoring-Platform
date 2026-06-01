export type Severity = "debug" | "info" | "warning" | "error" | "critical";

export interface ActivityEvent {
  event_id: string;
  source_service: string;
  host_id?: string;
  environment?: string;
  event_type?: string;
  severity?: Severity;
  timestamp?: string | number;
  trace_id?: string;
  span_id?: string;
  latency_ms?: number;
  attributes?: Record<string, unknown>;
  log?: { message?: string; level?: string };
}

export interface ServiceHealth {
  service: string;
  health_score: number;
  error_rate: number;
  throughput_eps: number;
  latency_p99_ms: number;
  status: string;
}

export interface WindowMetric {
  service: string;
  window: string;
  event_count: number;
  error_rate: number;
  throughput_eps: number;
  latency_p50_ms: number;
  latency_p95_ms: number;
  latency_p99_ms: number;
  health_score: number;
}

export interface Alert {
  id?: string;
  alert_id?: string;
  rule_id: string;
  service: string;
  message: string;
  severity: string;
  value?: number;
  triggered_at?: string;
}

export interface DashboardFilters {
  service: string;
  environment: string;
  severity: string;
  eventType: string;
  traceId: string;
}
