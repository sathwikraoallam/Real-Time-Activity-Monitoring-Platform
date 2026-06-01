import ReactECharts from "echarts-for-react";
import type { WindowMetric } from "../types/event";

interface Props {
  title: string;
  metrics: WindowMetric[];
  field: keyof WindowMetric;
  color?: string;
}

export default function MetricChart({ title, metrics, field, color = "#60a5fa" }: Props) {
  const services = [...new Set(metrics.map((m) => m.service))];
  const data = services.map((svc) => {
    const m = metrics.find((x) => x.service === svc);
    return m ? Number(m[field]) || 0 : 0;
  });

  const option = {
    title: { text: title, left: 0, textStyle: { fontSize: 13, color: "#9aa0a6" } },
    tooltip: { trigger: "axis" },
    grid: { left: 40, right: 16, top: 40, bottom: 30 },
    xAxis: { type: "category", data: services, axisLabel: { rotate: 30, fontSize: 10 } },
    yAxis: { type: "value", splitLine: { lineStyle: { color: "#2a3142" } } },
    series: [
      {
        type: "bar",
        data,
        itemStyle: { color },
      },
    ],
  };

  return <ReactECharts option={option} style={{ height: "100%" }} notMerge />;
}
