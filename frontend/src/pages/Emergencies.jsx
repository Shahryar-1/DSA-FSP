import { Panel, Badge, Signal } from "../components/Common.jsx";
import TrafficNetwork from "../components/traffic/TrafficNetwork.jsx";
import Inspector from "../components/traffic/Inspector.jsx";
import VehicleTable from "../components/traffic/VehicleTable.jsx";
import VehicleForm from "../components/simulation/VehicleForm.jsx";
export default function Emergencies({ model, selection, select }) {
  const s = model.snapshot;
  const active = s.emergency.tickets.find((t) => t.status === "ACTIVE");
  return (
    <>
      <div className="emergency-banner">
        <div>
          <span className="eyebrow">PRIORITY COORDINATION</span>
          <h2>
            {active
              ? `Vehicle #${active.vehicleId} has the active movement request`
              : "No active movement request"}
          </h2>
          <p>
            {s.emergency.pendingCount} pending ·{" "}
            {s.statistics.emergencyVehiclesHandled} completed emergency trips
          </p>
        </div>
        <Badge value={s.emergency.status} />
      </div>
      <div className="dashboard-grid">
        <TrafficNetwork
          title="Emergency route monitor"
          snapshot={s}
          selection={selection}
          select={select}
          online={model.connection === "online"}
        />
        <div className="stack">
          <VehicleForm model={model} emergency />
          {selection ? (
            <Inspector snapshot={s} selection={selection} select={select} />
          ) : (
            <Panel title="Signal preemption">
              <p className="hint">
                Select an emergency vehicle below to highlight its engine route.
                An active ticket requests safe signal priority; it does not
                bypass the FIFO queue.
              </p>
              {s.intersections
                .filter((i) => i.signal.emergencyGreen)
                .map((i) => (
                  <Signal key={i.id} intersection={i} />
                ))}
            </Panel>
          )}
        </div>
      </div>
      <VehicleTable snapshot={s} select={select} emergency />
    </>
  );
}
