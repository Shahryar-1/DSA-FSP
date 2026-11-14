import { Panel, Congestion } from "../components/Common.jsx";
import TrafficNetwork from "../components/traffic/TrafficNetwork.jsx";
import Inspector from "../components/traffic/Inspector.jsx";
export default function Intersections({ model, selection, select }) {
  const selected = selection || {
    type: "intersection",
    id: model.snapshot.intersections[0].id,
  };
  return (
    <>
      <div
        className="intersection-tabs"
        role="group"
        aria-label="Select intersection"
      >
        {model.snapshot.intersections.map((i) => (
          <button
            key={i.id}
            className={
              selected.type === "intersection" && selected.id === i.id
                ? "selected"
                : ""
            }
            onClick={() => select({ type: "intersection", id: i.id })}
          >
            Intersection {i.id}
            <span>{i.queuedVehicles} queued</span>
          </button>
        ))}
      </div>
      <div className="dashboard-grid">
        <div className="stack">
          <TrafficNetwork
            snapshot={model.snapshot}
            selection={selected}
            select={select}
            online={model.connection === "online"}
          />
          <Panel title="Lane occupancy">
            <Congestion
              intersections={model.snapshot.intersections}
              onSelect={(id) => select({ type: "intersection", id })}
            />
          </Panel>
        </div>
        <Inspector
          snapshot={model.snapshot}
          selection={selected}
          select={select}
        />
      </div>
    </>
  );
}
