import { useEffect, useState } from "react";
import {
  Activity,
  BarChart3,
  Car,
  Check,
  Clock3,
  Wifi,
  WifiOff,
  X,
  AlertTriangle,
} from "lucide-react";
import { useTrafficSimulation } from "./hooks/useTrafficSimulation.js";
import SimulationControls from "./components/simulation/SimulationControls.jsx";
import VehicleForm from "./components/simulation/VehicleForm.jsx";
import TrafficNetwork from "./components/traffic/TrafficNetwork.jsx";
import Inspector from "./components/traffic/Inspector.jsx";
import VehicleTable from "./components/traffic/VehicleTable.jsx";
import DetailDialog from "./components/layout/DetailDialog.jsx";
import Statistics from "./components/charts/Statistics.jsx";
import { fixed } from "./components/Common.jsx";

export default function App() {
  const model = useTrafficSimulation();
  const { snapshot } = model;
  const [selection, setSelection] = useState(null);
  const [dialog, setDialog] = useState(null);
  useEffect(() => {
    setSelection(null);
    setDialog(null);
  }, [model.epoch]);
  function inspect(item) {
    setSelection(item);
    setDialog("details");
  }
  const online = model.connection === "online";
  const stats = snapshot?.statistics;
  const metrics = stats
    ? [
        [
          "Active vehicles",
          stats.waitingVehicles +
            stats.travellingVehicles +
            stats.blockedVehicles,
          "waiting or on the road",
          Car,
        ],
        [
          "Completed trips",
          stats.completedVehicles,
          "arrived at their destination",
          Check,
        ],
        [
          "Average wait",
          fixed(stats.averageWaitingTime),
          "queue ticks per generated vehicle",
          Clock3,
        ],
      ]
    : [];
  return (
    <>
      <a className="skip-link" href="#simulation">
        Skip to simulation
      </a>
      <header className="studio-header wrap">
        <div className="wordmark">
          <span className="brand-icon">
            <Activity size={25} />
          </span>
          <div>
            TrafficMind<small>Traffic simulator</small>
          </div>
        </div>
        <span className={`connection ${online ? "connected" : ""}`}>
          {online ? <Wifi size={15} /> : <WifiOff size={15} />}
          {online
            ? "Connected"
            : model.connection === "connecting"
              ? "Connecting…"
              : "Offline"}
        </span>
      </header>
      <main className="wrap" id="simulation" tabIndex={-1}>
        <div className="intro">
          <div>
            <h1>Traffic, made visible.</h1>
            <p>Add a vehicle. Press start. See how the signals respond.</p>
          </div>
          <div className="view-actions">
            <button disabled={!snapshot} onClick={() => setDialog("vehicles")}>
              <Car size={17} />
              Vehicles
              {stats && <span className="count">{stats.totalGenerated}</span>}
            </button>
            <button
              disabled={!snapshot}
              onClick={() => setDialog("statistics")}
            >
              <BarChart3 size={17} />
              Statistics
            </button>
          </div>
        </div>
        {model.error && (
          <div className="error-banner" role="alert">
            <AlertTriangle size={18} />
            <span>{model.error}</span>
            <button
              className="icon-button"
              aria-label="Dismiss error"
              onClick={model.dismiss}
            >
              <X size={18} />
            </button>
          </div>
        )}
        {!online && snapshot && (
          <p className="stale-banner" role="status">
            Connection lost. Showing the last received state; controls will
            return when the backend reconnects.
          </p>
        )}
        {snapshot ? (
          <>
            <section
              className="simulation-stage"
              aria-label="Traffic simulation"
            >
              <div className="map-workspace">
                <div className="map-toolbar">
                  <h2>Live traffic</h2>
                  <div>
                    <span
                      className={`state-dot ${snapshot.simulation.status.toLowerCase()}`}
                    />
                    {snapshot.simulation.status === "RUNNING"
                      ? model.driving
                        ? "Running"
                        : "Ready to continue"
                      : snapshot.simulation.status === "PAUSED"
                        ? "Paused"
                        : "Ready"}
                    <span className="tick">
                      Tick {snapshot.simulation.currentTick}
                    </span>
                  </div>
                </div>
                <TrafficNetwork
                  key={model.epoch}
                  snapshot={snapshot}
                  selection={selection}
                  select={inspect}
                  online={online}
                />
                <SimulationControls model={model} />
              </div>
              <aside className="input-workspace">
                <VehicleForm key={model.epoch} model={model} />
                <div className="quick-guide">
                  <span className="guide-line" />
                  <h3>A small network. Real decisions.</h3>
                  <p>
                    Vehicles follow the shortest route. Signals adapt to the
                    queues, and emergency vehicles get priority.
                  </p>
                  <p className="guide-tip">
                    Click an intersection, road or vehicle for a closer look.
                  </p>
                </div>
              </aside>
            </section>
            <section
              className="summary-metrics"
              aria-label="Simulation summary"
            >
              {metrics.map(([label, value, note, Icon]) => (
                <article key={label}>
                  <span className="summary-icon">
                    <Icon size={19} />
                  </span>
                  <div>
                    <span className="metric-name">{label}</span>
                    <strong>
                      {value}
                      {label === "Average wait" && <small> ticks</small>}
                    </strong>
                    <span className="metric-note">{note}</span>
                  </div>
                </article>
              ))}
            </section>
          </>
        ) : (
          <section className="startup">
            <Activity size={36} />
            <h2>
              {model.connection === "connecting"
                ? "Connecting to your simulation…"
                : "Start the backend to begin"}
            </h2>
            <p>
              Keep the C++ server running on port 8080, then this screen will
              connect automatically.
            </p>
            <code>.\build\trafficmind.exe --server</code>
          </section>
        )}
      </main>
      <footer className="studio-footer wrap">
        <span>
          TrafficMind <span className="footer-separator">/</span> Adaptive
          traffic simulation
        </span>
        <span>One tick at a time.</span>
      </footer>
      <DetailDialog
        open={Boolean(dialog && snapshot)}
        title={
          dialog === "vehicles"
            ? "Vehicles"
            : dialog === "statistics"
              ? "Statistics"
              : "A closer look"
        }
        wide={dialog !== "details"}
        onClose={() => setDialog(null)}
      >
        {snapshot && dialog === "details" && (
          <Inspector
            snapshot={snapshot}
            selection={selection}
            select={inspect}
          />
        )}
        {snapshot && dialog === "vehicles" && (
          <>
            <VehicleTable snapshot={snapshot} select={inspect} />
            {stats.emergencyVehiclesGenerated > 0 && (
              <VehicleTable snapshot={snapshot} select={inspect} emergency />
            )}
          </>
        )}
        {snapshot && dialog === "statistics" && <Statistics model={model} />}
      </DetailDialog>
    </>
  );
}
