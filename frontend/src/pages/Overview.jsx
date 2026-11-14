import { ArrowUpRight } from "lucide-react";
import {
  Metrics,
  Panel,
  Congestion,
  Signal,
  Badge,
} from "../components/Common.jsx";
import TrafficNetwork from "../components/traffic/TrafficNetwork.jsx";
import Inspector from "../components/traffic/Inspector.jsx";
import VehicleForm from "../components/simulation/VehicleForm.jsx";
import { HistoryChart } from "../components/charts/index.jsx";
export default function Overview({ model, selection, select, navigate }) {
  const s = model.snapshot;
  return (
    <>
      <Metrics statistics={s.statistics} />
      <div className="dashboard-grid">
        <div className="stack">
          <TrafficNetwork
            snapshot={s}
            selection={selection}
            select={select}
            online={model.connection === "online"}
          />
          {selection ? (
            <Inspector snapshot={s} selection={selection} select={select} />
          ) : (
            <HistoryChart history={model.history} />
          )}
        </div>
        <div className="stack">
          <Panel
            title="Intersection health"
            eyebrow="CONGESTION MONITOR"
            action={
              <button
                className="icon-button"
                aria-label="Open intersections"
                onClick={() => navigate("intersections")}
              >
                <ArrowUpRight size={19} />
              </button>
            }
          >
            <Congestion
              intersections={s.intersections}
              onSelect={(id) => select({ type: "intersection", id })}
            />
          </Panel>
          <VehicleForm model={model} />
          <Panel
            title="Priority response"
            eyebrow="EMERGENCY STATUS"
            action={<Badge value={s.emergency.status} />}
          >
            <div className="priority-summary">
              <strong>{s.emergency.pendingCount}</strong>
              <span>pending movement requests</span>
            </div>
            <button
              className="text-button panel-link"
              onClick={() => navigate("emergencies")}
            >
              Open emergency management <ArrowUpRight size={15} />
            </button>
          </Panel>
        </div>
      </div>
      <Panel title="Signal overview" eyebrow="ENGINE-CONTROLLED PHASES">
        <div className="signal-grid">
          {s.intersections.map((i) => (
            <div key={i.id}>
              <span className="eyebrow">INTERSECTION {i.id}</span>
              <Signal intersection={i} />
            </div>
          ))}
        </div>
      </Panel>
    </>
  );
}
