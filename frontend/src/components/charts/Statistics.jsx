import {
  HistoryChart,
  CongestionChart,
  DistributionChart,
  EmergencyChart,
} from "./index.jsx";
export default function Statistics({ model }) {
  return (
    <>
      <p className="statistics-intro">
        A little more detail on how your network is doing.
      </p>
      <div className="analytics-grid">
        <HistoryChart history={model.history} />
        <HistoryChart
          history={model.history}
          field="waiting"
          title="Average waiting time"
        />
        <CongestionChart snapshot={model.snapshot} />
        <DistributionChart statistics={model.snapshot.statistics} />
      </div>
      <EmergencyChart statistics={model.snapshot.statistics} />
      <p className="hint">
        Charts show up to 120 observed ticks in this browser session. Reset or
        reconnect starts new history.
      </p>
    </>
  );
}
