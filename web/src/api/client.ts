import axios from "axios";
import type { ActivityEvent, Alert, ServiceHealth, WindowMetric } from "../types/event";

const API_URL = import.meta.env.VITE_API_URL || "";

export const api = axios.create({ baseURL: API_URL });

export async function fetchEvents(params: Record<string, string | number>) {
  const { data } = await api.get<ActivityEvent[]>("/api/v1/events", { params });
  return data;
}

export async function fetchServiceHealth() {
  const { data } = await api.get<ServiceHealth[]>("/api/v1/health/services");
  return data;
}

export async function fetchMetricWindows(service?: string) {
  const { data } = await api.get<WindowMetric[]>("/api/v1/metrics/windows", {
    params: service ? { service } : {},
  });
  return data;
}

export async function fetchAlerts() {
  const { data } = await api.get<Alert[]>("/api/v1/alerts");
  return data;
}

export function exportUrl(format: "json" | "csv") {
  const base = API_URL || window.location.origin;
  return `${base}/api/v1/export?format=${format}`;
}

/** Download export file (handles errors and works behind Docker nginx). */
export async function downloadExport(format: "json" | "csv"): Promise<void> {
  const url = exportUrl(format);
  const res = await fetch(url);
  if (!res.ok) {
    const detail = await res.text();
    throw new Error(detail || `Export failed (${res.status})`);
  }
  const blob = await res.blob();
  const objectUrl = URL.createObjectURL(blob);
  const a = document.createElement("a");
  a.href = objectUrl;
  a.download = format === "csv" ? "events.csv" : "events.json";
  a.click();
  URL.revokeObjectURL(objectUrl);
}
