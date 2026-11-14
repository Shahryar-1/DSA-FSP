import { lazy, Suspense } from "react";
const History = lazy(() =>
  import("./TrafficCharts.jsx").then((m) => ({ default: m.HistoryChart })),
);
const Congestion = lazy(() =>
  import("./TrafficCharts.jsx").then((m) => ({ default: m.CongestionChart })),
);
const Distribution = lazy(() =>
  import("./TrafficCharts.jsx").then((m) => ({ default: m.DistributionChart })),
);
const Emergency = lazy(() =>
  import("./TrafficCharts.jsx").then((m) => ({ default: m.EmergencyChart })),
);
const wrap = (Component) =>
  function Chart(props) {
    return (
      <Suspense fallback={<div className="panel empty">Loading chart…</div>}>
        <Component {...props} />
      </Suspense>
    );
  };
export const HistoryChart = wrap(History);
export const CongestionChart = wrap(Congestion);
export const DistributionChart = wrap(Distribution);
export const EmergencyChart = wrap(Emergency);
