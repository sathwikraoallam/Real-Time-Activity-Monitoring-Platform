import ReactECharts from "echarts-for-react";
import type { ActivityEvent } from "../types/event";
import { useMemo } from "react";

/** Infer service dependencies from trace-correlated events. */
export default function DependencyGraph({ events }: { events: ActivityEvent[] }) {
  const { nodes, links } = useMemo(() => {
    const services = new Set<string>();
    const edgeCount = new Map<string, number>();

    const byTrace = new Map<string, ActivityEvent[]>();
    for (const e of events) {
      services.add(e.source_service);
      if (e.trace_id) {
        const list = byTrace.get(e.trace_id) || [];
        list.push(e);
        byTrace.set(e.trace_id, list);
      }
    }

    for (const group of byTrace.values()) {
      const ordered = [...group].sort(
        (a, b) => Number(a.timestamp || 0) - Number(b.timestamp || 0)
      );
      for (let i = 1; i < ordered.length; i++) {
        const src = ordered[i - 1].source_service;
        const tgt = ordered[i].source_service;
        if (src !== tgt) {
          const key = `${src}->${tgt}`;
          edgeCount.set(key, (edgeCount.get(key) || 0) + 1);
        }
      }
    }

    const nodeList = [...services].map((name) => ({ name, symbolSize: 40 }));
    const linkList = [...edgeCount.entries()].map(([key, value]) => {
      const [source, target] = key.split("->");
      return { source, target, value };
    });

    return { nodes: nodeList, links: linkList };
  }, [events]);

  const option = {
    tooltip: {},
    series: [
      {
        type: "graph",
        layout: "force",
        roam: true,
        label: { show: true, fontSize: 10 },
        force: { repulsion: 120 },
        data: nodes,
        links: links.map((l) => ({ ...l, lineStyle: { width: Math.min(8, l.value) } })),
      },
    ],
  };

  return (
    <div className="panel">
      <h2>Service Dependencies</h2>
      <ReactECharts option={option} style={{ height: 280 }} />
    </div>
  );
}
