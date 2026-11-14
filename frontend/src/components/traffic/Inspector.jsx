import { Panel, Badge, Signal, Empty, fixed } from "../Common.jsx";
export default function Inspector({ snapshot, selection, select }) {
  if (!selection)
    return (
      <Panel title="Network inspector" eyebrow="DETAILS">
        <Empty title="Explore the network">
          Select an intersection, road or vehicle to inspect its current state.
        </Empty>
      </Panel>
    );
  if (selection.type === "vehicle") {
    const v = snapshot.vehicles.find((v) => v.id === selection.id);
    if (!v) return null;
    return (
      <Panel
        title={`Vehicle #${v.id}`}
        eyebrow="VEHICLE DETAILS"
        action={<Badge value={v.status} />}
      >
        <dl className="details">
          <dt>Type</dt>
          <dd>{v.type.replaceAll("_", " ")}</dd>
          <dt>Location</dt>
          <dd>
            {v.currentRoad
              ? `Road ${v.currentRoad.from} → ${v.currentRoad.to}`
              : `Intersection ${v.currentIntersection}`}
          </dd>
          <dt>Destination</dt>
          <dd>Intersection {v.destination}</dd>
          <dt>Cumulative queue wait</dt>
          <dd>{v.waitingTime} ticks</dd>
          <dt>Created</dt>
          <dd>Tick {v.creationTick}</dd>
          {v.currentRoad && (
            <>
              <dt>Road progress</dt>
              <dd>{fixed(v.roadProgress * 100)}%</dd>
              <dt>Remaining travel</dt>
              <dd>{v.remainingTravelTicks} ticks</dd>
            </>
          )}
        </dl>
        <div className="route-strip">
          <span className="eyebrow">ENGINE ROUTE</span>
          <p>
            {v.route.map((id, n) => (
              <span key={n}>
                {n > 0 && <i> → </i>}
                <button onClick={() => select({ type: "intersection", id })}>
                  {id}
                </button>
              </span>
            ))}
          </p>
        </div>
        {v.status === "BLOCKED" && (
          <p className="hint">
            At the road end, waiting for admission. This is not a completed
            trip.
          </p>
        )}
      </Panel>
    );
  }
  if (selection.type === "road") {
    const road = snapshot.roads.find(
      (r) => `${r.from}:${r.to}` === selection.id,
    );
    return (
      road && (
        <Panel
          title={`Road ${road.from} → ${road.to}`}
          eyebrow="DIRECTED CONNECTION"
        >
          <dl className="details">
            <dt>Travel cost</dt>
            <dd>{road.travelCost} ticks</dd>
            <dt>Direction</dt>
            <dd>One way</dd>
            <dt>Road capacity</dt>
            <dd>Not modeled</dd>
            <dt>On this road</dt>
            <dd>
              {
                snapshot.vehicles.filter(
                  (v) =>
                    v.currentRoad?.from === road.from &&
                    v.currentRoad?.to === road.to,
                ).length
              }
            </dd>
          </dl>
        </Panel>
      )
    );
  }
  const i = snapshot.intersections.find((i) => i.id === selection.id);
  if (!i) return null;
  const waiting = snapshot.vehicles.filter(
    (v) => v.status === "WAITING" && v.currentIntersection === i.id,
  );
  const mean = waiting.length
    ? waiting.reduce((sum, v) => sum + v.waitingTime, 0) / waiting.length
    : 0;
  return (
    <Panel
      title={`Intersection ${i.id}`}
      eyebrow="MOVEMENT MONITOR"
      action={<Badge value={i.congestion} />}
    >
      <Signal intersection={i} />
      <dl className="details">
        <dt>Queued</dt>
        <dd>{i.queuedVehicles}</dd>
        <dt>Occupancy</dt>
        <dd>{fixed(i.congestionPercent)}%</dd>
        <dt>Processed departures</dt>
        <dd>{i.processedVehicles}</dd>
        <dt>Queued vehicles’ mean wait</dt>
        <dd>{fixed(mean)} ticks</dd>
      </dl>
      <div className="lane-list">
        {i.lanes.map((l) => (
          <div className="lane-card" key={l.laneId}>
            <div className="between">
              <b>
                {i.id} → {l.nextIntersection}
              </b>
              <Badge
                value={
                  l.movement === i.signal.activeMovement
                    ? i.signal.state
                    : "RED"
                }
              />
              <small>
                {l.queueLength}/{l.capacity}
              </small>
            </div>
            <div className="queue-ids">
              {l.orderedVehicleIds.length ? (
                l.orderedVehicleIds.map((id, n) => (
                  <button
                    key={id}
                    title={n === 0 ? "Queue front" : `Queue position ${n + 1}`}
                    onClick={() => select({ type: "vehicle", id })}
                  >
                    #{id}
                    {n === 0 && <span>front</span>}
                  </button>
                ))
              ) : (
                <small>Empty queue</small>
              )}
            </div>
          </div>
        ))}
      </div>
      <p className="hint">
        Outgoing movement queues · front to rear. Signal control is managed by
        the engine.
      </p>
    </Panel>
  );
}
