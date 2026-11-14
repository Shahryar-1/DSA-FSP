import { Metrics, Panel } from "../components/Common.jsx";
import {
  HistoryChart,
  CongestionChart,
  DistributionChart,
  EmergencyChart,
} from "../components/charts/index.jsx";
export default function Analytics({ model }) {
  const s = model.snapshot.statistics;
  return (
    <>
      <Metrics statistics={s} />
      <div className="analytics-grid">
        <HistoryChart history={model.history} />
        <HistoryChart
          history={model.history}
          field="waiting"
          title="Average waiting time"
        />
        <CongestionChart snapshot={model.snapshot} />
        <DistributionChart statistics={s} />
      </div>
      <Panel title="Emergency handling" eyebrow="TRIP COMPLETION">
        <div className="emergency-stats">
          <div>
            <strong>{s.emergencyVehiclesGenerated}</strong>
            <span>Generated</span>
          </div>
          <div>
            <strong>{s.emergencyVehiclesHandled}</strong>
            <span>Completed trips</span>
          </div>
          <div>
            <strong>
              {s.emergencyVehiclesGenerated - s.emergencyVehiclesHandled}
            </strong>
            <span>Uncompleted trips</span>
          </div>
          <div>
            <strong>{model.snapshot.emergency.pendingCount}</strong>
            <span>Pending movement tickets</span>
          </div>
        </div>
      </Panel>
      <EmergencyChart statistics={s} />
      <p className="hint">
        Charts retain up to 120 observed ticks in this browser session. Reset or
        reconnect starts new history. No fixed-time comparison is available from
        this engine.
      </p>
    </>
  );
}
