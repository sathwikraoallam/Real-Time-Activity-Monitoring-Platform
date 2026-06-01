import type { DashboardFilters } from "../types/event";

interface Props {
  filters: DashboardFilters;
  onChange: (f: DashboardFilters) => void;
  services: string[];
}

export default function FilterBar({ filters, onChange, services }: Props) {
  return (
    <div className="controls">
      <select
        value={filters.service}
        onChange={(e) => onChange({ ...filters, service: e.target.value })}
      >
        <option value="">All services</option>
        {services.map((s) => (
          <option key={s} value={s}>
            {s}
          </option>
        ))}
      </select>
      <select
        value={filters.environment}
        onChange={(e) => onChange({ ...filters, environment: e.target.value })}
      >
        <option value="">All envs</option>
        <option value="dev">dev</option>
        <option value="staging">staging</option>
        <option value="prod">prod</option>
      </select>
      <select
        value={filters.severity}
        onChange={(e) => onChange({ ...filters, severity: e.target.value })}
      >
        <option value="">All severities</option>
        <option value="info">info</option>
        <option value="warning">warning</option>
        <option value="error">error</option>
        <option value="critical">critical</option>
      </select>
      <input
        placeholder="trace_id"
        value={filters.traceId}
        onChange={(e) => onChange({ ...filters, traceId: e.target.value })}
      />
    </div>
  );
}
