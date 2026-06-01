import ReactECharts from "echarts-for-react";

interface Point {
  t: number;
  v: number;
}

interface Props {
  title: string;
  series: Point[];
  color?: string;
}

export default function TimeSeriesChart({ title, series, color = "#4ade80" }: Props) {
  const option = {
    title: { text: title, left: 0, textStyle: { fontSize: 13, color: "#9aa0a6" } },
    tooltip: { trigger: "axis" },
    grid: { left: 50, right: 16, top: 40, bottom: 30 },
    xAxis: { type: "time" },
    yAxis: { type: "value", splitLine: { lineStyle: { color: "#2a3142" } } },
    series: [
      {
        type: "line",
        smooth: true,
        showSymbol: false,
        data: series.map((p) => [p.t, p.v]),
        lineStyle: { color },
        areaStyle: { color: `${color}33` },
      },
    ],
  };

  return <ReactECharts option={option} style={{ height: "100%" }} notMerge />;
}
